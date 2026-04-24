#pragma once

#include <lib452.h>
#include <stdint.h>
#include "app/commands.h"


// =========================== //
// === Set Loop Structures === //
// =========================== //

// predefined track cycles
TrackCycle& cycle_clockwise();
TrackCycle& cycle_counter_clockwise();

// // cli compatibility
// static constexpr const char* CMD_USAGE_REBASE = "rebase";
// CommandReturn handle_rebase(CommandRegistration&, Command& cmd);

// core routing procedures
void reset_turnouts_rebase(int last_node_id);
void detect_loop_enter();
void reset_turnouts_loop();

// routing algorithm
void djikstras(TrackPath& path, track_node* src, track_node* dst);
void djikstras(TrackPath& path, sens_t& src, sens_t& dst);
void djikstras(TrackPath& path, int src_id, int dst_id);

// enact turnout changes onto track, physically
void switch_edge(track_edge* edge);
void switch_path(TrackPath& path);
