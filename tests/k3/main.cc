#include "system/devices/timer.h"
#include "debug.h"
#include "services.h"
#include "syscalls.h"

#define MLOG(fmt, ...) DLOG(C_PURPLE, "Main", fmt __VA_OPT__(, __VA_ARGS__))
#define CLOG(fmt, ...) DLOG(C_YELLOW, "Client", fmt __VA_OPT__(, __VA_ARGS__))


// ================================ //
// === Config Request Mechanism === //
// ================================ //

struct Config_t {
	int prio;
	int delay_interval;
	int num_of_delays;
};


// =================== //
// === Client Task === //
// =================== //

void client() {
	Config_t config;
	int me = MyTid();
	CLOG("(%d) Starting", me);

	int server_tid = MyParentTid();
	Send<int,Config_t>(server_tid, me, config);
	CLOG("(%d) Configured (task %d == prio %d)", me, me, config.prio);

	int clock = clock_server().get_tid();
	int end, start = Time(clock);
	for (int i = 1; i <= config.num_of_delays; ++i) {
		end = Delay(clock, config.delay_interval);
		CLOG(
			"      %d        %d / %d         %d         %d",
			config.delay_interval, i, config.num_of_delays, start, end
		);
		start = end;
	}
	CLOG("(%d) Done", me);
}


// =================== //
// === Main Driver === //
// =================== //

// To configure the application, please find the settings at rps.h -> Config
void main() {
	name_server();
	clock_server();

	const int NUM_CLIENTS = 4;
	int delay_interval[] = {10, 23, 33, 71};
	int num_of_delays[] = {20, 9, 6, 3};
	int prio[] = {3, 4, 5, 6};

	MLOG("Creating clients...");
	int clients[] = {
		Create(prio[0], client),
		Create(prio[1], client),
		Create(prio[2], client),
		Create(prio[3], client)
	};
	int ctid;	// client tid
	int idx;	// client's index here on server

	MLOG("Starting reception...");
	for (int i = 0; i < NUM_CLIENTS; ++i) {
		Receive<int>(&ctid, ctid);
		for (idx = 0; idx < NUM_CLIENTS; ++idx) {
			if (clients[idx] != ctid) { continue; }
			MLOG("Sending config to client %d", ctid);
			Reply<Config_t>(
				ctid,
				{prio[idx], delay_interval[idx], num_of_delays[idx]}
			);
			break;
		}
	}
	MLOG(" Format: Delay  |  Progress  |  Start (ticks)  |  End (ticks)");
	MLOG("==============================================================");
}
