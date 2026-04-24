#include <lib452.h>
#include "terminal.h"
#include "ui.h"


// ==================== //
// === CAN Listener === //
// ==================== //

void Listener() {
	MarklinFrame frame;
	for (;;) {
		frame = can_server().ReceiveFrame();
		Printf(
			"[%scanrx%s]: cmd = %x | dlc = %d\r\n",
			C_CYAN, C_RESET, frame.cmd, frame.dlc
		);
	}
}

#define _mk_send(frame) can_server().TransmitFrame(frame)

void Init() {
	// start by halting the system (all train speed set to zero)
	// _mk_send(marklin_cmd_sys(mrk_sys_t::STOP));
	// Printf("[%scantx%s]: sys stop\r\n", C_YELLOW, C_RESET);
	// _mk_send(marklin_cmd_sys(mrk_sys_t::GO));
	// Printf("[%scantx%s]: sys go\r\n", C_YELLOW, C_RESET);

	// captive loop (set all switches to curved)
	for (uint32_t turnout = 1; turnout <= NUM_SWITCHES_S; ++turnout) {
		_mk_send(marklin_cmd_sw(turnout, SW_CURVED));
		Printf("[%scantx%s]: sw %u c\r\n", C_YELLOW, C_RESET, turnout);
	}
	_mk_send(marklin_cmd_sw(SW_0_0, SW_CURVED));
	Printf("[%scantx%s]: sw %u c\r\n", C_YELLOW, C_RESET, SW_0_0);
	_mk_send(marklin_cmd_sw(SW_1_0, SW_CURVED));
	Printf("[%scantx%s]: sw %u c\r\n", C_YELLOW, C_RESET, SW_1_0);
	
	// Reset all trains to zero speed, forward heading, and lights on
	for (int idx = 0; idx < NUM_TRAINS; ++idx) {
		uint32_t train = TRAINS[idx];
		_mk_send(marklin_cmd_tr(train, 0));					// halt train motion
		Printf("[%scantx%s]: tr %u 0\r\n", C_YELLOW, C_RESET, train);
		_mk_send(marklin_cmd_dir(train, mrk_dir_t::FRWD));	// face train heading forwards
		Printf("[%scantx%s]: dir %u 1\r\n", C_YELLOW, C_RESET, train);
		_mk_send(marklin_cmd_fn(train, 0, mrk_val_t::ON));	// turn lights on
		Printf("[%scantx%s]: lg %u 1\r\n", C_YELLOW, C_RESET, train);
	}

	// Conclude by turning the system back on
	_mk_send(marklin_cmd_sys(mrk_sys_t::CYCLE));
	Printf("[%scantx%s]: sys cycle\r\n", C_YELLOW, C_RESET);
	_mk_send(marklin_cmd_sys(mrk_sys_t::GO));
	Printf("[%scantx%s]: sys go\r\n", C_YELLOW, C_RESET);

	Printf("PI> ");
}


// =================== //
// === Main Driver === //
// =================== //

void main() {
	// initialize library services
	name_server();
	clock_server();
	io_server();
	can_server();

	// === TESTING === //
	Printf("\033[3;1H");
	Create(DEFAULT_PRIO, Listener);
	Create(DEFAULT_PRIO, Init);
	Create<UIClock,UI_PRIO>();
	Create<Terminal>();
}
