#include "control/trackserver.h"
#include "reservations.h"
#include "routing.h"


// =============================== //
// ===== Vertex-Node Mapping ===== //
// =============================== //

track_node* vertex_to_node(Vertex vertex) {
	static track_node* nodes[NUM_VERTICES] = {
		track_graph().node("EN1"),
		track_graph().node("EN2"),
		track_graph().node("EN3"),
		track_graph().node("EN4"),
		track_graph().node("EN5"),
		(TRACK == TRACK_D) ? nullptr : track_graph().node("EN6"),
		track_graph().node("EN7"),
		(TRACK == TRACK_D) ? nullptr : track_graph().node("EN8"),
		track_graph().node("EN9"),
		track_graph().node("EN10"),

		track_graph().node("MR156"),	// special: middle
		
		track_graph().node("BR1"),
		track_graph().node("BR2"),
		track_graph().node("BR3"),
		track_graph().node("BR4"),
		track_graph().node("BR5"),
		track_graph().node("BR6"),
		track_graph().node("BR7"),
		track_graph().node("BR8"),
		track_graph().node("BR9"),
		track_graph().node("BR10"),
		track_graph().node("BR11"),
		track_graph().node("BR12"),
		track_graph().node("BR13"),
		track_graph().node("BR14"),
		track_graph().node("BR15"),
		track_graph().node("BR16"),
		track_graph().node("BR17"),
		track_graph().node("BR18")
	};
	int idx = static_cast<int>(vertex);
	if (idx == NUM_VERTICES) { return nullptr; }
	return nodes[idx];
}

Vertex node_to_vertex(track_node* node) {
	if (node == nullptr) { return Vertex::COUNT; }
	switch (node->type) {
	case NODE_BRANCH:
	case NODE_MERGE:
		if (node->num > NUM_SWITCHES_S) { return Vertex::MIDDLE; }
		return static_cast<Vertex>(static_cast<int>(Vertex::SW1) + node->num - 1);
	case NODE_ENTER:
	case NODE_EXIT:
		return static_cast<Vertex>(node->num - 1);
	default: break;
	}
	return Vertex::COUNT;
}


// ======================================== //
// ===== Track Raw Segment Structures ===== //
// ======================================== //

Segment::Segment() : has_node{}, id(-1), tid(-1) {}
Segment::Segment(Vertex vbegin, Vertex vend) : vbegin(vbegin), vend(vend), has_node{}, tid(-1) {
	static int ticket = 0;
	id = (ticket++);

	// skip auto attribution if it involves the middle segment
	if (vbegin == Vertex::MIDDLE || vend == Vertex::MIDDLE) { return; }
	track_node* begin = vertex_to_node(vbegin);
	track_node* end = vertex_to_node(vend);

	// find the all possible paths between the vertices
	static const int NUM_PATHS = 8;
	TrackPath paths[NUM_PATHS];
	djikstras(paths[0], begin, 			end);
	djikstras(paths[1], begin, 			end->reverse);
	djikstras(paths[2], begin->reverse, end);
	djikstras(paths[3], begin->reverse, end->reverse);
	djikstras(paths[4], end, 			begin);
	djikstras(paths[5], end, 			begin->reverse);
	djikstras(paths[6], end->reverse, 	begin);
	djikstras(paths[7], end->reverse, 	begin->reverse);

	// choose shortest viable path
	TrackPath* chosen = nullptr;
	for (int i = 0; i < NUM_PATHS; ++i) {
		if (paths[i].size() == 0) { continue; }
		if (chosen != nullptr && chosen->distance() <= paths[i].distance()) { continue; }
		chosen = &paths[i];
	}
	Assert(chosen != nullptr, "No path chosen in segment initialization");

	// mark all nodes in chosen path and its reverse
	TrackPath& path = *chosen;
	add_node(path.begin());
	for (int i = 0; i < path.size(); ++i) {
		add_node(path[i]->dest);
	}
}

void Segment::add_node(int node_id) {
	track_node* node = track_graph().node(node_id);
	Assert(node != nullptr, "invalid node id: %d", node_id);
	int rnode_id = track_graph().node_id(node->reverse);
	has_node[node_id] = has_node[rnode_id] = true;
}
void Segment::add_node(track_node* node) {
	add_node(track_graph().node_id(node));
}

int Segment::get_owner() const { return tid; }
void Segment::set_owner(int tid) { this->tid = tid; }

bool Segment::contains(int node_id) const {
	if (node_id < 0 || node_id >= TRACK_MAX) { return false; }
	return has_node[node_id];
}
bool Segment::contains(track_node* node) const {
	return contains(track_graph().node_id(node));
}
bool Segment::contains(sens_t& sensor) const {
	return contains(track_graph().node_id(sensor));
}


// ================================== //
// ===== Reservation Controller ===== //
// ================================== //

bool ReservationLog::try_reserve(int tid, track_node* node) {
	for (int i = 0; i < NUM_SEGMENTS; ++i) {
		if (!segments[i].contains(node)) { continue; }
		int owner = segments[i].get_owner();
		if (owner < 0 || owner == tid) { continue; }
		return false;
	}
	for (int i = 0; i < NUM_SEGMENTS; ++i) {
		if (!segments[i].contains(node)) { continue; }
		segments[i].set_owner(tid);
	}
	return true;
}

bool ReservationLog::try_release(int tid, track_node* node) {
	for (int i = 0; i < NUM_SEGMENTS; ++i) {
		if (!segments[i].contains(node)) { continue; }
		int owner = segments[i].get_owner();
		if (owner == tid) { segments[i].set_owner(-1); }
	}
	return true;
}


// ========================================== //
// ===== Reservation Log Raw Definition ===== //
// ========================================== //

ReservationLog::ReservationLog() : NUM_SEGMENTS((TRACK == TRACK_C) ? 30 : 29), segments{} {
	#if __TRACK == TRACK_C
	segments[0] = {Vertex::SW1, Vertex::EN8};	// track C exclusive
	segments[1] = {Vertex::SW1, Vertex::EN7};
	segments[2] = {Vertex::SW1, Vertex::SW2};

	segments[3] = {Vertex::SW2, Vertex::EN10};
	segments[4] = {Vertex::SW2, Vertex::SW3};

	segments[5] = {Vertex::SW3, Vertex::EN9};
	segments[6] = {Vertex::SW3, Vertex::SW18};

	segments[7] = {Vertex::SW4, Vertex::EN4};
	segments[8] = {Vertex::SW4, Vertex::EN6};	// track C exclusive
	segments[9] = {Vertex::SW4, Vertex::SW12};

	segments[10] = {Vertex::SW5, Vertex::EN3};
	segments[11] = {Vertex::SW5, Vertex::SW7};
	segments[12] = {Vertex::SW5, Vertex::SW18};

	segments[13] = {Vertex::SW6, Vertex::SW7};
	segments[14] = {Vertex::SW6, Vertex::SW18};
	segments[15] = {Vertex::SW6, Vertex::SW15};

	segments[16] = {Vertex::SW7, Vertex::SW8};

	segments[17] = {Vertex::SW8, Vertex::SW17};
	segments[18] = {Vertex::SW8, Vertex::SW9};

	segments[19] = {Vertex::SW9, Vertex::SW10};
	segments[20] = {Vertex::SW9, Vertex::SW11};

	segments[21] = {Vertex::SW10, Vertex::SW13};

	segments[22] = {Vertex::SW11, Vertex::SW12};
	segments[23] = {Vertex::SW11, Vertex::SW14};

	segments[24] = {Vertex::SW12, Vertex::EN5};

	segments[25] = {Vertex::SW13, Vertex::SW14};

	segments[26] = {Vertex::SW14, Vertex::SW15};

	segments[27] = {Vertex::SW15, Vertex::SW16};

	segments[28] = {Vertex::SW16, Vertex::SW17};

	segments[29] = {Vertex::EN1, Vertex::EN2};	// middle segment


	#elif __TRACK == TRACK_D


	segments[0] = {Vertex::SW1, Vertex::SW4};	// track D exclusive
	segments[1] = {Vertex::SW1, Vertex::EN7};
	segments[2] = {Vertex::SW1, Vertex::SW2};

	segments[3] = {Vertex::SW2, Vertex::EN10};
	segments[4] = {Vertex::SW2, Vertex::SW3};

	segments[5] = {Vertex::SW3, Vertex::EN9};
	segments[6] = {Vertex::SW3, Vertex::SW18};

	segments[7] = {Vertex::SW4, Vertex::EN4};
	segments[8] = {Vertex::SW4, Vertex::SW12};

	segments[9] = {Vertex::SW5, Vertex::EN3};
	segments[10] = {Vertex::SW5, Vertex::SW7};
	segments[11] = {Vertex::SW5, Vertex::SW18};

	segments[12] = {Vertex::SW6, Vertex::SW7};
	segments[13] = {Vertex::SW6, Vertex::SW18};
	segments[14] = {Vertex::SW6, Vertex::SW15};

	segments[15] = {Vertex::SW7, Vertex::SW8};

	segments[16] = {Vertex::SW8, Vertex::SW17};
	segments[17] = {Vertex::SW8, Vertex::SW9};

	segments[18] = {Vertex::SW9, Vertex::SW10};
	segments[19] = {Vertex::SW9, Vertex::SW11};

	segments[20] = {Vertex::SW10, Vertex::SW13};

	segments[21] = {Vertex::SW11, Vertex::SW12};
	segments[22] = {Vertex::SW11, Vertex::SW14};

	segments[23] = {Vertex::SW12, Vertex::EN5};

	segments[24] = {Vertex::SW13, Vertex::SW14};

	segments[25] = {Vertex::SW14, Vertex::SW15};

	segments[26] = {Vertex::SW15, Vertex::SW16};

	segments[27] = {Vertex::SW16, Vertex::SW17};

	segments[28] = {Vertex::EN1, Vertex::EN2};	// middle segment
	#endif

	// setup the middle segment node manually
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("E15"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("E2"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("C2"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("B3"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("E3"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("D2"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("B13"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("D15"));

	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("EN1"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("EN2"));

	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("BR153"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("BR154"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("BR155"));
	segments[NUM_SEGMENTS-1].add_node(track_graph().node_id("BR156"));
}
















// // =========================================== //
// // ===== Reservation Server API Handlers ===== //
// // =========================================== //

// void ReservationServer::rescall_Reserve(int id, bool is_blocking) {
// 	// case: segment ready
// 	if (benches[id].empty()) {
// 		benches[id].push_front(stid);
// 		segments[id].set_owner(stid);
// 		rp = true; reply(stid);

// 	// case: requesting to block for segment
// 	} else if (is_blocking) {
// 		benches[id].push_front(stid);

// 	// case: requesting query only 
// 	} else {
// 		rp = false; reply(stid);
// 	}
// }

// void ReservationServer::rescall_Release(int id) {
// 	Assert(!benches[id].empty(), "faulty reservation release made by task %d", stid);
// 	int owner = benches[id].pop_back();
// 	segments[id].set_owner(-1);
// 	rp = true; reply(owner);

// 	// unblock next waiting task, if any
// 	if (benches[id].empty()) { return; }
// 	owner = benches[id].back();
// 	rp = true; reply(owner);
// }


// // ======================================== //
// // ===== Reservation Server Interface ===== //
// // ======================================== //

// int ReservationServer::segment_id(sens_t& sensor) const {
// 	for (int i = 0; i < NUM_SEGMENTS; ++i) {
// 		if (segments[i].contains(sensor)) { return i; }
// 	}
// 	return -1;
// }

// const Segment& ReservationServer::operator[](sens_t& sensor) const {
// 	static Segment garbage = {};
// 	for (int i = 0; i < NUM_SEGMENTS; ++i) {
// 		if (segments[i].contains(sensor)) { return segments[i]; }
// 	}
// 	return garbage;
// }

// #define __reserve(init_flag) {
// 	bool acquire = init_flag;
// 	int seg_id = segment_id(sensor);
// 	if (seg_id < 0 || seg_id >= NUM_SEGMENTS) { return false; }
// 	if (MyTid() == segments[seg_id].get_owner()) { return true; }
// 	Send<Reservation,bool>(Tid(), {rescall_t::Reserve, seg_id, acquire}, acquire, message_t::RESERVATION_SERVER);
// 	return acquire;
// }

// bool ReservationServer::try_reserve(sens_t& sensor) { __reserve(false); }
// bool ReservationServer::reserve(sens_t& sensor) { __reserve(true); }
// void ReservationServer::release(sens_t& sensor) {
// 	bool released;
// 	int seg_id = segment_id(sensor);
// 	if (seg_id < 0 || seg_id >= NUM_SEGMENTS) { return; }
// 	if (MyTid() != segments[seg_id].get_owner()) { return; }
// 	Send<Reservation,bool>(Tid(), {rescall_t::Release, seg_id}, released, message_t::RESERVATION_SERVER);
// }
