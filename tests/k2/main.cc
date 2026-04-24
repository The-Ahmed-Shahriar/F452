#include "system/devices/uart.h"
#include "rps.h"
#include "services.h"


// =================== //
// === Main Driver === //
// =================== //

// To configure the application, please find the settings at rps.h -> Config
void main() {
	NameServer ns;
	init_name_server(ns);

	create_rps_server();
	for (int i = 0; i < RPS_MAX_PLAYERS; ++i) {
		create_rps_client();
	}
}
