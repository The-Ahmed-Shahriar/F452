#pragma once

#include <lib452.h>
#include "app/uiserver.h"


// ===================== //
// === UI ANSI Chars === //
// ===================== //

constexpr const int TRACK_UI_START    = UI_DEBUG_TOP + UI_DEBUG_CAP + 2;
constexpr const int TRACK_UI_LOC_ROW  = TRACK_UI_START + 4;
constexpr const int TRACK_UI_LOC_COL  = 10;
constexpr const int TRACK_UI_TRAJ_ROW = TRACK_UI_LOC_ROW + 8;
constexpr const int TRACK_UI_TRAJ_COL = 10;


// ========================= //
// === Train Control UI  === //
// ========================= //

task(UIController,
	static const int REFRESH = 20;	// ticks
	static const int DASH_MM = 50;	// 50mm per dash
	void main();
	void print_kinematics();
	void print_trajectories();
  public:
	UIController();
);
