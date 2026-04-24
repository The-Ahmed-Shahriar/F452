#pragma once

#include <lib452.h>
#include "control/trackserver.h"


// ======================= //
// === Attributor Task === //
// ======================= //

task(Attributor,
	// message passing
	const int server_tid;
	TrackMessage msg, rp;

	// control structures
	TrackPath trajectory;
	Track* track;
	Train* obj;

	// iteration counter for calib
	static const int SKIP_CALIB = 5;
	int counter;

	// computed location cache
	track_node* cached_sensor;
	location_t cached_loc;
	int cached_time;

  private:
	// controller
	void main();
	void rendezvous();
	void refill_trajectory();
	track_edge* next_edge(track_node* node) const;

	// kinematics computation
	int compute_stopdist();
	int compute_stoptime(int dist);

  public:
  	// access interface
	Attributor();
	location_t where();
	TrackPath& get_trajectory();

	// control procedures
	void reset(track_node* start);
	void change_step(mrk_step_t step);
	void change_switch(track_node* branch);
	bool colliding(Attributor* other);
);
