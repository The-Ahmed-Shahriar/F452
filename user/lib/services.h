#pragma once

#include "services/canserver.h"
#include "services/clockserver.h"
#include "services/ioserver.h"
#include "services/nameserver.h"


// ==================== //
// === Server Names === //
// ==================== //

constexpr const char CLOCK_SERVER_NAME[] = "clock server";
constexpr const char IO_SERVER_NAME[] = "io server";
constexpr const char CAN_SERVER_NAME[] = "can server";


// ======================== //
// === Server instances === //
// ======================== //

NameServer& name_server();
ClockServer& clock_server();
IOServer& io_server();
CANServer& can_server();
