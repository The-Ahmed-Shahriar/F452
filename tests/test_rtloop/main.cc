#include "system/devices/timer.h"
#include "config.h"
#include "debug.h"
#include "services.h"
#include "syscalls.h"

#define LOG(fmt, ...) DLOG(C_PURPLE, "AwaitEvent", fmt __VA_OPT__(, __VA_ARGS__))
#define RT_LOG(fmt, ...) DLOG(C_BLUE, "Timer", fmt __VA_OPT__(, __VA_ARGS__))


// =================== //
// === Main Driver === //
// =================== //

void rtloop() {
	const int DIV = 1000000 / C1_FREQUENCY;
	Time_t INTERVAL(C1_FREQUENCY);
	Time_t target = Time_t();
	int ticks = target.micros() / C1_FREQUENCY;
	int delta;

	// set initial interrupt - the rest are handled by awaitevent
	// timer_set_interrupt(event_t::TIMER_C1, target+INTERVAL);

	// timer loop
	for (;;) {
		// Send(Tick);
		
		do {
			ticks += 1;
			target = target + INTERVAL;
			delta = target.delta(Time_t());
		} while (delta < 0);

		// timer_set_interrupt(event_t::TIMER_C1, target);
		AwaitEvent(event_t::TIMER_C1, target.micros());

		// output every second
		if ((ticks % DIV) == 0) {
			RT_LOG("[%d] Stat: %uus, %d/%u", ticks, Time_t().micros(), delta, C1_FREQUENCY);
		}
	}
}

// To configure the application, please find the settings at rps.h -> Config
void main() {
	name_server();
	LOG("in main");

	Create(1, rtloop);
	for (int i = 0; i < 1000; ++i) {
		LOG("printing %d", i);
	}
}
