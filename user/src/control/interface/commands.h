#pragma once

#include "app/terminal.h"


// ====================== //
// === Error Messages === //
// ====================== //

// Usage messages
static constexpr const char MSG_USAGE_RESET[] = "reset";

static constexpr const char MSG_USAGE_WHERE[] = "where <train number>";
static constexpr const char MSG_USAGE_PLACE[] = "place <train number> <node name>";
static constexpr const char MSG_USAGE_STOP[]  = "stop <train number> <node name>";

static constexpr const char MSG_USAGE_TC2[]   = "tc2 <train number> <node name>";
static constexpr const char MSG_USAGE_F452[]  = "f452";

// Warning/error messages
static constexpr const char MSG_WARN_NODE_NAME[] = "unrecognized destination node name (try uppercase)";


// ========================= //
// === Handler Functions === //
// ========================= //

CommandReturn handle_reset(CommandRegistration& creg, Command& cmd);

CommandReturn handle_where(CommandRegistration& creg, Command& cmd);
CommandReturn handle_place(CommandRegistration& creg, Command& cmd);
CommandReturn handle_stop(CommandRegistration& creg, Command& cmd);

CommandReturn handle_tc2(CommandRegistration& creg, Command& cmd);
CommandReturn handle_f452(CommandRegistration& creg, Command& cmd);
