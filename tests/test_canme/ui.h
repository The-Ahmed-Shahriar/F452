#pragma once

#include <lib452.h>


// ========================== //
// === Clock Display Task === //
// ========================== //

task(UIClock,
	int ticks;
	int tenths, seconds, minutes;
	char pad_minutes, pad_seconds;

	void main();
	void print();
  public:
	UIClock();
);

// === TODO: Idle Percentage Display - access percentage with extern (link somehow?)
