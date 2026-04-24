#include <string.h>
#include "syscalls.h"
#include "meta.h"
#include "__compiler_flags.h"
#include "track_data.h"
#include "track_graph.h"


// =============================== //
// ===== Track Graph Utility ===== //
// =============================== //

// number ranges for each node type
static constexpr const int HI_SENS  = NUM_SENS_IDS;
static constexpr const int HI_BRMR  = 22;
static constexpr const int HI_ENEX  = 10;

// starting id numbers
static constexpr const int START_BR = NUM_SENS;
static constexpr const int START_MR = NUM_SENS + 1;
static constexpr const int START_EN = NUM_SENS + 2*NUM_SWITCHES;
static constexpr const int START_EX = NUM_SENS + 2*NUM_SWITCHES + 1;

TrackGraph& track_graph() {
	static TrackGraph graph;
	return graph;
}

TrackGraph::TrackGraph() {
	if (TRACK == TRACK_C) {
		init_tracka(track);
	} else {
		init_trackb(track);
	}
}


// ================================= //
// ===== Track Graph Interface ===== //
// ================================= //

// mappings to name
const char* TrackGraph::node_name(int id) const {
	return track[id].name;
}
const char* TrackGraph::node_name(sens_t& sensor) const {
	return node_name(node_id(sensor));
}
const char* TrackGraph::node_name(track_node* node) const {
	return node_name(node_id(node));
}

// mappings to id
int TrackGraph::node_id(const char* name) const {
	int id = 0;
	int idx = 2;
	int hi = 0;
	int num = 0;
	int multiplier;
	bool allow_double = false;

	// case: branch
	if (name[0] == 'B' && name[1] == 'R') { id = START_BR; hi = HI_BRMR; allow_double = true; }
	// case: merge
	else if (name[0] == 'M' && name[1] == 'R') { id = START_MR; hi = HI_BRMR; allow_double = true; }
	// case: entry
	else if (name[0] == 'E' && name[1] == 'N') { id = START_EN; hi = HI_ENEX; }
	// case: exit
	else if (name[0] == 'E' && name[1] == 'X') { id = START_EX; hi = HI_ENEX; }
	// case: sensor
	else if (name[0] >= BANK_A && name[0] <= BANK_E) { id = (name[0]-BANK_A)*HI_SENS; hi = HI_SENS; idx = 1; }
	// case: return negative id (error code)
	else { return -1; }
	multiplier = idx;

	// extract enumeration number
	num += (name[idx++] - '0');
	if (name[idx]) { num = num*10 + (name[idx++] - '0'); }
	if (name[idx]) { num = num*10 + (name[idx++] - '0'); }
	if (num >= SW_0_0 && num <= SW_1_1) {
		if (!allow_double) { return -2; }
		num -= SW_0_0 - 18 - 1;
	}
	if (num == 0 || num > hi) { return -3; }

	// special case with track D (no EN6, EX6, EN8, EX8)
	if (TRACK == TRACK_D && (name[1] == 'N' || name[1] == 'X') && name[0] == 'E') {
		if (num == 6) { return -4; }
		if (num == 8) { return -5; }
		if (num > 6) { id -= 2; }
		if (num > 8) { id -= 2; }
	}

	// compute and return id
	id += (num-1) * multiplier;
	return id;
}
int TrackGraph::node_id(sens_t& sensor) const {
	return sensor.id-1;
}
int TrackGraph::node_id(track_node* node) const {
	return node-track;
}

// mappings to graph node
track_node* TrackGraph::node(int id) {
	if (id < 0 || id >= TRACK_MAX) { return nullptr; }
	return &track[id];
}
track_node* TrackGraph::node(const char* name) {
	return node(node_id(name));
}
track_node* TrackGraph::node(sens_t& sensor) {
	return node(node_id(sensor));
}

// access graph edge
track_edge* TrackGraph::edge(int id, int dir) {
	if (id < 0 || id >= TRACK_MAX) { return nullptr; }
	return &track[id].edge[dir];
}
track_edge* TrackGraph::edge(const char* name, int dir) {
	return edge(node_id(name), dir);
}


// ====================================== //
// ===== Track Path Data Structrure ===== //
// ====================================== //

// constructors
TrackPath::TrackPath() : dist(0), path(), refs{} {}
TrackPath::TrackPath(TrackPath& other, track_edge* edge) : dist(other.dist), path(other.path) {
	memcpy(refs, other.refs, sizeof(refs[0])*TRACK_MAX);
	if (edge) { push(edge); }
}

// modifier methods
void TrackPath::reset() {
	dist = 0;
	path.reset();
	memset(refs, 0, sizeof(refs[0])*TRACK_MAX);
}
void TrackPath::push(track_edge* edge) {
	// verify edge validity
	if (edge == nullptr) { return; }
	if (!path.empty() && edge->src != path.front()->dest) { return; }

	// update path head state
	path.push_front(edge);
	dist += edge->dist;
	refs[track_graph().node_id(edge->dest)] += 1;
}
track_edge* TrackPath::pop() {
	// verify path buffer validity
	if (path.empty()) { return nullptr; }

	// update path tail state
	track_edge* edge = path.pop_back();
	dist -= edge->dist;
	refs[track_graph().node_id(edge->dest)] -= 1;
	return edge;
}

// accessor methods
PathBuffer& TrackPath::rawbuffer() { return path; }
int TrackPath::size() const { return path.size(); }
int TrackPath::distance() const { return dist; }
track_node* TrackPath::begin() {
	if (path.empty()) { return nullptr; }
	return path.back()->src;
}
track_node* TrackPath::end() {
	if (path.empty()) { return nullptr; }
	return path.front()->dest;
}

// operators and manipulator methods
bool TrackPath::operator<=(const TrackPath& other) const {
	return dist <= other.dist;
}
track_edge* TrackPath::operator[](int idx) {
	if (idx < 0 || idx >= path.size()) { return nullptr; }
	return path[idx];
}
bool TrackPath::contains(track_node* node) {
	if (!node) { return false; }
	return refs[track_graph().node_id(node)] > 0		// non-src node
		|| (!path.empty() && node == path[0]->src);		// src node
}
void TrackPath::offset(int off) { dist += off; }


// ====================================== //
// ===== Track Cycle Data Structure ===== //
// ====================================== //

// ctor public interface
TrackCycle::TrackCycle(sens_t start_sensor, int num_edges, int dirs[]) {
	init(track_graph().node_id(start_sensor), num_edges, dirs);
}
TrackCycle::TrackCycle(int start_id, int num_edges, int dirs[]) {
	init(start_id, num_edges, dirs);
}
void TrackCycle::init(int start_id, int num_edges, int dirs[]) {
	// validate parameters
	Assert(start_id >= 0 && start_id < TRACK_MAX, "invalid TrackCycle ctor start id: %d", start_id);

	// initialize nill membership
	for (int i = 0; i < TRACK_MAX; ++i) { member[i] = false; }

	// trace cycle edges
	int id = start_id;
	for (int i = 0; i < num_edges; ++i) {
		Assert(dirs[i] == DIR_AHEAD || dirs[i] == DIR_STRAIGHT
				|| dirs[i] == DIR_CURVED, "invalid direction");
		member[id] = true;

		track_edge* edge = track_graph().edge(id, dirs[i]);
		Assert(edge != nullptr, "invalid edge");
		Assert(edge->dest != nullptr, "invalid edge destination");

		cycle.push_front(edge);
		id = track_graph().node_id(edge->dest);
	}
	Assert(id == start_id, "cycle malformed!");
}

// reverse cycle construction
TrackCycle::TrackCycle() {}
TrackCycle TrackCycle::make_reverse() {
	// cannot simply traverse and reverse - need to ensure reverse edge ordering
	TrackCycle rev;
	int N = cycle.size();
	track_edge* temp_buf[N];

	// initialize nill membership
	for (int i = 0; i < TRACK_MAX; ++i) { rev.member[i] = false; }

	// extract the reverse of each edge in the cycle
	for (int i = 0; i < N; ++i) {
		temp_buf[i] = cycle.back()->reverse;
		cycle.push_front(cycle.pop_back());
	}

	// load reverse edges in appropriate order, and update memberships
	for (int i = N-1; i >= 0; --i) {
		rev.cycle.push_front(temp_buf[i]);
		rev.member[track_graph().node_id(temp_buf[i]->src)] = true;
	}
	return rev;
}

// node membership methods
bool TrackCycle::hasNode(sens_t& sensor) const {
	return hasNode(track_graph().node_id(sensor));
}
bool TrackCycle::hasNode(int id) const {
	return (id >= 0 && id < TRACK_MAX && member[id]);
}

// node traversal methods
int TrackCycle::traverseTo(sens_t& sensor) {
	return traverseTo(track_graph().node_id(sensor));
}

int TrackCycle::traverseTo(int id) {
	// validate cycle state
	Assert(hasNode(id), "cycle does not have this node");

	// setup for traversal
	int N = cycle.size();
	int dist = 0;

	for (int i = 0; i < N; ++i) {
		// check first, cycle later
		track_edge* edge = cycle.back();
		if (id == track_graph().node_id(edge->src)) { break; }
		edge = cycle.pop_back();
		cycle.push_front(edge);
		dist += edge->dist;
	}
	return dist;
}
