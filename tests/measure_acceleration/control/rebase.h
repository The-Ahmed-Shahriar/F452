#pragma once

#include <lib452.h>
#include <stdint.h>


// =========================== //
// === Set Loop Structures === //
// =========================== //

// predefined track cycles
extern TrackCycle* current_cycle;
TrackCycle& cycle_clockwise();
TrackCycle& cycle_counter_clockwise();

// runner function
void rebase_train();

// cli compatibility
static constexpr const char* CMD_USAGE_REBASE = "rebase";
