#include <lib452.h>
#include "control/trackserver.h"
#include "marklinserver.h"
#include "uiserver.h"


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
	Courier_MK_CAN() { NameTask("Courier: MK->CAN"); }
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
	Courier_CAN_MK() { NameTask("Courier: CAN->MK"); }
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
  public:
	Courier_MK_UI() { NameTask("Courier: MK->UI"); }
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
	NameTask("MKServer");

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
	sys(mrk_sys_t::GO);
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
	ResetTrack();

	// Conclude by turning the system back on
	sys(mrk_sys_t::GO);
}

// REVIEW:
sens_t MKServer::parse_sensor_frame(MarklinFrame& frame) {
	Assert(frame.cmd == MRK_S88_EVENT, "not a sensor frame");
	uint16_t id = (((uint16_t)frame.data[2]) << 8) | (frame.data[3]);
	sens_val_t val = (frame.data[5]) ? SENS_ON : SENS_OFF;
	return sens_t(id, val);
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
		case mkcall_t::AwaitSensor: mkcall_AwaitSensor(); break;
		default: break;		// ignore
	}

	if (ui_courier_avail && (meta.sens_modified() || meta.sw_modified() || meta.tr_modified())) {
		ui_courier_avail = false;
		Reply<UIMessage>(ui_courier->Tid(), {uicall_t::Data, &meta}, message_t::MK_SERVER);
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
	// ignore any frame except sensor notification
	MarklinFrame& frame = msg.frame;
	// REVIEW: pickup receives for turnout changes by CS3 box
	if (frame.cmd != MRK_S88_EVENT) { reply(stid); return; }

	// update meta data
	sens_t sens = parse_sensor_frame(frame);
	meta.set_sens(sens.id, sens.state);

	// unblock any subscribers, then the courier
	rp = msg;
	while (!rx_bench.empty()) {
		reply(rx_bench.pop_back());
	}
	reply(stid);
}

void MKServer::mkcall_AwaitSensor() {
	rx_bench.push_front(stid);
}

void MKServer::mkcall_unblock_tx() {
	rp = tx_bench.back();
	reply(tx_courier->Tid());
}


// =============================================== //
// ===== Marklin Server Interface - Commands ===== //
// =============================================== //

static bool rv_in_progress[NUM_TRAINS] = {};
void MKServer::tr(uint32_t train, uint16_t level) {
	// prevent interference with reverse command
	int id = TRAIN_ID(train);
	if (id < NUM_TRAINS) {
		while (rv_in_progress[id]) { Yield(); }
	}

	// issue train speed change
	meta.set_tr_step(train, level);
	MKMessage req = {marklin_cmd_tr(train, level)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::tr(uint32_t train, mrk_step_t step) {
	tr(train, mrk_step_to_level(step));
}

void MKServer::dir(uint32_t train, mrk_dir_t dir) {
	MKMessage req = {marklin_cmd_dir(train, dir)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::rv(uint32_t train) {
	// raise appropriate flag if neccessary
	int id = TRAIN_ID(train);
	if (id < NUM_TRAINS) { rv_in_progress[id] = true; }

	// set train to halt
	MKMessage req = {marklin_cmd_tr(train, 0)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);

	// reverse the direction after delay
	static const int RV_DELAY = 400;
	Delay(RV_DELAY);
	req = {marklin_cmd_dir(train, mrk_dir_t::FLIP)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);

	// reset train speed to last recorded speed (may change through duration of this - RACE!)
	uint16_t speed = meta.get_tr_step(train);
	req = {marklin_cmd_tr(train, speed)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);

	// clear flag once done, if needed
	if (id < NUM_TRAINS) { rv_in_progress[id] = false; }
}

void MKServer::fn(uint32_t train, uint8_t func, mrk_val_t val) {
	MKMessage req = {marklin_cmd_fn(train, func, val)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::sw(uint32_t turnout, sw_posn_t posn) {
	meta.set_sw_posn(turnout, posn);
	MKMessage req = {marklin_cmd_sw(turnout, posn)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}

void MKServer::sys(mrk_sys_t command) {
	MKMessage req = {marklin_cmd_sys(command)};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
}


// =============================================== //
// ===== Marklin Server Interface - Commands ===== //
// =============================================== //

// Position switches into captive loop (set all primary switches to curved)
void MKServer::ResetTrack() {
	// tc: set inner ellipse switches straight
	// all other switches should be curved
	for (uint32_t sid = 1; sid <= NUM_SWITCHES_S; ++sid) {
		switch (sid) {
		case 10: case 13: case 16: case 17:
			sw(sid, SW_STRAIGHT); break;
		default:
			sw(sid, SW_CURVED); break;
		}
	}

	// curve appropriate middle switches
	sw(SW_0_0, SW_CURVED);
	sw(SW_1_0, SW_CURVED);
	meta.set_sw_posn(SW_0_1, SW_STRAIGHT);
	meta.set_sw_posn(SW_1_1, SW_STRAIGHT);
}

sens_t MKServer::AwaitSensor() {
	MKMessage req = {mkcall_t::AwaitSensor};
	Send<MKMessage,MKMessage>(Tid(), req, req, message_t::MK_SERVER);
	return parse_sensor_frame(req.frame);
}

const TrackMeta& MKServer::GetMeta() const {
	return meta;
}

void MKServer::HaltTrains() {
	for (int i = 0; i < NUM_TRAINS; ++i) {
		track_server().tr(TRAINS[i], mrk_step_t::S0);
	}
}
