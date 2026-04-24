#pragma once

/**
 * NOTE:
 * - to avoid quorum failure for the players, use any number that has
 *   remainder of 0 or 3 when divided by 4 (RPS_MAX_PLAYERS == 0,3 (mod 4))
 * - not that you have to avoid quorum failure, as then one client would remain
 *   reply-blocked forever (and feel lonely for the remainder of their life :/)
 */


// ============== //
// === Config === //
// ============== //

// Application constants
constexpr int RPS_SRV_PRIO = 1;
constexpr int RPS_CLI_PRIO = 3;
constexpr int RPS_MAX_PLAYERS = 5;
constexpr int RPS_RAND_SEED = 452;
constexpr char RPS_SERVER_NAME[] = "CS 452 RPS Server";
constexpr char RPS_CALL_NAMES[][8] = {
	"Signup",
	"Play",
	"Quit"
};
constexpr char RPS_NAMES[][10] = {
	"Rock",
	"Paper",
	"Scissors"
};

// Task creation wrappers
int create_rps_server();
int create_rps_client();


// ===================== //
// === RPS Interface === //
// ===================== //

// Types of calls the rps server will support
enum class rps_call_t : char { Signup=0, Play, Quit };

// Return status codes
enum class rps_ret_t : char { ACK=0, NAK, ERR };

// Actual rps play
enum class rps_play_t : char { ROCK=0, PAPER, SCISSORS };

// Communication structs for rps
struct rps_msg_t {
	rps_call_t call;
	rps_play_t play;
}; // rps_msg_t
