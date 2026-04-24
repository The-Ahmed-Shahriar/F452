#include <lib452.h>
#include "app/include.h"
#include "control/calibrate.h"
#include "control/rebase.h"

#define LOG(fmt, ...) ui_server().DebugLog(fmt __VA_OPT__(, __VA_ARGS__))


// =================== //
// === Main Driver === //
// =================== //

unsigned int parse_input_speed(char* str) {
	unsigned int speed;
	int ret = parse_uint(str, 10, &speed);
	if (ret < 0) { return 0; }
	if (speed < 6) { return 0;}
	if (speed > 14) { return 0; }
	if (speed%2 != 0) { return 0; }
	return speed;
}

#define parse_speed(nullterm) { 		\
	nullterm = '\0';					\
	speed = parse_input_speed(str); 	\
	if (speed == 0) { continue; }		\
	break; 								\
}

mrk_step_t get_input_speed() {
	// measure ui vars
	uint16_t speed;
	char buf[3];
	char* str = buf;

	for (;;) {
		LOG("\r\nEnter speed to test (0-14): ");
		buf[0] = buf[1] = buf[2] = '\0';

		// first char
		str[0] = Getc();
		Putc(str[0]);
		if (!is_numeric(str[0])) { continue; }

		// second char
		str[1] = Getc();
		Putc(str[1]);
		if (is_nl(str[1])) { parse_speed(str[1]); }
		if (!is_numeric(str[1])) { continue; }

		// third char
		str[2] = Getc();
		Putc(str[2]);
		if (!is_nl(str[2])) { continue; }
		parse_speed(str[2]);
	}
	LOG("\r\nRunning Test (%u) ... \n\n\r", speed);
	return static_cast<mrk_step_t>(speed);
}

void main() {
	run_app();

	// initialize topology beforehand, if needed
	cycle_clockwise();
	cycle_counter_clockwise();

	// disclaimer :D	
	LOG("%s%sWarning%s:\r\n", UI_CLR_SCRN, C_YELLOW, C_RESET);
	LOG("After the experiment finishes in %d iterations, the train will horn to notify completion.\r\n", MEASURE_CAP);
	LOG("To disable the horn at that point, please %s%spress any key%s.\r\n", C_ITALIC, C_BOLD, C_RESET);
	LOG("Setup logging if needed, please.\r\n");
	
	// measure loop
	for (;;) {
		rebase_train();
		mrk_step_t step = get_input_speed();
		calibration_loop(speed);
	}
}
