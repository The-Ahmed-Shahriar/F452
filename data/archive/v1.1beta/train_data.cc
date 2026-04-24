#include "train_data.h"


// ====================== //
// === Data Accessors === //
// ====================== //

static Float __velocity(uint32_t train, uint16_t speed) {
	static const Float zero;

	// train id
	int train_id = TRAIN_ID(train);
	if (train_id == NUM_TRAINS) { return zero; }
	
	// speed id
	int speed_id = SPEED_ID(speed);
	if (speed_id == NUM_SPEEDS) { return zero; }

	// fetch appropriate velocity
	return VELOCITIES[train_id][speed_id];
}

static int __stopdist(uint32_t train, uint16_t speed) {
	// TODO: replace with data
	(void) train;
	static const int MAX = 1178;
	if (speed == 14) { return MAX; }
	return speed * (MAX/14);
}

