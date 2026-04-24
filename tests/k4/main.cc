#include <lib452.h>
#include "marklinserver.h"
#include "terminal.h"
#include "ui.h"


// =================== //
// === Main Driver === //
// =================== //

void main() {
	// initialize library services
	name_server();
	clock_server();
	io_server();
	can_server();

	// initialize user services
	ui_server();
	mk_server();
	Create<Terminal>();
}
