/* THIS FILE IS GENERATED CODE -- DO NOT EDIT */

#pragma once

#include "types/float.h"
#include "__compiler_flags.h"
#include "meta.h"


// speed level mapping for TC1
static constexpr const int NUM_SPEEDS = 5;
static constexpr const int SPEEDS[NUM_SPEEDS] = { 6, 8, 10, 12, 14 };

constexpr inline uint32_t SPEED_ID(uint32_t speed) {
	switch (speed) {
		case 6: return 0;
		case 8: return 1;
		case 10: return 2;
		case 12: return 3;
		case 14: return 4;
		default: return NUM_SPEEDS;  // invalid
	}
}

#if __TRACK == TRACK_C
static constexpr const Float VELOCITIES[NUM_TRAINS][NUM_SPEEDS] = {
	{ Float::fromRaw(95376), Float::fromRaw(140713), Float::fromRaw(207825), Float::fromRaw(285231), Float::fromRaw(368537) },
	{ Float::fromRaw(96984), Float::fromRaw(145937), Float::fromRaw(214845), Float::fromRaw(295574), Float::fromRaw(383510) },
	{ Float::fromRaw(98059), Float::fromRaw(145509), Float::fromRaw(214509), Float::fromRaw(296072), Float::fromRaw(379783) },
	{ Float::fromRaw(97866), Float::fromRaw(145148), Float::fromRaw(214671), Float::fromRaw(295246), Float::fromRaw(384013) },
	{ Float::fromRaw(101887), Float::fromRaw(151459), Float::fromRaw(224074), Float::fromRaw(307404), Float::fromRaw(401397) },
	{ Float::fromRaw(0), Float::fromRaw(0), Float::fromRaw(0), Float::fromRaw(0), Float::fromRaw(0) }
};

#elif __TRACK == TRACK_D
static constexpr const Float VELOCITIES[NUM_TRAINS][NUM_SPEEDS] = {
	{ Float::fromRaw(95065), Float::fromRaw(140533), Float::fromRaw(207693), Float::fromRaw(285760), Float::fromRaw(372383) },
	{ Float::fromRaw(97699), Float::fromRaw(146083), Float::fromRaw(214845), Float::fromRaw(295008), Float::fromRaw(380024) },
	{ Float::fromRaw(97764), Float::fromRaw(145357), Float::fromRaw(214514), Float::fromRaw(295604), Float::fromRaw(384518) },
	{ Float::fromRaw(98191), Float::fromRaw(145639), Float::fromRaw(214545), Float::fromRaw(295933), Float::fromRaw(384569) },
	{ Float::fromRaw(103318), Float::fromRaw(151294), Float::fromRaw(224211), Float::fromRaw(308767), Float::fromRaw(401507) },
	{ Float::fromRaw(0), Float::fromRaw(0), Float::fromRaw(0), Float::fromRaw(0), Float::fromRaw(0) }
};

#else
#error "No track recognition provided"
#endif
