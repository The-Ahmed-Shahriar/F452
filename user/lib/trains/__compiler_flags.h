#pragma once


// =============================== //
// === Compiler Configurations === //
// =============================== //

// resolve track identification from preprocessor flag
#define TRACK_C 'c'
#define TRACK_D 'd'

#if !defined(__TRACK)
#error "No track specified"
#elif __TRACK != TRACK_C && __TRACK != TRACK_D
#error "Unrecognized track identification"
#else
constexpr const char TRACK = __TRACK;
#endif

// fetch single train number for TC1 from preprocessor flag
#if !defined(__TRAIN)
#error "No train number specified for tc1"
#else
constexpr const int TC1_TRAIN = __TRAIN;
#endif

// fetch train speed setting from preprocessor flag
#if !defined(__SPEED)
#error "No train speed setting specified"
#elif __SPEED < 6
#error "Train speed setting too slow"
#elif __SPEED > 14
#error "Train speed not allowed"
#else
constexpr const char SPEED = __SPEED;
#endif
