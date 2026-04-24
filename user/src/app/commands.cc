#include <string.h>
#include "control/include.h"
#include "commands.h"
#include "marklinserver.h"
#include "terminal.h"
#include "uiserver.h"

#define TRAIN_CMD(func, ...) 				\
	if (TRAIN_ID(train) == NUM_TRAINS) { 	\
		mk_server().func(__VA_ARGS__);		\
	} else {								\
		track_server().func(__VA_ARGS__);	\
	}


// =================== //
// === KERNEL CMDS === //
// =================== //

// COMMAND:
// q
CommandReturn handle_q(CommandRegistration&, Command& cmd) {
	CommandReturn cmdret = {cmd_stat_t::QUIT, nullptr};
	mk_server().sys(mrk_sys_t::HALT);
	cmdret.print_stat(cmd);
	Printf("%s%s", UI_START_POSN, UI_CLR_SCRN);
	Reboot();	// point of no return
	Assert(false, "REBOOT DID NOT WORK!");
	return {};
}


// ================== //
// === TRAIN CMDS === //
// ================== //

// COMMAND:
// tr <train number> <train speed>
CommandReturn handle_tr(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;	// parsing return values
	uint32_t train, step;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &step);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }
	if (step > 14) { return {cmd_stat_t::WARN_DOMAIN, creg.usage}; }

	// dipatch command through the appropriate control server
	TRAIN_CMD(tr, train, static_cast<mrk_step_t>(step));
	return {};
}

// COMMAND:
// dir <train number> <direction (0-3)>
CommandReturn handle_dir(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;	// parsing return values
	uint32_t train, dir;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &dir);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }
	if (dir > 3) { return {cmd_stat_t::WARN_DOMAIN, creg.usage}; }

	// execute command
	mk_server().dir(train, static_cast<mrk_dir_t>(dir));
	return {};
}

// COMMAND:
// rv <train number>
CommandReturn handle_rv(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;	// parsing return values
	uint32_t train;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// execute command
	ui_server().PrintStatus("dispatching", C_ITALIC, cmd);
	TRAIN_CMD(rv, train);
	return {};
}

// COMMAND:
// fn <train number> <function (0-15)> <state (0-1)>
CommandReturn handle_fn(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;	// parsing return values
	uint32_t train, function, state;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &function);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }
	if (function > 15) { return {cmd_stat_t::WARN_DOMAIN, creg.usage}; }

	// parse third arg
	ret = parse_uint(cmd.argv[3], 10, &state);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }
	if (state > 1) { return {cmd_stat_t::WARN_DOMAIN, creg.usage}; }

	// execute command
	mk_server().fn(train, static_cast<uint8_t>(function), static_cast<mrk_val_t>(state));
	return {};
}

// COMMAND:
// lg <train number> <state (0-1)>
CommandReturn handle_lg(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;	// parsing return values
	uint32_t train, state;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &state);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }
	if (state > 1) { return {cmd_stat_t::WARN_DOMAIN, creg.usage}; }

	// execute command
	mk_server().fn(train, 0, static_cast<mrk_val_t>(state));
	return {};
}


// ================== //
// === TRACK CMDS === //
// ================== //

// COMMAND:
// sw <switch number> <switch direction>
CommandReturn handle_sw(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;	// parsing return values
	uint32_t turnout; sw_posn_t posn;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &turnout);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	const char* token = cmd.argv[2];
	if      (strcmp(token, "c") == 0 || strcmp(token, "C") == 0) { posn = SW_CURVED; }
	else if (strcmp(token, "s") == 0 || strcmp(token, "S") == 0) { posn = SW_STRAIGHT; }
	else { return {cmd_stat_t::WARN_DOMAIN, creg.usage}; }

	// execute command
	// mk_server().sw(turnout, posn);
	track_server().sw(turnout, posn);
	return {};
}

// COMMAND:
// sys <scmd>
CommandReturn handle_sys(CommandRegistration& creg, Command& cmd) {
	// set required variables
	mrk_sys_t scmd;

	// parse first arg
	const char* token = cmd.argv[1];
	if      (strcmp(token, "stop") == 0)  { scmd = mrk_sys_t::STOP; }
	else if (strcmp(token, "go") == 0)    { scmd = mrk_sys_t::GO; }
	else if (strcmp(token, "halt") == 0)  { scmd = mrk_sys_t::HALT; }
	else if (strcmp(token, "em") == 0)    { scmd = mrk_sys_t::EMERGENCY; }
	else if (strcmp(token, "cycle") == 0) { scmd = mrk_sys_t::CYCLE; }
	else { return {cmd_stat_t::WARN_DOMAIN, creg.usage}; }

	// execute command
	mk_server().sys(scmd);
	if (scmd == mrk_sys_t::HALT) { mk_server().HaltTrains(); }
	return {};
}
