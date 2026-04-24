#include <stdbool.h>
#include "containers/buffer.h"
#include "core/syscall.h"
#include "system/devices/uart.h"
#include "config.h"
#include "debug.h"
#include "rps.h"

#define RPS_PRINT(fmt, ...) DLOG(C_BLUE, "RPS", fmt __VA_OPT__(, __VA_ARGS__))

// #define RPS_DLOG(fmt, ...) DLOG(C_RED, "SERVER DEBUG", fmt __VA_OPT__(, __VA_ARGS__))
#define RPS_DLOG(fmt, ...)


// ====================== //
// ===== RPS Server ===== //
// ====================== //

struct rps_state_t {
	int id;
	bool received_ready;
	rps_call_t call;
	rps_play_t play;
	rps_state_t* opponent;
  public:
	rps_state_t();
}; // rps_state_t


class RPSServer {
	// internal logic members
	Buffer<int,2> wait_bench;
	rps_state_t track[NUM_TASKS];
	// communication members
	int player;
	rps_msg_t msg;
  public:
	RPSServer();

	// server interface methods
	void receive();
	void process();
	void reply(int player, rps_ret_t ack=rps_ret_t::ACK);

  private:
	// rps api methods
	void rpscall_Signup();
	void rpscall_Play();
	void rpscall_Quit();

	// helper methods
	void pair_up();
	void rebalance_quorum(int me);
	void play_rps(int me, int you);
}; // RPSServer


// ========================== //
// ===== Initialization ===== //
// ========================== //

RPSServer::RPSServer() : wait_bench(), player(-1), msg() {
	for (int i = 0; i < NUM_TASKS; ++i) { track[i].id = i; }
	// Logging format
	RPS_PRINT("");
	RPS_PRINT("\t%sRPS Logging Format%s:", C_YELLOW, C_WHITE);
	RPS_PRINT("\t<arrow> (<player_tid>) <rps_call> [<arg>]");
	RPS_PRINT("\t<arrow> : \"<---\" is server receiving");
	RPS_PRINT("\t          \"--->\" is server replying");
	RPS_PRINT("");
	RPS_PRINT("=============================================================");
	RPS_PRINT("");
}

rps_state_t::rps_state_t() : id(-1), received_ready(false), call(rps_call_t::Signup),
							 play(rps_play_t::ROCK), opponent(nullptr) {}

void run_rps_server() {
	RegisterAs(RPS_SERVER_NAME);
	RPSServer server;
	for (;;) {
		server.receive();
		server.process();
		// server.reply();
	}
}

int create_rps_server() {
	return Create(RPS_SRV_PRIO, run_rps_server);
}


// ============================ //
// ===== Server Interface ===== //
// ============================ //

void RPSServer::receive() {
	// save call state immediately and only on receive
	(void)Receive(&player, (char*)(&msg), sizeof(rps_msg_t));
	track[player].call = msg.call;
	track[player].play = msg.play;
	track[player].received_ready = true;

	// log request
	const char* callname = RPS_CALL_NAMES[static_cast<int>(msg.call)];
	if (msg.call == rps_call_t::Play) {
		const char* playname = RPS_NAMES[static_cast<int>(msg.play)];
		RPS_PRINT("<--- (%d) %s %s", player, callname, playname);
	} else {
		RPS_PRINT("<--- (%d) %s", player, callname);
	}
}

void RPSServer::reply(int player, rps_ret_t ret) {
	// log response
	const char* callname = RPS_CALL_NAMES[static_cast<int>(track[player].call)];
	RPS_PRINT("---> (%d) %s", player, callname);

	// need to receive a msg when player ready to proceed for next command
	track[player].received_ready = false;

	// send repsonse
	(void)Reply(player, (char*)(&ret), sizeof(ret));
}

void RPSServer::process() {
	// multiplex through rps call types
	switch (msg.call) {
		case rps_call_t::Signup:
			rpscall_Signup(); break;
		case rps_call_t::Play:
			rpscall_Play(); break;
		case rps_call_t::Quit:
			rpscall_Quit(); break;
		default:
			reply(player, rps_ret_t::ERR);
	}
}


// ================================ //
// ===== RPS API Call Helpers ===== //
// ================================ //

// Brevity for signup acknowledgements
#define signup_ack(playa) \
	if (track[playa].call == rps_call_t::Signup) { \
		reply(playa); \
	}

// Sanity check for opponent pointer
#define opp_check() \
	if (track[player].opponent == nullptr) { \
		RPS_PRINT("%serror%s: missing opponent for player %d", C_RED, C_WHITE, player); \
		reply(player, rps_ret_t::ERR); \
		return; \
	}

void RPSServer::pair_up() {
	// prerequisite: wait_bench is full
	int you = wait_bench.pop_back();
	int me = wait_bench.pop_back();
	RPS_DLOG("Partnering: %d and %d", you, me);
	track[me].opponent = &track[you];
	track[you].opponent = &track[me];

	// ack both players for signup call
	signup_ack(you);
	signup_ack(me);

	// set both players to expect another message to proceed
	track[me].received_ready = false;
	track[you].received_ready = false;
}

void RPSServer::rebalance_quorum(int me) {
	// no waiting players ? => wait at bench
	wait_bench.push_front(me);
	if (wait_bench.full()) { pair_up(); }
}

void RPSServer::play_rps(int me, int you) {
	// use natural order of rps_play_t enum to compute result
	int my_play = static_cast<int>(track[me].play);
	int your_play = static_cast<int>(track[you].play);
	int res = (3 + your_play - my_play) % 3;

	// log result
	RPS_PRINT("");
	RPS_PRINT("%sGAME%s:", C_GREEN, C_WHITE);
	RPS_PRINT("\tPlayer %d plays %s ...", you, RPS_NAMES[your_play]);
	RPS_PRINT("\tPlayer %d plays %s ...", me, RPS_NAMES[my_play]);
	if (res == 0) {
		RPS_PRINT("\tTie!");
	} else {
		int winner = (res == 1) ? you : me;
		RPS_PRINT("\tPlayer %d wins!", winner);
	}
	RPS_PRINT("");
	RPS_PRINT("Press <Enter> to continue...");
	while (uart_getc() != '\r');
	RPS_PRINT("");

	// reset both players and ack for play call
	track[you].opponent = nullptr; reply(you);
	track[me].opponent = nullptr;  reply(me);

	// push players back into the queue
	wait_bench.push_front(you);
	if (wait_bench.full()) {
		pair_up();
		wait_bench.push_front(me);
	} else {
		wait_bench.push_front(me);
		pair_up();
	}
}


// ============================== //
// ===== RPS API Call Impls ===== //
// ============================== //

void RPSServer::rpscall_Signup() {
	// put player onto queue
	wait_bench.push_front(player);
	// pair two players if possible
	if (wait_bench.full()) { pair_up(); }
}

void RPSServer::rpscall_Quit() {
	// check if opponent already played move (cooperate)
	opp_check();
	if (track[player].opponent->call == rps_call_t::Play) {
		rebalance_quorum(track[player].opponent->id);
	}

	// REVIEW: corner case: signup ==> quit, no other players
	// handled! - staying in queue is no problem since already in dead/Quit state
	
	// reset player state and conclude with ack for quit call
	track[player].call = rps_call_t::Quit;
	track[player].opponent = nullptr;
	reply(player);
}

void RPSServer::rpscall_Play() {
	// logical prerequisite: opponent exists
	opp_check();
	rps_state_t& me = track[player];
	rps_state_t& you = *me.opponent;

	// decide next action based on opponent's last state
	switch (you.call) {
		case rps_call_t::Signup:
			break;
		case rps_call_t::Play:
			if (you.received_ready) { play_rps(me.id, you.id); } break;
		case rps_call_t::Quit:
			rebalance_quorum(me.id); break;
		default:
			reply(player, rps_ret_t::ERR); return;
	}
	// do NOT conclude with ack for play call here - done in play_rps
}
