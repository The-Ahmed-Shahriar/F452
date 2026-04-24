#include <string.h>
#include "containers/buffer.h"
// #include "marklinserver.h"
#include "terminal.h"


// ====================== //
// === Error Messages === //
// ====================== //

// Usage messages
static const char MSG_USAGE_TR[]   = "tr <train number> <train speed (0-14)>";
static const char MSG_USAGE_DIR[]  = "dir <train number> <direction (0-3)>";
static const char MSG_USAGE_RV[]   = "rv <train number>";
static const char MSG_USAGE_FN[]   = "fn <train number> <function number (0-15)> <state (0-1)>";
static const char MSG_USAGE_LG[]   = "lg <train number> <state (0-1)>";
static const char MSG_USAGE_SW[]   = "sw <switch number> <switch position (s|c)>";
static const char MSG_USAGE_SYS[]  = "sys <scmd (stop|go|halt|em|cycle)>";
static const char MSG_USAGE_Q[]    = "q";

// error messages
static const char MSG_ERR_NO_CMD[] = "unrecognized command";
static const char MSG_ERR_FULL[]   = "too many chars, buffer full!";


// ========================== //
// === Command Data Types === //
// ========================== //

// argc -1 means no string entered
Command::Command() : argc(-1), argv() {
	for (int i = 0; i < (int)IOCAP; ++i) {
		argv[i][CMD_STR_CAP] = '\0';
	}
}

cmd_ret_t::cmd_ret_t() : ret(cmd_stat_t::OKAY), msg(nullptr) {}
cmd_ret_t::cmd_ret_t(cmd_stat_t ret, const char* msg) : ret(ret), msg(msg) {}

void cmd_ret_t::print_stat(Command& cmd) {
	switch (ret) {
		case cmd_stat_t::EXIT: return;
		case cmd_stat_t::OKAY:
			Printf("\r\n\t%ssuccess%s:", C_GREEN, C_RESET);
			for (int i = 0; i <= cmd.argc; ++i) {
				Printf(" %s", cmd.argv[i]);
			}
			break;
		case cmd_stat_t::NONE: return;
		case cmd_stat_t::WARN_ARGC:
		case cmd_stat_t::WARN_TYPE:
		case cmd_stat_t::WARN_DOMAIN:
			Printf("\r\n\t%susage%s: %s", C_YELLOW, C_RESET, msg);
			break;
		case cmd_stat_t::ERR_NO_CMD:
		case cmd_stat_t::ERR_FULL:
			Printf("\r\n\t%serror%s: %s", C_RED, C_RESET, msg);
			break;
		default: return;
	}
}


// ================================= //
// ===== Terminal Task Parsing ===== //
// ================================= //

void Terminal::main() {
	// initialize local variables
	IOBuffer buf;
	char ch, cmd_str[IOCAP+1];
	cmd_str[IOCAP] = '\0';

	for (;;) {
		ch = Getc();
		Assert(ch >= 0, "unrecognized character!");

		// too many characters pressed ?
		if (buf.full()) {
			flush(buf, cmd_str);
			cmd_ret_t(cmd_stat_t::ERR_FULL, MSG_ERR_FULL).print_stat(cmd);
			Printf("\r\nPI> ");

		// backspace pressed ?
		} else if (ch == '\b') {
			if (buf.empty()) { continue; }
			buf.pop_front();
			Puts("\b\033[K");

		// any character but enter pressed ?
		} else if (!is_nl(ch)) {
			buf.push_front(ch);
			Putc(ch);
			
		// enter key pressed ?
		} else {
			// process buffer into a command
			flush(buf, cmd_str);
			parse_command(cmd_str);

			// dispatch the command
			cmd_ret_t cmd_ret = dispatch();
			cmd_ret.print_stat(cmd);

			// reset for next command
			Printf("\r\nPI> ");
		}
	}
}

void Terminal::parse_command(const char* str) {
	// parse token-by-token
	for (argc = 0; argc < CMD_MAX_ARGS+1; ++argc) {
		if (*str == '\0') { break; }
		str = parse_token(str, cmd.argv[argc]);
		if (cmd.argv[argc][0] == '\0') { break; }
	}
	// nullify unused args
	for (int i = argc; i < CMD_MAX_ARGS+1; ++i) {
		cmd.argv[i][0] = '\0';
	}
	argc -= 1;
}

const char* Terminal::parse_token(const char* str, char* token) {
	// scan through any leading whitespace chars
	while (is_space(*str)) { str += 1; }

	// fill token up to limit for alpha numeric characters
	for (int i = 0; i < CMD_STR_CAP; ++i, ++str) {
		if (is_ws(*str) || *str == '\0') { break; }
		if (!is_alpha_num(*str)) { i -= 1; continue; }		// ignore other chars
		*(token++) = *str;
	}

	// terminate token (guarenteed one extra space)
	*token = '\0';
	return str;
}

Terminal::Terminal() : argc(cmd.argc), usage(nullptr) {}


// =============================== //
// ===== Terminal Dispatcher ===== //
// =============================== //

cmd_ret_t Terminal::dispatch() {
	if (argc < 0) { return {cmd_stat_t::NONE, nullptr}; }
	const char* cmd_token = cmd.argv[0];

	// === TRAIN CMDS === //
	if (strcmp(cmd_token, "tr") == 0) {
		return handle_tr();
	} else if (strcmp(cmd_token, "dir") == 0) {
		return handle_rv();
	} else if (strcmp(cmd_token, "rv") == 0) {
		return handle_rv();
	} else if (strcmp(cmd_token, "fn") == 0) {
		return handle_fn();
	} else if (strcmp(cmd_token, "lg") == 0) {
		return handle_lg();

	// === TRACK CMDS === //
	} else if (strcmp(cmd_token, "sw") == 0) {
		return handle_sw();
	} else if (strcmp(cmd_token, "sys") == 0) {
		return handle_sys();

	// === MISC CMDS === //
	// exit command TODO:
	// } else if (strcmp(cmd_token, "q") == 0 || strcmp(cmd_token, "Q") == 0) {
	// 	_reboot();	// point of no return
	// 	Assert(false, "REBOOT DID NOT WORK!");
	// 	return {cmd_stat_t::CMD_EXIT, nullptr};
	
	// default to error state
	} else {
		return {cmd_stat_t::ERR_NO_CMD, MSG_ERR_NO_CMD};
	}
}


// ================== //
// === TRAIN CMDS === //
// ================== //

// COMMAND:
// tr <train number> <train speed>
cmd_ret_t Terminal::handle_tr() { 
	// set command's usage message
	usage = MSG_USAGE_TR;

	// check arg count
	if (argc < 2) { return {cmd_stat_t::WARN_ARGC, usage}; }
	uint32_t train, speed;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &speed);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }
	if (speed > 14) { return {cmd_stat_t::WARN_DOMAIN, usage}; }

	// execute command
	// mk_server().tr(train, static_cast<uint16_t>(speed));
	can_server().TransmitFrame(marklin_cmd_tr(train, static_cast<uint16_t>(speed)));
	return {};
}

// COMMAND:
// dir <train number> <direction (0-3)>
cmd_ret_t Terminal::handle_dir() {
	// set command's usage message
	usage = MSG_USAGE_DIR;

	// check arg count
	if (argc < 2) { return {cmd_stat_t::WARN_ARGC, usage}; }
	uint32_t train, dir;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &dir);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }
	if (dir > 3) { return {cmd_stat_t::WARN_DOMAIN, usage}; }

	// execute command
	// mk_server().dir(train, static_cast<mrk_dir_t>(dir));
	can_server().TransmitFrame(marklin_cmd_dir(train, static_cast<mrk_dir_t>(dir)));
	return {};
}

// COMMAND:
// rv <train number>
cmd_ret_t Terminal::handle_rv() {
	// set command's usage message
	usage = MSG_USAGE_RV;

	// check arg count
	if (argc < 1) { return {cmd_stat_t::WARN_ARGC, usage}; }
	uint32_t train;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }

	// execute command
	// mk_server().rv(train);
	can_server().TransmitFrame(marklin_cmd_tr(train, 0));
	Delay(400);
	can_server().TransmitFrame(marklin_cmd_dir(train, mrk_dir_t::FLIP));
	can_server().TransmitFrame(marklin_cmd_tr(train, 5));
	return {};
}

// COMMAND:
// fn <train number> <function (0-15)> <state (0-1)>
cmd_ret_t Terminal::handle_fn() {
	// set command's usage message
	usage = MSG_USAGE_FN;

	// check arg count
	if (argc < 3) { return {cmd_stat_t::WARN_ARGC, usage}; }
	uint32_t train, function, state;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &function);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }
	if (function > 15) { return {cmd_stat_t::WARN_DOMAIN, usage}; }

	// parse third arg
	ret = parse_uint(cmd.argv[3], 10, &state);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }
	if (state > 1) { return {cmd_stat_t::WARN_DOMAIN, usage}; }

	// execute command
	// mk_server().fn(train, static_cast<uint8_t>(function), static_cast<mrk_val_t>(state));
	can_server().TransmitFrame(marklin_cmd_fn(train, function, static_cast<mrk_val_t>(state)));
	return {};
}

// COMMAND:
// lg <train number> <state (0-1)>
cmd_ret_t Terminal::handle_lg() {
	// set command's usage message
	usage = MSG_USAGE_LG;

	// check arg count
	if (argc < 2) { return {cmd_stat_t::WARN_ARGC, usage}; }
	uint32_t train, state;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }

	// parse second arg
	ret = parse_uint(cmd.argv[2], 10, &state);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }
	if (state > 1) { return {cmd_stat_t::WARN_DOMAIN, usage}; }

	// execute command
	// mk_server().fn(train, 0, static_cast<mrk_val_t>(state));
	can_server().TransmitFrame(marklin_cmd_fn(train, 0, static_cast<mrk_val_t>(state)));
	return {};
}


// ================== //
// === TRACK CMDS === //
// ================== //

// COMMAND:
// sw <switch number> <switch direction>
cmd_ret_t Terminal::handle_sw() {
	// set command's usage message
	usage = MSG_USAGE_SW;

	// check arg count
	if (argc < 2) { return {cmd_stat_t::WARN_ARGC, usage}; }
	uint32_t turnout; sw_posn_t posn;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &turnout);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, usage}; }

	// parse second arg
	const char* token = cmd.argv[2];
	if      (strcmp(token, "c") == 0 || strcmp(token, "C") == 0) { posn = SW_CURVED; }
	else if (strcmp(token, "s") == 0 || strcmp(token, "S") == 0) { posn = SW_STRAIGHT; }
	else { return {cmd_stat_t::WARN_DOMAIN, usage}; }

	// execute command
	// mk_server().sw(turnout, posn);
	can_server().TransmitFrame(marklin_cmd_sw(turnout, posn));
	return {};
}

// COMMAND:
// sys <scmd>
cmd_ret_t Terminal::handle_sys() {
	// set command's usage message
	usage = MSG_USAGE_SYS;

	// check arg count
	if (argc < 1) { return {cmd_stat_t::WARN_ARGC, usage}; }
	mrk_sys_t scmd;

	// parse first arg
	const char* token = cmd.argv[1];
	if      (strcmp(token, "stop") == 0)  { scmd = mrk_sys_t::STOP; }
	else if (strcmp(token, "go") == 0)    { scmd = mrk_sys_t::GO; }
	else if (strcmp(token, "halt") == 0)  { scmd = mrk_sys_t::HALT; }
	else if (strcmp(token, "em") == 0)    { scmd = mrk_sys_t::EMERGENCY; }
	else if (strcmp(token, "cycle") == 0) { scmd = mrk_sys_t::CYCLE; }
	else { return {cmd_stat_t::WARN_DOMAIN, usage}; }

	// execute command
	// mk_server().sys(scmd);
	can_server().TransmitFrame(marklin_cmd_sys(scmd));
	return {};
}
