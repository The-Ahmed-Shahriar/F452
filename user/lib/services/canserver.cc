#include "trains/commands.h"
#include "canserver.h"
#include "syscalls.h"


// ==================== //
// === CAN Notifier === //
// ==================== //

task(CANNotifier,
	const int server_tid;
	CANMessage msg, rp;

	/**
	 * logic:
	 *   keep server updated on any CAN hardware interrupts, *always*
	 */
	void main() {
		for (;;) {
			AwaitEvent(event_t::CAN);
			Send(server_tid, msg, rp, message_t::CAN_SERVER);
		}
	}
  public:
	CANNotifier() : server_tid(MyParentTid()), msg(cancall_t::Event) { NameTask("CANNotifier"); }
);

// ==================== //
// === CAN Notifier === //
// ==================== //

task(CANWorker,
	const int server_tid;
	CANMessage msg;

	/**
	 * input:
	 *   msg.mode :: TX = try transmitting msg.frame | anything else, ignore
	 * output:
	 *   msg.mode :: RX = msg received | TX = msg transmitted
	 */
	bool ready_to_receive() {
		return mcp2515_receive_ready();
	}
	bool ready_to_transmit() {
		return (msg.mode == io_t::TX) && mcp2515_transmit_ready();
	}

	/**
	 * rendezvous with the server
	 * that means return a result (msg) and fetch an ack/job (reply msg)
	 */
	void rendezvous(io_t mode) {
		msg.mode = mode;
		Send<CANMessage,CANMessage>(server_tid, msg, msg, message_t::CAN_SERVER);
	}

	/**
	 * logic:
	 *   Always acknowledge exactly one job to server whether that be an RX or TX job 
	 *   exhaustively. If out of tx jobs, await wakeup server by server, stay idle.
	 */
	void main() {
		bool rx_ready, tx_ready;
		for (;;) {
			while ((rx_ready = ready_to_receive()) || (tx_ready = ready_to_transmit())) {
				if (rx_ready) {
					msg.frame = mcp2515_receive_frame();
					rendezvous(io_t::RX);
					tx_ready = ready_to_transmit();
				}
				if (tx_ready) {
					mcp2515_transmit_frame(msg.frame);
					rendezvous(io_t::TX);
				}
			}
			rendezvous(io_t::NONE);	// indicate idle
		}
	}
  public:
	CANWorker() : server_tid(MyParentTid()), msg(cancall_t::Ready) { NameTask("CANWorker"); }
); // CANWorker


// =========================== //
// ===== CAN Server Data ===== //
// =========================== //

CANMessage::CANMessage(cancall_t id) : id(id), mode(io_t::NONE), frame() {}
CANMessage::CANMessage(cancall_t id, MarklinFrame frame) : id(id), mode(io_t::NONE), frame(frame) {}

// Global CAN Server instance
CANServer& can_server() {
	static CANServer* cans = Create<CANServer, SERVER_PRIO>();
	return *cans;
}

// IO server constructor, with support for singleton global state
CANServer::CANServer() : Super(CAN_SERVER_NAME), is_idle(false), is_transmit_awaiting_ack(false), stid(-1) {
	NameTask("CANServer");
	
	// initialize hardware notifier task
	notifier = Create<CANNotifier, SERVER_PRIO-1>();
	Assert((notifier != nullptr), "Failed to create CAN hardware notifier!")

	// initialize SPI worker task
	worker = Create<CANWorker, SERVER_PRIO-1>();
	Assert((worker != nullptr), "Failed to create CAN SPI worker!")
}


// ================================= //
// ===== CAN Server Components ===== //
// ================================= //

void CANServer::receive() {
	Receive<CANMessage>(&stid, msg, message_t::CAN_SERVER);
}
void CANServer::process() {
	// dispatch request
	switch (msg.id) {
		case cancall_t::Ready:		cancall_Ready(); break;
		case cancall_t::Event: 		cancall_Event(); break;
		case cancall_t::Transmit: 	cancall_Transmit(); break;
		case cancall_t::Receive: 	cancall_Receive(); break;
		default: break;		// ignore
	}

	// drain receive buffer as much as possible
	while (!rx_bench.empty()) {
		// received frame is an ack for the transmitted frame
		if (is_transmit_awaiting_ack && mrk_is_matching_ack(tx_bench.back(), rx_bench.back())) {
			is_transmit_awaiting_ack = false;
			tx_bench.pop_back();
			rp = {cancall_t::Transmit, rx_bench.pop_back()};
			reply(tx_waiters.pop_back());

		// received frame is a different frame -> feed to any listeners
		} else if (!rx_waiters.empty()) {
			rp = {cancall_t::Receive, rx_bench.pop_back()};
			reply(rx_waiters.pop_back());

		// no other receive drain conditions
		} else { break; }
	}
}
void CANServer::reply(int rtid) {
	Reply<CANMessage>(rtid, rp, message_t::CAN_SERVER);
}


// ========================== //
// ===== CAN Server API ===== //
// ========================== //

void CANServer::cancall_Ready() {
	switch (msg.mode) {

	// on received: buffer frame, feed any waiting
	// REVIEW: drop older frames if overflowing
	case io_t::RX:
		if (rx_bench.full()) { rx_bench.pop_back(); }
		rx_bench.push_front(msg.frame);
		cancall_wakeup_worker();
		break;
		
	// on transmitted: unblock client task that requested that transmission
	case io_t::TX:
		is_transmit_awaiting_ack = true;
		cancall_wakeup_worker();
		break;

	// on idle: don't unblock task, raise idle status flag
	case io_t::NONE:
		is_idle = true;
		break;

	// panic otherwise
	default: Assert(false, "CAN notifier in impossible state!");
	}
}

void CANServer::cancall_Event() {
	if (is_idle) { cancall_wakeup_worker(); }
	reply(stid);	// always unblock notifier
}

void CANServer::cancall_Transmit() {
	tx_waiters.push_front(stid);
	tx_bench.push_front(msg.frame);
	if (is_idle) { cancall_wakeup_worker(); }
}

void CANServer::cancall_Receive() {
	rx_waiters.push_front(stid);
}

// wakeup worker, at **any** state
void CANServer::cancall_wakeup_worker() {
	rp.id = cancall_t::Ready;
	if (!is_transmit_awaiting_ack && !tx_bench.empty()) {
		rp.mode = io_t::TX;
		rp.frame = tx_bench.back();
	} else {
		rp.mode = io_t::RX;
	}
	if (is_idle) { is_idle = false; }
	reply(worker->Tid());
}


// ================================ //
// ===== CAN Server Interface ===== //
// ================================ //

MarklinFrame CANServer::ReceiveFrame() {
	static CANMessage req(cancall_t::Receive);
	Send<CANMessage,CANMessage>(Tid(), req, req, message_t::CAN_SERVER);
	Assert(req.id == cancall_t::Receive, "");
	return req.frame;	// operation
}

void CANServer::TransmitFrame(MarklinFrame frame) {
	static CANMessage req(cancall_t::Transmit);
	req.frame = frame;	// operation
	Send<CANMessage,CANMessage>(Tid(), req, req, message_t::CAN_SERVER);
	Assert(req.id == cancall_t::Transmit, "");
}
