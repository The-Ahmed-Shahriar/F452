#include "services.h"
#include "syscalls.h"

// =================== //
// === Main Driver === //
// =================== //

// To configure the application, please find the settings at rps.h -> Config
void main() {
	// Initialize services - let the clock server run solo
	name_server();
	clock_server();
	
	// Reboot on enter
	uart_printf(SOUT, "\r\n%sPress enter to reboot...%s\r\n", C_ITALIC, C_RESET);
	while (!is_nl(uart_getc(SOUT))) { Yield(); }
	Reboot();
}
