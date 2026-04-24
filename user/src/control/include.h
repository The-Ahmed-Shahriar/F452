#pragma once

#include "core/routing.h"
#include "interface/commands.h"
#include "interface/controlui.h"
#include "trackserver.h"


// =================== //
// === Initializer === //
// =================== //

inline void register_tc_cmds() {
	static bool registered = false;
	if (registered) { return; }
	registered = true;
	
	Terminal::RegisterCmd({"where", 1, MSG_USAGE_WHERE, handle_where});

	Terminal::RegisterCmd({"place", 2, MSG_USAGE_PLACE, handle_place});
	Terminal::RegisterCmd({"stop", 2, MSG_USAGE_STOP, handle_stop});
	Terminal::RegisterCmd({"reset", 0, MSG_USAGE_RESET, handle_reset});

	Terminal::RegisterCmd({"tc2", 2, MSG_USAGE_TC2, handle_tc2});
	Terminal::RegisterCmd({"f452", 0, MSG_USAGE_F452, handle_f452});
}

inline void run_tc() {
	// initialize topology resources
	track_graph();
	cycle_clockwise();
	cycle_counter_clockwise();
	
	// initialize train control orchestrations
	register_tc_cmds();
	track_server();
	Create<UIController>();
}
