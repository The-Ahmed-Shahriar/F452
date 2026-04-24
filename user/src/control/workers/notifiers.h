#pragma once

#include <lib452.h>
#include "control/trackserver.h"


// ======================= //
// === Sensor Notifier === //
// ======================= //

task(SensorNotifier,
	void main();
  public:
	SensorNotifier();
);


// ====================== //
// === Timer Notifier === //
// ====================== //

task(TimerNotifier,
	// wait bench for awaiting clients
	static const int CAP = 9*NUM_TRAINS;	// num tasks per train (3) x error cap expectation (3) = 9 overhead scale
	Buffer<int,CAP> bench;
	bool is_avail;

	// time tracker for locationing services
	track_node* node;
	int target;

	void main();
  public:
	TimerNotifier();

	bool AwaitNode(track_node* node, int target);
	void Invalidate();

	void AddWaiter(int tid);
	void FlushBench();
);
