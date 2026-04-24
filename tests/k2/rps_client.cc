#include "core/syscall.h"
#include "debug.h"
#include "rps.h"

// #define RPS_DLOG(fmt, ...) DLOG(C_YELLOW, "CLIENT DEBUG", fmt __VA_OPT__(, __VA_ARGS__))
#define RPS_DLOG(fmt, ...) 


// ================== //
// === RPS Client === //
// ================== //

class RPSClient {
	const int server_tid, tid;
  public:
	RPSClient();
	int get_tid() const;
	rps_ret_t send(rps_call_t call, rps_play_t play=rps_play_t::ROCK) const;
	rps_play_t play(int iter) const;
}; // RPSClient


// ========================== //
// ===== Initialization ===== //
// ========================== //

void run_rps_client() {
	RPSClient client;
	client.send(rps_call_t::Signup);
	for (int i = 0; i < 1+client.get_tid(); ++i) {
		client.send(rps_call_t::Play, client.play(i));
	}
	client.send(rps_call_t::Quit);
}

int create_rps_client() {
	return Create(RPS_CLI_PRIO, run_rps_client);
}


// ============================ //
// ===== Client Interface ===== //
// ============================ //

RPSClient::RPSClient() : server_tid(WhoIs(RPS_SERVER_NAME)), tid(MyTid()) {
	RPS_DLOG("server: %d  |  me: %d", server_tid, tid);
}

int RPSClient::get_tid() const { return tid; }

rps_ret_t RPSClient::send(rps_call_t call, rps_play_t play) const {
	rps_msg_t msg{call, play};
	rps_ret_t ret;
	RPS_DLOG(
		"sending: {%d, %d}",
		static_cast<int>(msg.call),
		static_cast<int>(msg.play)
	);
	RPS_DLOG(
		"sending: {%s, %s}",
		RPS_CALL_NAMES[static_cast<int>(msg.call)],
		RPS_NAMES[static_cast<int>(msg.play)]
	);
	(void)Send(server_tid, (char*)(&msg), sizeof(rps_msg_t), (char*)(&ret), sizeof(rps_ret_t));
	RPS_DLOG("receiving: %d", static_cast<int>(ret));
	return ret;
}

rps_play_t RPSClient::play(int iter) const {
	// literally anything less obvious but usually changing works here
	static const int seed = (tid+1) * 452;
	int choice = (seed ^ iter) % 3;
	return static_cast<rps_play_t>(choice);
}
