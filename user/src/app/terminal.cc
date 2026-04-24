#include <string.h>
#include "containers/buffer.h"
#include "commands.h"
#include "marklinserver.h"
#include "terminal.h"
#include "uiserver.h"


// ============================== //
// ===== Command Data Types ===== //
// ============================== //

// argc -1 means no string entered
Command::Command() : argc(-1), argv() {
	for (int i = 0; i <= CMD_MAX_ARGS; ++i) {
		argv[i][CMD_STR_CAP] = '\0';
	}
}

CommandReturn::CommandReturn() : ret(cmd_stat_t::OKAY), msg(nullptr) {}
CommandReturn::CommandReturn(cmd_stat_t ret, const char* msg) : ret(ret), msg(msg) {}

void CommandReturn::print_stat(Command& cmd) {
	switch (ret) {
		case cmd_stat_t::QUIT: [[fallthrough]];
		case cmd_stat_t::OKAY:
			ui_server().PrintStatus("success", C_GREEN, cmd);
			break;
		case cmd_stat_t::NONE: break;
		case cmd_stat_t::WARN_ARGC: [[fallthrough]];
		case cmd_stat_t::WARN_TYPE: [[fallthrough]];
		case cmd_stat_t::WARN_DOMAIN:
			ui_server().PrintStatus("usage", C_YELLOW, msg);
			break;
		case cmd_stat_t::ERROR:
			ui_server().PrintStatus("error", C_RED, msg);
			break;
		default: break;
	}
}

CommandRegistration::CommandRegistration() : name(""), argc(-1), usage(MSG_ERR_NO_CMD), handler(handle_q) {}
CommandRegistration::CommandRegistration(const char* name, uint8_t argc, const char* usage, cmd_handler_t handler)
	: name(""), argc(argc), usage(usage), handler(handler) { strncpy(this->name, name, CMD_NAME_LEN); }


// =========================== //
// ===== Dispatcher Task ===== //
// =========================== //

task(Dispatcher,
	// registry information
	static CommandRegistration registry[CMD_MAX_CMDS];
	static int reg_count;

	// dispatch runner
	void main();
  public:
	Dispatcher();
	static void RegisterCmd(CommandRegistration& creg);
); // Dispatcher

// handle static registration process
int Dispatcher::reg_count = 0;
CommandRegistration Dispatcher::registry[CMD_MAX_CMDS];
void Dispatcher::RegisterCmd(CommandRegistration& creg) {
	Assert(reg_count < CMD_MAX_CMDS, "too many commands registered");
	memcpy(&registry[reg_count++], &creg, sizeof(creg));
}


// ========================= //
// ===== Terminal Task ===== //
// ========================= //

Terminal::Terminal() : argc(cmd.argc) { NameTask("Terminal"); }

void Terminal::main() {
	// initialize local variables
	IOBuffer buf;
	char ch, cmd_str[IOCAP+1];
	cmd_str[IOCAP] = '\0';
	int ret;

	for (;;) {
		ch = Getc();
		Assert(ch >= 0, "unrecognized character!");

		// too many characters pressed ?
		if (buf.full()) {
			flush(buf, cmd_str);
			CommandReturn(cmd_stat_t::ERROR, MSG_ERR_FULL).print_stat(cmd);
			Printf("%s%s", UI_CMD_PMPT_POSN, UI_CLR_LINE);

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
			if (cmd.argc >= 0) {
				Dispatcher* dispatcher = Create<Dispatcher,2>();
				Send<Command,int>(dispatcher->Tid(), cmd, ret, message_t::TERMINAL);
			} else { ui_server().PrintStatus(); }

			// reset for next command
			Printf("%s%s", UI_CMD_PMPT_POSN, UI_CLR_LINE);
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

void Terminal::RegisterCmd(CommandRegistration creg) {
	Dispatcher::RegisterCmd(creg);
}


// =========================== //
// ===== Dispatcher Task ===== //
// =========================== //

Dispatcher::Dispatcher() {
	static const int START = 11;
	static int counter = 0;
	char name[17] = "Dispatcher ";

	int num = ++counter;
	int id = START;
	while (num > 0) { name[id++] = '0' + (num % 10); num /= 10; }
	NameTask(name);
}

void Dispatcher::main() {
	// receive command, immediately reply to unblock terminal task
	Command cmd; int stid;
	Receive<Command>(&stid, cmd, message_t::TERMINAL);
	Reply<int>(stid, 0, message_t::TERMINAL);

	// setup for dispatch
	const char* cmd_token = cmd.argv[0];
	CommandReturn cmdret = {cmd_stat_t::ERROR, MSG_ERR_NO_CMD};	// default error msg

	// dispatch command
	for (int i = 0; i < reg_count; ++i) {
		CommandRegistration& creg = registry[i];
		if (strcmp(cmd_token, creg.name) != 0) { continue; }
		if (cmd.argc != creg.argc) {
			cmdret = {cmd_stat_t::WARN_ARGC, creg.usage};
		} else {
			cmdret = creg.handler(creg, cmd);
		}
		break;
	}
	cmdret.print_stat(cmd);
}
