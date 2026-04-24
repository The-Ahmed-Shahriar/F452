#pragma once

#include "commands.h"
#include "marklinserver.h"
#include "terminal.h"
#include "uiserver.h"


// =================== //
// === Initializer === //
// =================== //

inline void __halt_track() {
	mk_server().sys(mrk_sys_t::STOP);
}

inline void register_base_panic() {
	static bool registered = false;
	if (registered) { return; }
	registered = true;
	
	PanicTodo::Register(__halt_track);
}

inline void register_base_cmds() {
	static bool registered = false;
	if (registered) { return; }
	registered = true;

	Terminal::RegisterCmd({"q", 0, MSG_USAGE_Q, handle_q});
	Terminal::RegisterCmd({"Q", 0, MSG_USAGE_Q, handle_q});

	Terminal::RegisterCmd({"tr", 2, MSG_USAGE_TR, handle_tr});
	Terminal::RegisterCmd({"dir", 2, MSG_USAGE_DIR, handle_dir});
	Terminal::RegisterCmd({"rv", 1, MSG_USAGE_RV, handle_rv});
	Terminal::RegisterCmd({"fn", 3, MSG_USAGE_FN, handle_fn});
	Terminal::RegisterCmd({"lg", 2, MSG_USAGE_LG, handle_lg});

	Terminal::RegisterCmd({"sw", 2, MSG_USAGE_SW, handle_sw});
	Terminal::RegisterCmd({"sys", 1, MSG_USAGE_SYS, handle_sys});
}

inline void run_app() {
	// initialize user library services
	name_server();
	clock_server();
	io_server();
	can_server();

	// initialize user application services
	ui_server();
	mk_server();
	register_base_panic();
	register_base_cmds();
	Create<Terminal>();
}
