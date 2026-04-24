#pragma once

#include <lib452.h>

// Forward declarations
class MKServer;
class Courier_MK_CAN;
class Courier_CAN_MK;
class Courier_MK_UI;


// =========================== //
// === Marklin Server Data === //
// =========================== //

enum class mkcall_t {
	Transmit,		// transmit command on behalf of client (to track data)
	CANTransmit,	// by (marklin  -> can) courier
	CANReceive,		// by (marklin <-  can) courier
	Data,			// by (marklin  -> ui) courier
	AwaitSensor,	// receive on behalf of client, notify when ready
};

typedef enum mkcall_error_t {
	MKCALL_OK     = 0,
	MKCALL_NOT_OK = -1,
} mkcall_error_t;

// Requisition type (* -> marklin server)
// Vary reply type, client/courier responsible for type matching
struct MKMessage {
	mkcall_t id;
	int tid;
	MarklinFrame frame;
  public:
	MKMessage(MKMessage&) = default;
	MKMessage(mkcall_t id=mkcall_t::Transmit);
	MKMessage(mkcall_t id, MarklinFrame frame);
	MKMessage(MarklinFrame frame);
};


// ====================== //
// === Marklin Server === //
// ====================== //

// global instance
constexpr const char MK_SERVER_NAME[] = "marklin server";
MKServer& mk_server();

server(MKServer,
	// centralized track logical data
	TrackMeta meta;

	// wait benches
	static const int CAP = 20;
	Buffer<MKMessage,CAP> tx_bench;
	Buffer<int,CAP> rx_bench;

	// couriers
	Courier_MK_CAN* tx_courier;
	Courier_CAN_MK* rx_courier;
	Courier_MK_UI* ui_courier;
	bool ui_courier_avail;

	// message passing
	MKMessage msg, rp;
	int stid;

  private:
	// server abstraction contract
	void receive();
	void process();
	void reply(int rtid);

	// server request handlers
	void mkcall_Transmit();
	void mkcall_CAN_Transmit();
	void mkcall_CAN_Receive();
	void mkcall_AwaitSensor();

	// helpers
	void mkcall_unblock_tx();
	friend MKServer& mk_server();
	void init();
	sens_t parse_sensor_frame(MarklinFrame& frame);

  public:
	MKServer();

	// train commands
	void tr(uint32_t train, uint16_t level);
	void tr(uint32_t train, mrk_step_t step);
	void dir(uint32_t train, mrk_dir_t dir);
	void rv(uint32_t train);
	void fn(uint32_t train, uint8_t func, mrk_val_t val);

	// track commands
	void sw(uint32_t turnout, sw_posn_t posn);
	void sys(mrk_sys_t command);

	// configuration and subscription services
	void ResetTrack();
	sens_t AwaitSensor();
	const TrackMeta& GetMeta() const;
	void HaltTrains();
); // MKServer
