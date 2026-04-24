#include "control/trackserver.h"
#include "controlui.h"


void UIController::main() {
	for (;;) {
		print_kinematics();
		print_trajectories();
		Delay(REFRESH);
	}
}

void UIController::print_kinematics() {
	const int ROW0 = TRACK_UI_LOC_ROW;
	const int ROW1 = TRACK_UI_LOC_ROW+1;
	const int ROW2 = TRACK_UI_LOC_ROW+2;

	int col;
	const char* node_name;
	const char* color;
	char buf[Float::STRLEN];
	location_t location;

	for (int i = 0; i < NUM_TRAINS; ++i) {
		location = track_server().where(TRAINS[i]);
		col = TRACK_UI_LOC_COL+9*i;

		// clear
		PosnPrintf(ROW0, col, "         ");
		PosnPrintf(ROW1, col, "         ");
		PosnPrintf(ROW2, col, "         ");

		// nullptr handling
		if (location.node == nullptr) { location.offset = 0; node_name = "__"; }
		else { node_name = track_graph().node_name(location.node); }

		// color
		if (location.node == nullptr) { color = C_RED; }
		else if (location.node->type == NODE_EXIT) { color = C_RED; }
		else if (location.node->type == NODE_BRANCH) { color = C_YELLOW; }
		else if (location.node->type == NODE_MERGE) { color = C_L_BLUE; }
		else { color = C_WHITE; }

		// write
		PosnPrintf(ROW0, col, "%s%s%s", color, node_name, C_RESET);
		PosnPrintf(ROW1, col, "%d", location.offset);
		PosnPrintf(ROW2, col, "%s", track_server().get_velocity(TRAINS[i]).toStr(buf));
	}
}

void UIController::print_trajectories() {
	int row = TRACK_UI_TRAJ_ROW;
	int col, N;

	for (int i = 0; i < NUM_TRAINS-1; ++i, ++row) {
		col = TRACK_UI_TRAJ_COL;
		PosnPrintf(row, col, "%s", UI_CLR_LINE);

		TrackPath trajectory = track_server().get_trajectory(TRAINS[i]);
		N = trajectory.size();
		if (N == 0) { continue; }

		// print trajectory
		for (int i = 0; i < N; ++i, col += 6)
			{ PosnPrintf(row, col, "%s", trajectory[i]->src->name); }
		PosnPrintf(row, col, "%s", trajectory.end()->name);
	}
}

UIController::UIController() {
	NameTask("UI: Controller");
	PosnPrintf(TRACK_UI_START, 1, "══════════════════════════════════════════════════════════════════════");
	PosnPrintf(TRACK_UI_LOC_ROW-2, 1, "train  |");
	for (int i = 0; i < NUM_TRAINS; ++i) {
		PosnPrintf(TRACK_UI_LOC_ROW-2, TRACK_UI_LOC_COL+9*i, "%d", TRAINS[i]);
	}
	PosnPrintf(TRACK_UI_LOC_ROW-1, 1, "───────┼─");
	for (int i = 0; i < NUM_TRAINS; ++i) {
		PosnPrintf(TRACK_UI_LOC_ROW-1, TRACK_UI_LOC_COL+9*i, "─────────");
	}
	PosnPrintf(TRACK_UI_LOC_ROW+0, 1, "node   |");
	PosnPrintf(TRACK_UI_LOC_ROW+1, 1, "offset |");
	PosnPrintf(TRACK_UI_LOC_ROW+2, 1, "vel.   |");
	PosnPrintf(TRACK_UI_LOC_ROW+4, 1, "══════════════════════════════════════════════════════════════════════");
	PosnPrintf(TRACK_UI_TRAJ_ROW-2, 1, "train  | trajectories");
	PosnPrintf(TRACK_UI_TRAJ_ROW-1, 1, "───────┼─────────────────────────────────────────────────────────");
	for (int i = 0; i < NUM_TRAINS-1; ++i) {
		PosnPrintf(TRACK_UI_TRAJ_ROW+i, 1, "  %d   | ", TRAINS[i]);
	}
	// PosnPrintf(TRACK_UI_TRAJ_ROW+NUM_TRAINS+2, 1, "══════════════════════════════════════════════════════════════════════");
}
