#include "uitime.h"


// ================================ //
// ===== Helper Print Methods ===== //
// ================================ //

void UITiming::print_idle() {
	// update every second (ten iterations)
	static const int CAP = 10;
	static int counter = 0;
	if (++counter < CAP) { return; }
	counter = 0;

	// parse into a nice float and formatting
	idletime = Float::fromRaw(IdleTime())*100;
	idletime.toStr(idlebuf, 2);
	const char* color = (idletime < T1) ? C_RED   : (idletime < T2) ? C_YELLOW
						: (idletime < T3) ? C_GREEN : C_PURPLE;

	// print idle time
	PosnPrintf(UI_IDLE_POSN, "        ");
	PosnPrintf(UI_IDLE_POSN, "%s%s%%%s", color, idlebuf, C_RESET);
}

void UITiming::print_time() {
	PosnPrintf(
		UI_CLOCK_POSN, "%s%s%c%d:%c%d.%d%s",
		UI_CLR_LINE, C_CYAN,
		pad_minutes, minutes,
		pad_seconds, seconds,
		tenths, C_RESET
	);
}


// ====================== //
// ===== Main Logic ===== //
// ====================== //

void UITiming::main() {
	for (;;) {
		ticks += 10;
		DelayUntil(ticks);
		// print_idle();

		// update tenths
		tenths = (tenths + 1) % 10;
		if (tenths > 0) { print_time(); continue; }
		
		// update seconds
		seconds = (seconds + 1) % 60;
		if (seconds == 10) { pad_seconds = '\0'; }
		if (seconds > 0) { print_time(); continue; }
		pad_seconds = '0';
		
		// update minutes
		minutes = (minutes + 1) % 60;
		if (minutes == 10) { pad_minutes = '\0'; }
		print_time();
	}
}

UITiming::UITiming() : ticks(Time()) {
	tenths = (ticks / 10) % 10;
	seconds = (ticks / 100) % 60;
	minutes = (ticks / 100) / 60;

	pad_minutes = (minutes < 10) ? '0' : '\0';
	pad_seconds = (seconds < 10) ? '0' : '\0';
}
