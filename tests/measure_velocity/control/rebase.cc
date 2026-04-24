#include "app/include.h"
#include "rebase.h"

// #define REBASE_LOG_ENABLE 1

#ifdef REBASE_LOG_ENABLE
#define LOG(fmt, ...) ui_server().DebugLog(fmt __VA_OPT__(, __VA_ARGS__))
#else
#define LOG(fmt, ...)
#endif


// ============================ //
// ===== Initialize Loops ===== //
// ============================ //

TrackCycle& cycle_clockwise() {
	static int landmarks[] = {
		DIR_AHEAD,		// A3 -> BR14
		DIR_CURVED,		// BR14 -> C11
		DIR_AHEAD, 		// C11 -> BR13
		DIR_STRAIGHT, 	// BR13 -> B5
		DIR_AHEAD, 		// B5 -> D3
		DIR_AHEAD, 		// D3 -> MR10
		DIR_AHEAD,		// MR10 -> E5
		DIR_AHEAD,		// E5 -> D6
		DIR_AHEAD,		// D6 -> MR9
		DIR_AHEAD,		// MR9 -> BR8
		DIR_CURVED,		// BR8 -> E10
		DIR_AHEAD,		// E10 -> E13
		DIR_AHEAD,		// E13 -> BR17
		DIR_STRAIGHT,	// BR17 -> D13
		DIR_AHEAD,		// D13 -> B2
		DIR_AHEAD,		// B2 -> MR16
		DIR_AHEAD,		// MR16 -> C9
		DIR_AHEAD,		// C9 -> MR15
		DIR_AHEAD,		// MR15 -> B15
		DIR_AHEAD,		// B15 -> A3
	};
	static TrackCycle loop(sens_t(BANK_A, 3), 20, landmarks);
	return loop;
}

TrackCycle& cycle_counter_clockwise() {
	static TrackCycle loop(cycle_clockwise().make_reverse());
	return loop;
}

TrackCycle* current_cycle = nullptr;


// ===================== //
// === Routing Setup === //
// ===================== //

void reset_loop_turnouts() {
	// reset track full
	mk_server().ResetTrack();
	// set inner captive loop sides to straight
	mk_server().sw(10, SW_STRAIGHT);
	mk_server().sw(13, SW_STRAIGHT);
	mk_server().sw(16, SW_STRAIGHT);
	mk_server().sw(17, SW_STRAIGHT);
	// second time for assurance
	mk_server().sw(10, SW_STRAIGHT);
	mk_server().sw(13, SW_STRAIGHT);
	mk_server().sw(16, SW_STRAIGHT);
	mk_server().sw(17, SW_STRAIGHT);
}

void detect_cycle_enter() {
	sens_t sensor = {1};
	TrackCycle& cw1 = cycle_clockwise();
	TrackCycle& cw2 = cycle_counter_clockwise();

	// wait for that node to show up
	// NOTE: train in reverse hits the forward sensor i.e. if train travels over A3
	//       in reverse (motion in A3's direction), then sensor A4 is triggered
	for (;;) {
		sensor = mk_server().AwaitSensor();
		if (sensor.state == SENS_OFF) { continue; }
		if (cw1.hasNode(sensor)) { current_cycle = &cw2; break; }
		if (cw2.hasNode(sensor)) { current_cycle = &cw1; break; }
	}

	// find the reverse direction node, reset the cycle
	int id = track_graph().node_id(sensor);
	track_node* rev_start_node = track_graph().node(id)->reverse;
	int rev_id = track_graph().node_id(rev_start_node);
	// current_cycle->traverseTo(rev_id);
}

/**
 * Assumptions:
 *   - train starts at any of the deadends, **facing** the deadend
 */
void rebase_train() {
	static const int INIT_SPEED = 10;

	// reset track state
	LOG("Resetting track for loop re-entry\r\n");
	mk_server().tr(TC1_TRAIN, mrk_step_t::S0);
	Delay(500);
	reset_loop_turnouts();

	// reverse the train back from the deadend
	LOG("Reversing train back into loop\r\n");
	mk_server().rv(TC1_TRAIN);
	mk_server().tr(TC1_TRAIN, static_cast<mrk_step_t>(INIT_SPEED));

	// check if any of the loop sensors were hit
	LOG("Awaiting sensor\r\n");
	detect_cycle_enter();

	// let train recommence, wait 5 seconds to reach constant speed
	LOG("Resuming train speedup\r\n");
	Delay(50);	// extra half second delay to avoid stopping right in front of switch
	mk_server().rv(TC1_TRAIN);
	mk_server().tr(TC1_TRAIN, static_cast<mrk_step_t>(SPEED));
	Delay(200);
	LOG("Train loop ready!\r\n");
}
