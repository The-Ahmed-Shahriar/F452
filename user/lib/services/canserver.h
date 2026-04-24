#pragma once

#include "containers/buffer.h"
#include "core/message.h"
#include "core/task.h"
#include "system/devices/mcp2515.h"
#include "config.h"

// Forward declarations
class CANNotifier;
class CANWorker;


// ======================= //
// === CAN Server Data === //
// ======================= //

enum class cancall_t {
	Ready, Event, Transmit, Receive,
};

typedef enum cancall_error_t {
	CANCALL_OK     = 0,
	CANCALL_NOT_OK = -1,
} cancall_error_t;

struct CANMessage {
	cancall_t id;
	io_t mode;
	MarklinFrame frame;
  public:
	CANMessage(CANMessage&) = default;
	CANMessage(cancall_t id=cancall_t::Ready);
	CANMessage(cancall_t id, MarklinFrame frame);
};


// ================== //
// === CAN Server === //
// ================== //

server(CANServer,
	// notification structs
	static const int CAP = 20;
	Buffer<int,CAP> rx_waiters, tx_waiters;
	Buffer<MarklinFrame,CAP> rx_bench, tx_bench;

	// worker tasks
	CANNotifier* notifier;
	CANWorker* worker;

	// control flow flags
	bool is_idle;
	bool is_transmit_awaiting_ack;

	// message passing
	CANMessage msg, rp;
	int stid;

  private:
	// server abstraction contract
	void receive();
	void process();
	void reply(int rtid);

	// direct communication API handlers (assumes line selected)
	void cancall_Ready();
	void cancall_Event();
	void cancall_Transmit();
	void cancall_Receive();

	// helpers
	void cancall_wakeup_worker();

  public:
	CANServer();

	// direct communication methods
	MarklinFrame ReceiveFrame();
	void TransmitFrame(MarklinFrame frame);
); // CANServer
