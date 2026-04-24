#pragma once

#include <lib452.h>


// ====================== //
// === Terminal Types === //
// ====================== //

constexpr const int CMD_MAX_ARGS = 3;
constexpr const int CMD_STR_CAP = 8;

struct Command {
	int argc;		// [0..CMD_MAX_ARGS]
	char argv[CMD_MAX_ARGS+1][CMD_STR_CAP+1];
	Command();
};

// Local dispatch return codes
enum class cmd_stat_t {
	EXIT = -1,
	OKAY = 0,
	NONE,
	WARN_ARGC,
	WARN_TYPE,
	WARN_DOMAIN,
	ERR_NO_CMD,
	ERR_FULL,
};

struct cmd_ret_t {
	cmd_stat_t ret;
	const char* msg;
  public:
	cmd_ret_t();
	cmd_ret_t(cmd_stat_t ret, const char* msg);
	void print_stat(Command& cmd);
};


// ===================== //
// === Terminal Task === //
// ===================== //

task(Terminal,
	// data fields
	Command cmd;
	int ret, &argc;
	const char* usage;

	// command parsing logic
	void main();
	void parse_command(const char* str);
	const char* parse_token(const char* str, char* token);

	// dispatch
	cmd_ret_t dispatch();

	// === train commands === //
	cmd_ret_t handle_tr();
	cmd_ret_t handle_dir();
	cmd_ret_t handle_rv();
	cmd_ret_t handle_fn();
	cmd_ret_t handle_lg();

	// === track commands === //
	cmd_ret_t handle_sw();
	cmd_ret_t handle_sys();

  public:
	Terminal();
); // Terminal
