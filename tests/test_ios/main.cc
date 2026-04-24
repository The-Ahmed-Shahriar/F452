#include <lib452.h>
#include <string.h>


// =================== //
// === Main Driver === //
// =================== //

static const int TASKS = 5;
static const int ITERS = 5;
static int rendezvous = 0;

void client() {
	// use colors to distinguish logs on each input
	char color[10];
	switch (MyTid()%TASKS) {
		case 0: strncpy(color, C_GREEN, 10); break;
		case 1: strncpy(color, C_YELLOW, 10); break;
		case 2: strncpy(color, C_BLUE, 10); break;
		case 3: strncpy(color, C_PURPLE, 10); break;
		case 4: strncpy(color, C_CYAN, 10); break;
		default: strncpy(color, C_BOLD, 10);
	}

	for (int i = 1; i <= ITERS; ++i) {
		char ch = Getc();
		int ticks = Time();
		Printf("[%sClient %d%s] (%u tk) %c\r\n", color, MyTid(), C_RESET, ticks, ch);
	}
	rendezvous += 1;
}

void main() {
	// Initialize services - let the clock server run solo
	name_server();
	clock_server();
	io_server();

	for (int i = 0; i < TASKS; ++i) {
		Create(2, client);
	}
	Printf("Client tasks %sinitialized%s (%d tasks | %d iterations)\r\n\n", C_L_RED, C_RESET, TASKS, ITERS);

	while (rendezvous < TASKS) { Delay(200); }
	Printf("\r\nRendezvous %scompleted%s\r\n\n", C_L_GREEN, C_RESET);
	Delay(200);
	Reboot();
}
