#include "app/include.h"
#include "routing.h"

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


// ============================= //
// ===== Routing: Rebasing ===== //
// ============================= //

void reset_turnouts_rebase(int last_node_id) {
	// route direction to ANY *counter* clockwise loop sensor (A4)
	static TrackPath path;
	sens_t TARGET = sens_t(BANK_A, 4);
	track_node* TARGET_NODE = track_graph().node(TARGET);
	
	mk_server().ResetTrack();
	djikstras(path, track_graph().node(last_node_id), TARGET_NODE);
	PathBuffer& buf = path.rawbuffer();

	PosnPrintf(74, 1, "size == %d", path.size());
	for (int i = 0; i < path.size(); ++i) {
		PosnPrintf(75 + i, 1, "Next edge = %s", buf[i]->src->name, buf[i]->dest->name);
		switch_edge(buf[i]);
	}
}

void detect_loop_enter() {
	sens_t sensor = {1};
	TrackCycle& rev_cycle = cycle_counter_clockwise();

	// wait for ANY node in the counter clockwise cycle to trigger
	for (;;) {
		sensor = mk_server().AwaitSensor();
		if (sensor.state == SENS_OFF) { continue; }
		if (rev_cycle.hasNode(sensor)) { break; }
	}
}

void reset_turnouts_loop() {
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


// ========================= //
// ===== Routing: Core ===== //
// ========================= //

#define add_edge()						\
if (curr->type != NODE_EXIT) {			\
	if (curr->type == NODE_BRANCH) {	\
		edge = &curr->edge[DIR_CURVED];	\
		frontier.push({path,edge});		\
	}									\
	edge = &curr->edge[DIR_AHEAD];		\
	frontier.push({path,edge});			\
}

// normal djikstra's algorithm (lcfs)
void djikstras(TrackPath& path, track_node* src, track_node* dst) {
	static const int CAP = 256;
	MinHeap<TrackPath,CAP> frontier;
	track_edge* edge;
	track_node* curr;
	
	// insert initial edge(s) in initial frontier/graph cut
	path.reset();
	curr = src;
	add_edge();
	
	// traverse and expand frontier by shortest distance edges
	while (!frontier.empty() && !frontier.full()) {
		// extract next node with shortest distance to visited frontier
		path = frontier.pop();
		curr = path.end();
		if (curr == dst) { return; }
		
		// add incident edges to the frontier for further search
		add_edge();
	}
	path = TrackPath();
}
void djikstras(TrackPath& path, sens_t& src, sens_t& dst) {
	djikstras(path, track_graph().node(src), track_graph().node(dst));
}
void djikstras(TrackPath& path, int src_id, int dst_id) {
	djikstras(path, track_graph().node(src_id), track_graph().node(dst_id));
}

void switch_edge(track_edge* edge) {
	uint16_t turnout;
	track_node* src = edge->src;
	track_node* dst = edge->dest;
	if (!src || !dst) { return; }

	// case: source node is a branching turnout
	if (src->type == NODE_BRANCH) {
		turnout = src->num;
		if (dst == src->edge[DIR_STRAIGHT].dest) {
			mk_server().sw(turnout, SW_STRAIGHT);
		} else if (dst == src->edge[DIR_CURVED].dest) {
			mk_server().sw(turnout, SW_CURVED);
		}
	}

	// case: destination node is a merging turnout
	if (dst->type == NODE_MERGE) {
		turnout = dst->num;
		if (src == dst->reverse->edge[DIR_STRAIGHT].dest->reverse) {
			mk_server().sw(turnout, SW_STRAIGHT);
			mk_server().sw(turnout, SW_STRAIGHT);
			mk_server().sw(turnout, SW_STRAIGHT);
		} else if (src == dst->reverse->edge[DIR_CURVED].dest->reverse) {
			mk_server().sw(turnout, SW_CURVED);
			mk_server().sw(turnout, SW_CURVED);
			mk_server().sw(turnout, SW_CURVED);
		}
	}
}

void switch_path(TrackPath& path) {
	PathBuffer& buf = path.rawbuffer();
	for (int i = 0; i < path.size(); ++i) { switch_edge(buf[i]); }
}
