#pragma once

#include <lib452.h>


// ===================== //
// === UI ANSI Chars === //
// ===================== //

// Cursor positions for selective updates
constexpr const char* UI_START_POSN    = "\033[H";
constexpr const char* UI_IDLE_POSN     = "\033[2;57H";
constexpr const char* UI_CLOCK_POSN    = "\033[2;75H";
constexpr const char* UI_TRAIN_POSN    = "\033[8;11H";
constexpr const char* UI_SW_TB_POSN[3] = {
	"\033[13;1H",
	"\033[14;1H",
	"\033[16;1H"
};
constexpr const int UI_SW_TB_ROW[3] = { 13, 14, 16 };
constexpr const char* UI_SENS_TB_POSN[NUM_SENS_BNK] = {
	"\033[21;6H",
	"\033[22;6H",
	"\033[23;6H",
	"\033[24;6H",
	"\033[25;6H"
};
constexpr const int UI_SENS_TB_ROW_INIT = 21;
constexpr const int UI_SENS_TB_COL_INIT = 6;
constexpr const int UI_SENS_HIST_TOP    = 29;
constexpr const int UI_SENS_HIST_BOT    = 36;
constexpr const char* UI_SENS_HIST_POSN = "\033[36;1H";				// +0
constexpr const char* UI_SENS_HIST_END  = "\033[37;1H";				// +1
constexpr const char* UI_CMD_STAT_POSN  = "\033[42;1H";				// +6
constexpr const char* UI_CMD_PMPT_POSN  = "\033[46;5H";				// +10
constexpr const int UI_DEBUG_TOP        = UI_SENS_HIST_BOT + 17;	// +17
constexpr const int UI_DEBUG_CAP        = 10;

// Special ANSI char constants
constexpr const char* UI_SET_JMP  = "\033[s";
constexpr const char* UI_LNG_JMP  = "\033[u";

constexpr const char* UI_CLR_SCRN = "\033[2J";
constexpr const char* UI_CLR_LINE = "\033[K";
constexpr const char* UI_HIDE_CUR = "\033[?25l";

constexpr const char* UI_SENS_ON  = "⏽";
constexpr const char* UI_SENS_OFF = "⭘";


// ================ //
// === Timer UI === //
// ================ //

// completely asynchronous
task(UITiming,
	int ticks;
	int tenths, seconds, minutes;
	char pad_minutes, pad_seconds;

	const Float T1 = Float(50);
	const Float T2 = Float(90);
	const Float T3 = Float(99);
	Float idletime;
	char idlebuf[Float::STRLEN];

	// helper print methods
	void print_idle();
	void print_time();

	// main periodic logic
	void main();

  public:
	UITiming();
); // UITiming
