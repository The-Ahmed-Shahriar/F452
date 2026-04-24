#pragma once

#include "containers/buffer.h"
#include "track_node.h"

// Forward declarations
class TrackGraph;


// ============================= //
// === Global Track Topology === //
// ============================= //

TrackGraph& track_graph();

class TrackGraph {
	// data
	track_node track[TRACK_MAX];
  private:
	friend TrackGraph& track_graph();
	TrackGraph();

  public:
	// string manipulation
	static const int STRLEN = 6;

	// mapping functions
	const char* node_name(int id) const;
	const char* node_name(sens_t& sensor) const;
	const char* node_name(track_node* node) const;

	int node_id(const char* name) const;
	int node_id(sens_t& sensor) const;
	int node_id(track_node* node) const;

	track_node* node(int id);
	track_node* node(const char* name);
	track_node* node(sens_t& sensor);
	
	// access edges
	track_edge* edge(int id, int dir=DIR_AHEAD);
	track_edge* edge(const char* name, int dir=DIR_AHEAD);
}; // TrackGraph


// ================================= //
// === Track Path Data Structure === //
// ================================= //

typedef Buffer<track_edge*,TRACK_MAX> PathBuffer;

class TrackPath {
	int dist;
	PathBuffer path;
	int refs[TRACK_MAX];
  public:
  	// constructors
	TrackPath();
	TrackPath(TrackPath& other, track_edge* edge);

	// modifier methods
	void reset();
	void push(track_edge* edge);
	track_edge* pop();
	
	// accessor methods
	PathBuffer& rawbuffer();
	int size() const;
	int distance() const;
	track_node* begin();
	track_node* end();
	
	// operators and manipulator methods
	bool operator<=(const TrackPath& other) const;
	track_edge* operator[](int idx);
	bool contains(track_node* node);
	void offset(int off);
};


// ================================== //
// === Track Cycle Data Structure === //
// ================================== //

class TrackCycle {
	// tracks as last traversed node at cycle.back()->src
	bool member[TRACK_MAX];
	Buffer<track_edge*,TRACK_MAX> cycle;

  private:
	void init(int start_id, int num_edges, int dirs[]);
	TrackCycle();

  public:
  	// expects at least two directions, leading back to start_id
	TrackCycle(sens_t sensor, int num_edges, int dirs[]);
	TrackCycle(int start_id, int num_edges, int dirs[]);
	TrackCycle make_reverse();

	// membership methods
	bool hasNode(sens_t& sensor) const;
	bool hasNode(int id) const;

	// traverse the cycle (must have > 1 nodes) ; return the distance delta
	int traverseTo(sens_t& sensor);
	int traverseTo(int id);
};
