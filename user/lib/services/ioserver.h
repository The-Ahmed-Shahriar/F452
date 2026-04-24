#pragma once

#include <stdarg.h>
#include <stdint.h>
#include "containers/buffer.h"
#include "core/message.h"
#include "core/task.h"
#include "config.h"


// ====================== //
// === IO Server Data === //
// ====================== //

typedef Buffer<int,NUM_TASKS-3> IOBench;

enum class iocall_t {
	Acquire, Release, Awaiting,
	Getc, Putc
};

typedef enum iocall_error_t {
	IOCALL_OK     = 0,
	IOCALL_NOT_OK = -1,
} iocall_error_t;

struct IOMessage {
	iocall_t id;
	char ch;			// client <-> notifier: UART characters
	int tid;			// server  -> notifier: client tid
  public:
	IOMessage(IOMessage&) = default;
	IOMessage(iocall_t id=iocall_t::Awaiting);
	IOMessage(iocall_t id, char ch);
	IOMessage(iocall_t id, int tid);
};


// ==================================== //
// === IO Server Smart Worker Tasks === //
// ==================================== //

using IOWorkUnit = char(*)(char);

task(IONotifier,
	// internal message feedback
	IOMessage msg_int, rp_int;
	int server_tid, client_tid;
	
	// interrupt control logic
	iocall_t mode;
	IOWorkUnit iocall_handler;
	void main();

  protected:
  	// external message for direct communication
	IOMessage msg_ext, rp_ext;
	IONotifier(iocall_t mode, IOWorkUnit handler);

  public:
	void Release();
); // IONotifier

class IONotifier_RX : public IONotifier {
  public:
	IONotifier_RX();
	char Getc();
}; // IONotifier_RX

class IONotifier_TX : public IONotifier {
  public:
	IONotifier_TX();
	void Putc(char ch);
}; // IONotifier_TX


// ================= //
// === IO Server === //
// ================= //

server(IOServer,
	// local data
	IOBench rx_bench;
	IOBench tx_bench;
	IONotifier_RX* rx_notifier;
	IONotifier_TX* tx_notifier;

	// internal message passing
	IOMessage msg_int, rp_int;
	int stid;
	// external message passing
	IOMessage msg_ext, rp_ext;

  private:
	// server abstraction contract
	void receive();
	void process();
	void reply(int rtid);

	// direct communication implementations
	void iocall_Acquire();
	void iocall_Awaiting();
	void iocall_unblock_worker(IONotifier* worker, IOBench* bench);
	
	// direct communication: primitives (avoid use - must release after use)
	void Acquire(io_t mode);
	
  public:
	IOServer();

	// direct communication: input wrappers (safe to use as usual)
	char Getc();

	// direct communication: output wrappers (safe to use as usual)
	void Putc(char ch);
	void Puts(const char* buf);
	void Printf(const char* fmt, ...);
	// for compatibility
	void VPrintf(const char* fmt, va_list va);
	void PosnPrintf(int row, int col, const char* fmt, va_list va);
	void PosnPrintf(const char* posn, const char* fmt, va_list va);
); // IOServer
