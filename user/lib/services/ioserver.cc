#include <stdarg.h>
#include "core/message.h"
#include "system/devices/uart.h"
#include "system/util.h"
#include "ioserver.h"
#include "services.h"
#include "syscalls.h"


// ========================== //
// ===== IO Server Data ===== //
// ========================== //

IOMessage::IOMessage(iocall_t id) : id(id), ch('\0'), tid(-1) {}
IOMessage::IOMessage(iocall_t id, char ch) : id(id), ch(ch), tid(-1) {}
IOMessage::IOMessage(iocall_t id, int tid) : id(id), ch('\0'), tid(tid) {}

// Global IO Server instance
IOServer& io_server() {
	static IOServer* ios = Create<IOServer, SERVER_PRIO>();
	return *ios;
}

// IO server constructor, with support for singleton global state
IOServer::IOServer() : Super(IO_SERVER_NAME), rx_bench(), tx_bench(), stid(-1) {
	NameTask("IOServer");
	
	// create notifier worker tasks
	rx_notifier = Create<IONotifier_RX,SERVER_PRIO-1>();
	Assert((rx_notifier != nullptr), "Failed to create IO server RX notifier!");
	tx_notifier = Create<IONotifier_TX,SERVER_PRIO-1>();
	Assert((tx_notifier != nullptr), "Failed to create IO server TX notifier!");

	// await initialization of each rx/tx servers to handle
	for (int i = 0; i < 2; ++i) {
		receive();
		Assert(msg_int.id == iocall_t::Awaiting, "Notifier did not init sync with server");
		iocall_Awaiting();
	}
}


// ========================================= //
// ===== IO Server Notifier Controller ===== //
// ========================================= //

void IONotifier::main() {
	int csum;
	for (;;) {
		// fetch new work from IO server, setup message fields
		msg_int = IOMessage(iocall_t::Awaiting, tid);
		Send<IOMessage,IOMessage>(server_tid, msg_int, rp_int, message_t::IO_SERVER);
		client_tid = rp_int.tid;
		rp_int = IOMessage(mode);

		// satisfy client requests directly (delagation by server)
		for (;;) {
			// receive and validate message from client
			Receive<IOMessage>(&csum, msg_int, message_t::IO_WORKER);
			Assert(client_tid == csum, "IO Notifier mutual exclusion broken!");
			if (msg_int.id == iocall_t::Release) { break; }
			Assert(msg_int.id == mode, "Incorrect IO call to IO Notifier (Getc called for TX | Putc called for RX)!")

			// handle and generate response
			rp_int.ch = iocall_handler(msg_int.ch);
			Reply<IOMessage>(client_tid, rp_int, message_t::IO_WORKER);
		}

		// acknowledge release
		Reply<int>(client_tid, 0, message_t::IO_WORKER);
	}
}

// iocall_handler for RX line
char iocall_handler_RX(char) {
	if (!uart_rx_ready()) { AwaitEvent(event_t::UART, io_t::RX); }
	return uart_getc_async();
}

// iocall_handler for TX line
char iocall_handler_TX(char ch) {
	if (!uart_tx_ready()) { AwaitEvent(event_t::UART, io_t::TX); }
	uart_putc_async(ch);
	return ch;
}


// ======================================== //
// ===== IO Server Notifier Interface ===== //
// ======================================== //

IONotifier::IONotifier(iocall_t mode, IOWorkUnit handler)
	: server_tid(MyParentTid()), client_tid(-1), mode(mode),
	  iocall_handler(handler), msg_ext(mode), rp_ext(mode) {}

IONotifier_RX::IONotifier_RX() : IONotifier(iocall_t::Getc, iocall_handler_RX) { NameTask("IONotifier_RX"); }
IONotifier_TX::IONotifier_TX() : IONotifier(iocall_t::Putc, iocall_handler_TX) { NameTask("IONotifier_TX"); }

void IONotifier::Release() {
	int garbage;
	Send<IOMessage, int>(Tid(), IOMessage(iocall_t::Release), garbage, message_t::IO_WORKER);
}
char IONotifier_RX::Getc() {
	Send<IOMessage, IOMessage>(Tid(), msg_ext, rp_ext, message_t::IO_WORKER);
	return rp_ext.ch;
}
void IONotifier_TX::Putc(char ch) {
	msg_ext.ch = ch;
	Send<IOMessage, IOMessage>(Tid(), msg_ext, rp_ext, message_t::IO_WORKER);
}


// ================================ //
// ===== IO Server Components ===== //
// ================================ //

void IOServer::receive() {
	Receive<IOMessage>(&stid, msg_int, message_t::IO_SERVER);
}
void IOServer::process() {
	// Dispatch update
	switch (msg_int.id) {
		case iocall_t::Acquire:	 iocall_Acquire(); break;
		case iocall_t::Awaiting: iocall_Awaiting(); break;
		default: break;		// ignore
	}
}
void IOServer::reply(int rtid) {
	Reply<IOMessage>(rtid, rp_int, message_t::IO_SERVER);
}


// ========================= //
// ===== IO Server API ===== //
// ========================= //

void IOServer::iocall_Acquire() {
	// line selection variables
	IOBench* bench;
	IONotifier* worker;

	// figure out which line awaiting
	switch (static_cast<io_t>(msg_int.tid)) {
		case io_t::RX:
			bench = &rx_bench;
			worker = rx_notifier;
			break;
		case io_t::TX:
			bench = &tx_bench;
			worker = tx_notifier;
			break;
		default: return;
	}

	// handle logic - same for both rx/tx lines
	// stid == client_tid
	bench->push_front(stid);
	if (bench->size() > 1) { return; }

	// if line empty (except incoming client), form mutual exclusion pairing
	iocall_unblock_worker(worker, bench);
}

void IOServer::iocall_Awaiting() {
	// line selection variables
	IOBench* bench;
	IONotifier* worker;

	// figure out which line awaiting
	if (msg_int.tid == rx_notifier->Tid()) {
		bench = &rx_bench;
		worker = rx_notifier;
	} else if (msg_int.tid == tx_notifier->Tid()) {
		bench = &tx_bench;
		worker = tx_notifier;
	} else { return; }


	// handle logic - same for both rx/tx lines
	bench->pop_back();
	if (bench->empty()) { return; }

	// if line non-empty (more clients awaiting), form mutual exclusion pairing
	iocall_unblock_worker(worker, bench);
}

void IOServer::iocall_unblock_worker(IONotifier* worker, IOBench* bench) {
	// acknowledge client
	int client_tid = bench->back();
	rp_int = IOMessage(iocall_t::Acquire, 0);
	reply(client_tid);

	// acknowledge notifier worker
	rp_int = IOMessage(iocall_t::Awaiting, client_tid);
	reply(worker->Tid());
}


// ======================================= //
// ===== IO Server Interface Helpers ===== //
// ======================================= //

void worker_puts(IONotifier_TX* worker, const char* buf) {
	while (*buf) {
		worker->Putc(*buf);
		buf++;
	}
}
void worker_vprintf(IONotifier_TX* worker, const char* fmt, va_list va) {
	// initialize iterator structs
	char ch, buf[12];
	
	// perform write operations as needed
	while ((ch = *(fmt++))) {
		if (ch != '%') {
			worker->Putc(ch);
			continue;
		}
		ch = *(fmt++);
		switch(ch) {
		case 'u':
			ui2a(va_arg(va, unsigned int), 10, buf);
			worker_puts(worker, buf);
			break;
		case 'd':
			i2a(va_arg(va, int), buf);
			worker_puts(worker, buf);
			break;
		case 'x':
			ui2a(va_arg(va, unsigned int), 16, buf);
			worker_puts(worker, "0x");
			worker_puts(worker, buf);
			break;
		case 'b':
			ui2a(va_arg(va, unsigned int), 2, buf);
			worker_puts(worker, "0b");
			worker_puts(worker, buf);
			break;
		case 'p':
			ui2a(va_arg(va, unsigned long), 16, buf);
			worker_puts(worker, "0x");
			worker_puts(worker, buf);
			break;
		case 's':
			worker_puts(worker, va_arg(va, char*));
			break;
		case 'c':
			worker->Putc(va_arg(va, int));
			break;
		case '%':
			worker->Putc(ch);
			break;
		case '\0':
			va_end(va);
			worker->Release();
			return;
		}
	}
}
void worker_vprintf(IONotifier_TX* worker, const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	worker_vprintf(worker, fmt, va);
	va_end(va);
}


// =============================== //
// ===== IO Server Interface ===== //
// =============================== //

void IOServer::Acquire(io_t mode) {
	msg_ext.id = iocall_t::Acquire;
	msg_ext.tid = static_cast<int>(mode);
	Send<IOMessage, IOMessage>(Tid(), msg_ext, rp_ext, message_t::IO_SERVER);
}

char IOServer::Getc() {
	// acquire mutual exclusion of RX line
	Acquire(io_t::RX);
	IONotifier_RX* worker = rx_notifier;

	// perform read operations as needed
	char ch = worker->Getc();

	// release mutual exclusion of RX line through worker
	worker->Release();
	return ch;
}

void IOServer::Putc(char ch) {
	// acquire mutual exclusion of TX line
	Acquire(io_t::TX);
	IONotifier_TX* worker = tx_notifier;

	// perform write operations as needed
	worker->Putc(ch);

	// release mutual exclusion of TX line through worker
	worker->Release();
}
void IOServer::Puts(const char* buf) {
	// acquire mutual exclusion of TX line
	Acquire(io_t::TX);
	IONotifier_TX* worker = tx_notifier;

	// perform write operations as needed
	worker_puts(worker, buf);

	// release mutual exclusion of TX line through worker
	worker->Release();
}
void IOServer::Printf(const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	VPrintf(fmt, va);
	va_end(va);
}
void IOServer::VPrintf(const char* fmt, va_list va) {
	// acquire mutual exclusion of TX line
	Acquire(io_t::TX);
	IONotifier_TX* worker = tx_notifier;

	// perform write operations as needed
	worker_vprintf(worker, fmt, va);
	
	// release mutual exclusion of TX line through worker
	worker->Release();
}
void IOServer::PosnPrintf(int row, int col, const char* fmt, va_list va) {
	// acquire mutual exclusion of TX line
	Acquire(io_t::TX);
	IONotifier_TX* worker = tx_notifier;

	// perform migration to position
	worker_puts(worker, "\033[s");
	worker_vprintf(worker, "\033[%d;%dH", row, col);
	
	// perform the vprintf
	worker_vprintf(worker, fmt, va);

	// restore position before releasing TX line
	worker_puts(worker, "\033[u");
	worker->Release();
}
void IOServer::PosnPrintf(const char* posn, const char* fmt, va_list va) {
	// acquire mutual exclusion of TX line
	Acquire(io_t::TX);
	IONotifier_TX* worker = tx_notifier;

	// perform migration to position
	worker_puts(worker, "\033[s");
	worker_puts(worker, posn);
	
	// perform the vprintf
	worker_vprintf(worker, fmt, va);

	// restore position before releasing TX line
	worker_puts(worker, "\033[u");
	worker->Release();
}
