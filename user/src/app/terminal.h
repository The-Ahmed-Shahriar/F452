#pragma once

#include <lib452.h>


// ====================== //
// === Command Typing === //
// ====================== //

static constexpr const int CMD_MAX_ARGS = 3;
static constexpr const int CMD_STR_CAP = 8;
static constexpr const int CMD_MAX_CMDS = 32;
static constexpr const int CMD_NAME_LEN = 10;

// Issue a command
struct Command {
	int argc;		// [0..CMD_MAX_ARGS]
	char argv[CMD_MAX_ARGS+1][CMD_STR_CAP+1];
	Command();
};

// Command return status codes
enum class cmd_stat_t {
	QUIT = -1,
	OKAY = 0,
	NONE,
	WARN_ARGC,
	WARN_TYPE,
	WARN_DOMAIN,
	ERROR,
};

// Command return value (status + message)
struct CommandReturn {
	cmd_stat_t ret;
	const char* msg;
  public:
	CommandReturn();
	CommandReturn(cmd_stat_t ret, const char* msg);
	void print_stat(Command& cmd);
};

// Command handler function type
struct CommandRegistration;
using cmd_handler_t = CommandReturn (*)(CommandRegistration&, Command&);

// Command registry specification
struct CommandRegistration {
	char name[CMD_NAME_LEN+1];
	uint8_t argc;
	const char* usage;
	cmd_handler_t handler;
  public:
	CommandRegistration();
	CommandRegistration(const char* name, uint8_t argc, const char* usage, cmd_handler_t handler);
};


// ===================== //
// === Terminal Task === //
// ===================== //

task(Terminal,
	// data fields
	Command cmd;
	int &argc;

	// command parsing logic
	void main();
	void parse_command(const char* str);
	const char* parse_token(const char* str, char* token);

  public:
	Terminal();

	// Dynamic command registery info
	static void RegisterCmd(CommandRegistration creg);
); // Terminal
