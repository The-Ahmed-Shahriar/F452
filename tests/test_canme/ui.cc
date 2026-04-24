#include "ui.h"


// ============================== //
// ===== Clock Display Task ===== //
// ============================== //

void UIClock::main() {
	for (;;) {
		ticks += 10;
		DelayUntil(ticks);

		// update tenths
		tenths = (tenths + 1) % 10;
		if (tenths > 0) { print(); continue; }
		
		// update seconds
		seconds = (seconds + 1) % 60;
		if (seconds == 10) { pad_seconds = '\0'; }
		if (seconds > 0) { print(); continue; }
		pad_seconds = '0';
		
		// update minutes
		minutes = (minutes + 1) % 60;
		if (minutes == 10) { pad_minutes = '\0'; }
		print();
	}
}

void UIClock::print() {
	Printf(
		"\033[s\033[H\033[K%s%c%d:%c%d.%d%s\033[u",
		C_CYAN,
		pad_minutes, minutes,
		pad_seconds, seconds,
		tenths,
		C_RESET
	);
}

UIClock::UIClock() : ticks(Time()) {
	tenths = (ticks / 10) % 10;
	seconds = (ticks / 100) % 60;
	minutes = (ticks / 100) / 60;

	pad_minutes = (minutes < 10) ? '0' : '\0';
	pad_seconds = (seconds < 10) ? '0' : '\0';
}
