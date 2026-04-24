#pragma once

#include "terminal.h"


// ====================== //
// === Error Messages === //
// ====================== //

// Usage messages
static constexpr const char MSG_USAGE_Q[]    = "q";

static constexpr const char MSG_USAGE_TR[]   = "tr <train number> <train speed (0-14)>";
static constexpr const char MSG_USAGE_DIR[]  = "dir <train number> <direction (0-3)>";
static constexpr const char MSG_USAGE_RV[]   = "rv <train number>";
static constexpr const char MSG_USAGE_FN[]   = "fn <train number> <function number (0-15)> <state (0-1)>";
static constexpr const char MSG_USAGE_LG[]   = "lg <train number> <state (0-1)>";

static constexpr const char MSG_USAGE_SW[]   = "sw <switch number> <switch position (s|c)>";
static constexpr const char MSG_USAGE_SYS[]  = "sys <scmd (stop|go|halt|em|cycle)>";

// error messages
static constexpr const char MSG_ERR_NO_CMD[] = "unrecognized command";
static constexpr const char MSG_ERR_FULL[]   = "too many chars, buffer full!";


// ========================= //
// === Handler Functions === //
// ========================= //

CommandReturn handle_q(CommandRegistration& creg, Command& cmd);

CommandReturn handle_tr(CommandRegistration& creg, Command& cmd);
CommandReturn handle_dir(CommandRegistration& creg, Command& cmd);
CommandReturn handle_rv(CommandRegistration& creg, Command& cmd);
CommandReturn handle_fn(CommandRegistration& creg, Command& cmd);
CommandReturn handle_lg(CommandRegistration& creg, Command& cmd);

CommandReturn handle_sw(CommandRegistration& creg, Command& cmd);
CommandReturn handle_sys(CommandRegistration& creg, Command& cmd);
