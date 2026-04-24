#include <lib452.h>
#include <string.h>
#include "marklinserver.h"
#include "terminal.h"
#include "ui.h"


// =================== //
// === Main Driver === //
// =================== //

static int yielder = 0;
static const char YIELDER_NAME[] = "YIELDER _";

void professional_yielder() {
	int me = yielder++;
	char name[10] = "";

	memcpy(name, YIELDER_NAME, 10);
	name[8] = '0'+me;
	NameTask(name);

	for (;;) { Yield(); }
}

void fault_x() {
	int num = 67;
	const char* str = "yo cama hoew";
	Assert(false, "I got some stuff for you: number == %d, string == %s", num, str);
}

void fault_y() {
	Printf("dereferencing nullptr now...\r\n");
	int* ptr = nullptr;
	int num = *ptr;
	Printf("nullptr == %d\r\n", num);
}

void main() {
	// initialize library services
	name_server();
	clock_server();
	io_server();

	// create a company of yielders :D
	Printf("started up services...\r\n");
	for (int i = 0; i < 10; ++i) {
		Create(6, professional_yielder);
	}
	Printf("spawned professional yielders...\r\n");

	// panic in a bit
	Delay(500);
	fault_x();
	// fault_y();

	// normal reboot procedure
	Printf("\r\n... press any key to reboot\r\n");
	Getc();
	Reboot();
}
