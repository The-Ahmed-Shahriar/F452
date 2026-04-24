#pragma once

#include <lib452.h>
#include "control/trackserver.h"


task(TrainControl,
	const int RAND_MAX = NUM_SENS;
	const int MIN_DIST = 1800;

	uint32_t train;
	int id;
	mrk_step_t step;
	location_t src_loc, dst_loc;
	TrackPath path;

	void main();
  public:
	TrainControl();
);

struct TCConfig{
	uint32_t train;
	mrk_step_t step;
	location_t init_loc;
};
extern TrainControl* controllers[NUM_TRAINS];
