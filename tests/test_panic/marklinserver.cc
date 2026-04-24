#include <lib452.h>
#include "marklinserver.h"
#include "ui.h"


// ============================== //
// === Marklin - CAN Couriers === //
// ============================== //

task(Courier_MK_CAN,
  private:
  	void main() {
		const int from_server = MyParentTid();
		for (;;) {
			MKMessage req = {mkcall_t::CANTransmit};
			Send<MKMessage,MKMessage>(from_server, req, req, message_t::MK_SERVER);
			can_server().TransmitFrame(req.frame);
		}
	}
  public:
	Courier_MK_CAN() {}
); // Courier_MK_CAN

task(Courier_CAN_MK,
  private:
  	void main() {
		const int to_server = MyParentTid();
		for (;;) {
			MKMessage req = {mkcall_t::CANReceive, can_server().ReceiveFrame()};
			Send<MKMessage,MKMessage>(to_server, req, req, message_t::MK_SERVER);
		}
	}
  public:
	Courier_CAN_MK() {}
); // Courier_CAN_MK


// ============================== //
// === Marklin - CAN Couriers === //
// ============================== //

task(Courier_MK_UI,
  private:
	void main() {
		const int from_server = MyParentTid();
		UIMessage msg;
		for (;;) {
			MKMessage req = {mkcall_t::Data};
			Send<MKMessage,UIMessage>(from_server, req, msg, message_t::MK_SERVER);
			ui_server().Data(msg);
		}
	}
);


// =============================== //
// ===== Marklin Server Data ===== //
// =============================== //

MKMessage::MKMessage(mkcall_t id) : id(id), tid(MyTid()), frame() {}
MKMessage::MKMessage(mkcall_t id, MarklinFrame frame) : id(id), tid(MyTid()), frame(frame) {}
MKMessage::MKMessage(MarklinFrame frame) : id(mkcall_t::Transmit), tid(MyTid()), frame(frame) {}

// Global Marklin Server instance
MKServer& mk_server() {
	static bool first = true;
	static MKServer* mks = Create<MKServer, SERVER_PRIO>();
	if (first) { mks->init(); first = false; }
	return *mks;
}

// Marklin server constructor, with support for singleton global state
MKServer::MKServer() : Super(MK_SERVER_NAME), ui_courier_avail(true), stid(-1) {
	// initialize tx courier
	tx_courier = Create<Courier_MK_CAN,SERVER_PRIO-1>();
	Assert((tx_courier != nullptr), "Failed to create MK->CAN courier!");
	receive();
	Assert(msg.id == mkcall_t::CANTransmit, "MK->CAN courier init rendezvous failure");

	// initialize rx courier
	rx_courier = Create<Courier_CAN_MK,SERVER_PRIO-1>();
	Assert((rx_courier != nullptr), "Failed to create CAN->MK courier!");

	// initialize ui courier
	ui_courier = Create<Courier_MK_UI,SERVER_PRIO-1>();
	Assert((ui_courier != nullptr), "Failed to create MK->UI courier!");
	receive();
	Assert(msg.id == mkcall_t::Data, "MK->UI courier init rendezvous failure");
}

void MKServer::init() {
	// start by halting the system (all train speed set to zero)
	sys(mrk_sys_t::HALT);
	sys(mrk_sys_t::CYCLE);

	// Reset all trains to zero speed, forward heading, and lights on
	for (int idx = 0; idx < NUM_TRAINS; ++idx) {
		uint32_t train = TRAINS[idx];
		tr(train, 0);
		dir(train, mrk_dir_t::FRWD);
		fn(train, 0, mrk_val_t::ON);	// turn lights on
	}

	// captive loop (set all switches to curved)
	for (uint32_t sid = 1; sid <= NUM_SWITCHES_S; ++sid) {
		sw(sid, SW_CURVED);
	}
	sw(SW_0_0, SW_CURVED);
	sw(SW_1_0, SW_CURVED);
	track.set_sw_posn(SW_0_1, SW_STRAIGHT);
	track.set_sw_posn(SW_1_1, SW_STRAIGHT);

	// Conclude by turning the system back on
	sys(mrk_sys_t::GO);
}


// ===================================== //
// ===== Marklin Server Components ===== //
// ===================================== //

void MKServer::receive() {
	Receive<MKMessage>(&stid, msg, message_t::MK_SERVER);
}
void MKServer::process() {
	// Dispatch update
	switch (msg.id) {
		case mkcall_t::Transmit: 	mkcall_Transmit(); break;
		case mkcall_t::CANTransmit: mkcall_CAN_Transmit(); break;
		case mkcall_t::CANReceive: 	mkcall_CAN_Receive(); break;
		case mkcall_t::Data: 		ui_courier_avail = true; break;
		default: break;		// ignore
	}

	if (ui_courier_avail && (track.sens_modified() || track.sw_modified() || track.tr_modified())) {
		ui_courier_avail = false;
		Reply<UIMessage>(ui_courier->Tid(), {uicall_t::Data, &track}, message_t::MK_SERVER);
	}
}
void MKServer::reply(int rtid) {
	Reply<MKMessage>(rtid, rp, message_t::MK_SERVER);
}


// ============================== //
// ===== Marklin Server API ===== //
// ============================== //

void MKServer::mkcall_Transmit() {
	Assert(!tx_bench.full(), "Too many transmitting clients (%d)", tx_bench.size()+1);
	tx_bench.push_front(msg);
	if (tx_bench.size() > 1) { return; }
	mkcall_unblock_tx();
}

void MKServer::mkcall_CAN_Transmit() {
	// unblock waiting client if any
	Assert(!tx_bench.empty(), "Transmit bench already empty");
	rp = tx_bench.pop_back();
	reply(rp.tid);
	
	// queue next transmission if any
	if (tx_bench.empty()) { return; }
	mkcall_unblock_tx();
}

void MKServer::mkcall_CAN_Receive() {
	MarklinFrame& fr = msg.frame;
	if (fr.cmd == MRK_S88_EVENT) {
		uint16_t sensor = (((uint16_t)fr.data[2]) << 8) | (fr.data[3]);
		sens_val_t val = (fr.data[5]) ? SENS_ON : SENS_OFF;
		track.set_sens(sensor, val);
	}
	reply(stid);
}

void MKServer::mkcall_unblock_tx() {
	rp = tx_bench.back();
	reply(tx_courier->Tid());
}


// ==================================== //
// ===== Marklin Server Interface ===== //
// ==================================== //

static bool rv_in_progress = false;

void MKServer::tr(uint32_t train, uint16_t speed) {
	while (rv_in_progress) { Yield(); }
	track.set_tr_step(train, speed);
	req = {marklin_cmd_tr(train, speed)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::dir(uint32_t train, mrk_dir_t dir) {
	req = {marklin_cmd_dir(train, dir)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::rv(uint32_t train) {
	// set train to halt
	rv_in_progress = true;
	req = {marklin_cmd_tr(train, 0)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);

	// reverse the direction after delay
	Delay(400);
	req = {marklin_cmd_dir(train, mrk_dir_t::FLIP)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);

	// reset train speed to last recorded speed (may change through duration of this - RACE!)
	uint16_t speed = track.get_tr_step(train);
	req = {marklin_cmd_tr(train, speed)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
	rv_in_progress = false;
}

void MKServer::fn(uint32_t train, uint8_t func, mrk_val_t val) {
	req = {marklin_cmd_fn(train, func, val)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::sw(uint32_t turnout, sw_posn_t posn) {
	track.set_sw_posn(turnout, posn);
	req = {marklin_cmd_sw(turnout, posn)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::sys(mrk_sys_t command) {
	req = {marklin_cmd_sys(command)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}
