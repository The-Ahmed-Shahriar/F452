/* THIS FILE IS GENERATED CODE -- DO NOT EDIT */

#pragma once

#include "types/float.h"
#include "__compiler_flags.h"
#include "commands.h"
#include "meta.h"

static constexpr const int TRAIN_LENGTH = 200;	// 20cm, 200mm


// =========================== //
// === Speed Level Mapping === //
// =========================== //

// speed level mapping for velocities
static constexpr const int NUM_SPEEDS = 5;
static constexpr const int SPEEDS[NUM_SPEEDS] = { 6, 8, 10, 12, 14 };

// speed level mapping pairs for acceleration
static constexpr const int NUM_SPEED_PAIRS = 6;
static constexpr const int SPEED_PAIRS[NUM_SPEED_PAIRS][2] = {
	{6, 10},
	{6, 14},
	{10, 6},
	{10, 14},
	{14, 6},
	{14, 10}
};

// inverse mapping for velocities
constexpr inline int SPEED_ID(uint32_t speed) {
	switch (speed) {
		case 6: return 0;
		case 8: return 1;
		case 10: return 2;
		case 12: return 3;
		case 14: return 4;
		default: return NUM_SPEEDS;  // invalid
	}
}


// ===================== //
// === Velocity Data === //
// ===================== //

#if __TRACK == TRACK_C
static const Float VELOCITIES[NUM_TRAINS][NUM_SPEEDS] = {
	{ Float::fromRaw(96984), Float::fromRaw(145937), Float::fromRaw(214845), Float::fromRaw(295574), Float::fromRaw(383510) },		// train 10 : reuse train 14 data
	{ Float::fromRaw(96984), Float::fromRaw(145937), Float::fromRaw(214845), Float::fromRaw(295574), Float::fromRaw(383510) },		// train 12 : reuse train 14 data
	{ Float::fromRaw(95376), Float::fromRaw(140713), Float::fromRaw(207825), Float::fromRaw(285231), Float::fromRaw(368537) },
	{ Float::fromRaw(96984), Float::fromRaw(145937), Float::fromRaw(214845), Float::fromRaw(295574), Float::fromRaw(383510) },
	{ Float::fromRaw(98059), Float::fromRaw(145509), Float::fromRaw(214509), Float::fromRaw(296072), Float::fromRaw(379783) },
	{ Float::fromRaw(97866), Float::fromRaw(145148), Float::fromRaw(214671), Float::fromRaw(295246), Float::fromRaw(384013) },
	{ Float::fromRaw(101887), Float::fromRaw(151459), Float::fromRaw(224074), Float::fromRaw(307404), Float::fromRaw(401397) },
	{ Float::fromRaw(96984), Float::fromRaw(145937), Float::fromRaw(214845), Float::fromRaw(295574), Float::fromRaw(383510) }		// train 55 : reuse train 14 data
};

#elif __TRACK == TRACK_D
static const Float VELOCITIES[NUM_TRAINS][NUM_SPEEDS] = {
	{ Float::fromRaw(97699), Float::fromRaw(146083), Float::fromRaw(214845), Float::fromRaw(295008), Float::fromRaw(380024) },		// train 10 : reuse train 14 data
	{ Float::fromRaw(97699), Float::fromRaw(146083), Float::fromRaw(214845), Float::fromRaw(295008), Float::fromRaw(380024) },		// train 12 : reuse train 14 data
	{ Float::fromRaw(95065), Float::fromRaw(140533), Float::fromRaw(207693), Float::fromRaw(285760), Float::fromRaw(372383) },
	{ Float::fromRaw(97699), Float::fromRaw(146083), Float::fromRaw(214845), Float::fromRaw(295008), Float::fromRaw(380024) },
	{ Float::fromRaw(97764), Float::fromRaw(145357), Float::fromRaw(214514), Float::fromRaw(295604), Float::fromRaw(384518) },
	{ Float::fromRaw(98191), Float::fromRaw(145639), Float::fromRaw(214545), Float::fromRaw(295933), Float::fromRaw(384569) },
	{ Float::fromRaw(103318), Float::fromRaw(151294), Float::fromRaw(224211), Float::fromRaw(308767), Float::fromRaw(401507) },
	{ Float::fromRaw(97699), Float::fromRaw(146083), Float::fromRaw(214845), Float::fromRaw(295008), Float::fromRaw(380024) }		// train 55 : reuse train 14 data
};

#else
#error "No track recognition provided"
#endif


// ========================= //
// === Acceleration Data === //
// ========================= //

#if __TRACK == TRACK_C
static const Float ACCELERATIONS[NUM_TRAINS][NUM_SPEED_PAIRS] = {
	{ Float::fromRaw(841), Float::fromRaw(840), Float::fromRaw(-577), Float::fromRaw(2715), Float::fromRaw(-2120), Float::fromRaw(-1276) },		// train 10: reuse train 14 data
	{ Float::fromRaw(841), Float::fromRaw(840), Float::fromRaw(-577), Float::fromRaw(2715), Float::fromRaw(-2120), Float::fromRaw(-1276) },		// train 12: reuse train 14 data
	{ Float::fromRaw(839), Float::fromRaw(849), Float::fromRaw(-529), Float::fromRaw(2537), Float::fromRaw(-1925), Float::fromRaw(-1108) },
	{ Float::fromRaw(841), Float::fromRaw(840), Float::fromRaw(-577), Float::fromRaw(2715), Float::fromRaw(-2120), Float::fromRaw(-1276) },
	{ Float::fromRaw(835), Float::fromRaw(840), Float::fromRaw(-576), Float::fromRaw(2822), Float::fromRaw(-2032), Float::fromRaw(-1188) },
	{ Float::fromRaw(841), Float::fromRaw(840), Float::fromRaw(-577), Float::fromRaw(2715), Float::fromRaw(-2120), Float::fromRaw(-1276) },		// train 17: reuse train 14 data
	{ Float::fromRaw(932), Float::fromRaw(932), Float::fromRaw(-584), Float::fromRaw(3020), Float::fromRaw(-2292), Float::fromRaw(-1330) },
	{ Float::fromRaw(841), Float::fromRaw(840), Float::fromRaw(-577), Float::fromRaw(2715), Float::fromRaw(-2120), Float::fromRaw(-1276) },		// train 55: reuse train 14 data
};

#elif __TRACK == TRACK_D
static const Float ACCELERATIONS[NUM_TRAINS][NUM_SPEED_PAIRS] = {
	{ Float::fromRaw(894), Float::fromRaw(936), Float::fromRaw(-565), Float::fromRaw(2815), Float::fromRaw(-2028), Float::fromRaw(-1127) },		// train 10: reuse train 14 data
	{ Float::fromRaw(894), Float::fromRaw(936), Float::fromRaw(-565), Float::fromRaw(2815), Float::fromRaw(-2028), Float::fromRaw(-1127) },		// train 12: reuse train 14 data
	{ Float::fromRaw(851), Float::fromRaw(850), Float::fromRaw(-525), Float::fromRaw(2814), Float::fromRaw(-1986), Float::fromRaw(-1142) },
	{ Float::fromRaw(894), Float::fromRaw(936), Float::fromRaw(-565), Float::fromRaw(2815), Float::fromRaw(-2028), Float::fromRaw(-1127) },
	{ Float::fromRaw(842), Float::fromRaw(859), Float::fromRaw(-532), Float::fromRaw(2972), Float::fromRaw(-2098), Float::fromRaw(-1224) },
	{ Float::fromRaw(851), Float::fromRaw(886), Float::fromRaw(-557), Float::fromRaw(2934), Float::fromRaw(-2090), Float::fromRaw(-1212) },
	{ Float::fromRaw(924), Float::fromRaw(925), Float::fromRaw(-597), Float::fromRaw(3075), Float::fromRaw(-2302), Float::fromRaw(-1315) },
	{ Float::fromRaw(894), Float::fromRaw(936), Float::fromRaw(-565), Float::fromRaw(2815), Float::fromRaw(-2028), Float::fromRaw(-1127) },		// train 55: reuse train 14 data
};

#else
#error "No track recognition provided"
#endif


// ============================== //
// === Stopping Distance Data === //
// ============================== //

static const int STOPDIST[NUM_SPEEDS] = { 156, 305, 563, 947, 1518 };


// ====================== //
// === Data Accessors === //
// ====================== //

Float static_velocity(uint32_t train, mrk_step_t step);
Float static_acceleration(uint32_t train, mrk_step_t step1, mrk_step_t step2);
int static_stopdist(uint32_t train, mrk_step_t step);
