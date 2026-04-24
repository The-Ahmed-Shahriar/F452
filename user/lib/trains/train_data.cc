#include "train_data.h"


// ====================== //
// === Data Accessors === //
// ====================== //

Float static_velocity(uint32_t train, mrk_step_t step) {
	// train id
	int train_id = TRAIN_ID(train);
	if (train_id == NUM_TRAINS) { return {0}; }
	
	// speed id
	int speed_id = SPEED_ID(static_cast<int>(step));
	if (speed_id == NUM_SPEEDS) { return {0}; }

	// fetch appropriate velocity
	return VELOCITIES[train_id][speed_id];
}

#define is_member(rel, lo, hi) ((s1 rel s2) && (s1 >= (lo)) && (s1 <= (hi)) && (s2 >= (lo)) && (s2 <= (hi)))

Float static_acceleration(uint32_t train, mrk_step_t step1, mrk_step_t step2) {
	// validate train id
	int train_id = TRAIN_ID(train);
	if (train_id == NUM_TRAINS) { return {0}; }

	// validate speed steps
	int s1 = static_cast<int>(step1);
	int s2 = static_cast<int>(step2);
	if (s1 == s2) { return {0}; }
	if (s1 < 0 || s1 > 14 || s2 < 0 || s2 > 14) { return {0}; }

	// special resting velocity cases
	static const Float FACTOR = {1};	// TODO: ?
	if (s1 == 0 && s2 == 10) { return ACCELERATIONS[train_id][0] * FACTOR; }
	if (s1 == 0 && s2 == 14) { return ACCELERATIONS[train_id][1] * FACTOR; }
	if (s1 == 14 && s2 == 0) { return ACCELERATIONS[train_id][4] * FACTOR; }
	if (s1 == 10 && s2 == 0) { return ACCELERATIONS[train_id][2] * FACTOR; }

	// find matching speed pair
	// 10 <-> 14
	if (is_member(<, 10, 14)) { return ACCELERATIONS[train_id][3]; }
	if (is_member(>, 10, 14)) { return ACCELERATIONS[train_id][5]; }

	// 6 <-> 10
	if (is_member(<, 6, 10)) { return ACCELERATIONS[train_id][0]; }
	if (is_member(>, 6, 10)) { return ACCELERATIONS[train_id][2]; }

	// 6 <-> 14
	if (is_member(<, 6, 14)) { return ACCELERATIONS[train_id][1]; }
	if (is_member(>, 6, 14)) { return ACCELERATIONS[train_id][4]; }

	// invalid pair - don't tamper with acceleration
	return {0};
}

int static_stopdist(uint32_t train, mrk_step_t step) {
	// train id
	static const int DEFAULT = STOPDIST[NUM_SPEEDS-1];
	int train_id = TRAIN_ID(train);
	if (train_id == NUM_TRAINS) { return DEFAULT; }
	(void)train_id;
	
	// speed id
	int speed_id = SPEED_ID(static_cast<int>(step));
	if (speed_id == NUM_SPEEDS) { return DEFAULT; }

	// fetch appropriate velocity
	return STOPDIST[speed_id];
}
