#include "system/devices/timer.h"
#include "debug.h"
#include "services.h"
#include "syscalls.h"

#define TIMER_LOG(fmt, ...) DLOG(C_YELLOW, "Timer", fmt __VA_OPT__(, __VA_ARGS__))
#define MAIN_LOG(fmt, ...) DLOG(C_RED, "Main", fmt __VA_OPT__(, __VA_ARGS__))


// =================== //
// === Main Driver === //
// =================== //

static const int MINUTES = 1;
static const int SEC_PER_MIN = 60;
static const int MS10_PER_SEC = 100;

// Test timing with periodic delay - test for whether time is being lost
void timer() {
	const int period = MS10_PER_SEC;	// every 100 * 10ms == 1 second
	const int clock_tid = clock_server().Tid();
	int counter = 0, time;
	for (int i = 0; i < MINUTES*SEC_PER_MIN; ++i) {
		time = Delay(period);
		TIMER_LOG("");
		TIMER_LOG("Tick [%d] @%d", ++counter, time);
	}
}

// To configure the application, please find the settings at rps.h -> Config
void main() {
	// Initialize services
	name_server();
	clock_server();
	const int clock_tid = clock_server().Tid();
	const int full_duration = MINUTES*SEC_PER_MIN*MS10_PER_SEC;

	// Run test - full timer (this task) and per-second timer (`timer`)
	MAIN_LOG("booting...");
	(void)Create(2, timer);
	MAIN_LOG("child ?");
	int start = Time();
	MAIN_LOG("Start  [%d]", start);
	int end = DelayUntil(start + full_duration);
	MAIN_LOG("Finish [%d]", end);
}
