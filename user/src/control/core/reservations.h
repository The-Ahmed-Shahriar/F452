#pragma once

#include <lib452.h>


// ==================================== //
// === Track Raw Segment Structures === //
// ==================================== //

enum class Vertex {
	EN1, EN2, EN3, EN4, EN5, EN6, EN7, EN8, EN9, EN10,
	MIDDLE,
	SW1, SW2, SW3, SW4, SW5, SW6, SW7, SW8, SW9,
	SW10, SW11, SW12, SW13, SW14, SW15, SW16, SW17, SW18,
	COUNT
};

constexpr const int NUM_VERTICES = static_cast<int>(Vertex::COUNT);
constexpr const int SEGMENTS_MAX = 30;

track_node* vertex_to_node(Vertex vertex);
Vertex node_to_vertex(track_node* node);

class Segment {
	// physical attributes
	Vertex vbegin;
	Vertex vend;
	bool has_node[TRACK_MAX];

	// ownership attributes
	int id;		// unique id number
	int tid;	// task id

  public:
	Segment();
	Segment(Vertex vbegin, Vertex vend);

	// add node and its reverse
	void add_node(int node_id);
	void add_node(track_node* node);

	int get_owner() const;
	void set_owner(int tid);

	bool contains(int node_id) const;
	bool contains(track_node* node) const;
	bool contains(sens_t& sensor) const;
};


// ================================ //
// === Reservation Control Data === //
// ================================ //

class ReservationLog {
	const int NUM_SEGMENTS;
	Segment segments[SEGMENTS_MAX];
  public:
	ReservationLog();

	// multiple ways to reserve segment
	bool try_reserve(int tid, track_node* node);

	// matching release patterns
	bool try_release(int tid, track_node* node);
};


// ========================== //
// === Reservation Server === //
// ========================== //


// server(ReservationServer,
// 	// segment state
// 	static const int MAX_SEGMENTS = 34;
// 	const int NUM_SEGMENTS;
// 	Segment segments[MAX_SEGMENTS];

// 	// segment mutual exclusion
// 	Buffer<int,NUM_TRAINS> benches[MAX_SEGMENTS];

// 	// message passing
// 	Reservation msg;
// 	bool rp; int stid;

//   private:
// 	// server abstraction contract
// 	void receive();
// 	void process();
// 	void reply(int rtid);

// 	// direct communication API handlers
// 	void rescall_Reserve(int id, bool is_blocking);
// 	void rescall_Release(int id);

// 	// helpers

//   public:
// 	// construction, identification
// 	ReservationServer();
// 	int segment_id(sens_t& sensor) const;
// 	const Segment& operator[](sens_t& sensor) const;
	
// 	// reservation locking interface
// 	bool try_reserve(sens_t& sensor);
// 	bool reserve(sens_t& sensor);
// 	void release(sens_t& sensor);
// );

// ReservationServer& res_server();
