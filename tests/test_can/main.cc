#include <lib452.h>


// =================================== //
// === CAN Notifiers Functionality === //
// =================================== //

// for sending frame
void send_frame(MarklinFrame& frame, const char* name, const char* color) {
	while (!mcp2515_transmit_ready()) { AwaitEvent(event_t::CAN); }
	mcp2515_transmit_frame(frame);
	Printf("%s%s%s done\r\n", color, name, C_RESET);
}

// for checking kernel status, every 1 second
void heartbeat() {
	for (;;) {
		Printf("Heartbeat\r\n");
		Delay(100);
	}
}



// =================================== //
// === CAN Notifiers Functionality === //
// =================================== //

// receive exactly 1 frame, send at most 1 frame (0 or 1 frame transmitted)
MarklinFrame notifier(MarklinFrame& to_send, const char* name, const char* color) {
	bool sent = true;
	while (!mcp2515_receive_ready()) {
		if (!sent && mcp2515_transmit_ready()) {
			mcp2515_transmit_frame(to_send);
			sent = true;
			Printf("cantx: send %s%s%s\r\n", color, name, C_RESET);
		}
		AwaitEvent(event_t::CAN);
	}
	return mcp2515_receive_frame();
}


// =================== //
// === Main Driver === //
// =================== //

void main() {
	// initialize services - let the clock server run solo
	name_server();
	clock_server();
	io_server();


	// === TESTING === //
	MarklinFrame stop = marklin_cmd_sys(mrk_sys_t::STOP);
	MarklinFrame go = marklin_cmd_sys(mrk_sys_t::GO);
	MarklinFrame frame;

	// Create(DEFAULT_PRIO, heartbeat);
	send_frame(stop, "stop", C_RED);
	for (;;) {
		frame = notifier(stop, "stop", C_RED);
		Printf(
			"canrx: cmd = %x | dlc = %d\r\n\t%x %x %x %x | %x %x %x %x\r\n",
			frame.cmd, frame.dlc,
			frame.data[0], frame.data[1], frame.data[2], frame.data[3],
			frame.data[4], frame.data[5], frame.data[6], frame.data[7]
		);
		frame = notifier(go, "go", C_GREEN);
		Printf(
			"canrx: cmd = %x | dlc = %d\r\n\t%x %x %x %x | %x %x %x %x\r\n",
			frame.cmd, frame.dlc,
			frame.data[0], frame.data[1], frame.data[2], frame.data[3],
			frame.data[4], frame.data[5], frame.data[6], frame.data[7]
		);
	}
}
