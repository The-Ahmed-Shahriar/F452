#pragma once

#include <lib452.h>

// Forward declarations
class SensorNotifier;
class TimerNotifier;
class Attributor;


// ========================= //
// === Track Server Data === //
// ========================= //

struct location_t {
	track_node* node;
	int offset;
  public:
	void reverse();
};

enum class trcall_t {
	None,
	Sensor,				// SensorNotifier: <sensor, time> sensor activation detection
	Timer,				// TimerNotifier: <node, timer> simple delay await job

	Initialize,			// Attributor: initialization data
	Attribute,			// Attributor: <location, time> waitfor sensor (if any) or timer (absolute)
	
	Reserve, 			// Attributor: <segment, direction> reserve track segment
	Release, 			// Attributor: <segment> release track segment
	Route, 				// Attributor: <route> request routing path
};

struct TrackMessage {
	trcall_t id;			// sensor | timer | attributor
	int tid;				// sensor | timer | attributor

	track_node* node;       // sensor | timer | attributor
	int train;				//        |       | attributor
	int time;				// sensor | timer | attributor
	void* info_struct;		//        |       | attributor
	
  public:
	TrackMessage(TrackMessage&) = default;
	TrackMessage();
	TrackMessage(sens_t sensor, int time);					// SensorNotifier
	TrackMessage(int train, track_node* node, int time);	// Attributor

	template<typename T>	// anywhere that requires trackserver data sharing
	TrackMessage(T* info_struct) : id(trcall_t::Initialize), info_struct(static_cast<void*>(info_struct)) {}

	// for timer notifier
	bool operator<=(TrackMessage& other) const;
};


// ======================================= //
// === Track and Train Data Structures === //
// ======================================= //

struct Track {
	int sw_single[NUM_SWITCHES_S];
	int sw_double[NUM_SWITCHES_D];
	SensorNotifier* sensor_notifier;
  public:
	Track();
	int get_dir(int brnum) const;
	void set_dir(int brnum, sw_posn_t posn);
};

struct Train {
	// identification
	int num, id;

	// raw location (last hit sensor)
	static track_node* DEFAULT_START;
	track_node* node;
	int timestamp;

	// velocity
	Float velocity;
	mrk_step_t step;
	
	// acceleration
	Float acceleration;
	int accel_start;
	int accel_stop;

  public:
	Train(int num=0);
	void reset(track_node* node);
};


// ==================== //
// === Track Server === //
// ==================== //

server(TrackServer,
	// configurations
	static const int WAIT_CAP = 20;
	// message passing
	TrackMessage msg, rp;
	int stid;

	// ================ //
	//  0. Track State  //
	// ================ //

	Track track;
	Train trains[NUM_TRAINS];

	// ====================== //
	//  1. Location Tracking  //
	// ====================== //

	SensorNotifier* sensor_notifier;
	// TimerNotifier* timers[NUM_TRAINS];
	Attributor* attributors[NUM_TRAINS];

	// ================= //
	//  2. Reservations  //
	// ================= //

	// Reserver* reservers[NUM_TRAINS];
	// Reservations reservations;
	

  private:
	// server abstraction contract
	void receive();
	void process();
	void reply(int rtid);
	void reply_char(int rtid);
	void reply_true(int rtid);
	void reply_false(int rtid);

	// helpers
	// void detect_collision(int id);

	// === 1. Location Tracking === //
	void trcall_Sensor();
	void trcall_Timer();
	void trcall_Attribute();

	// === 2. Reservations === //

  public:
  	// config routines
	TrackServer();

	// primitive train/track routines
	void tr(uint32_t train, mrk_step_t step);
	void rv(uint32_t train);
	void sw(uint32_t turnout, sw_posn_t posn);

	// train control: accessor routines
	location_t where(uint32_t train);			// a.k.a. get_location
	Float get_velocity(uint32_t train) const;
	TrackPath& get_trajectory(uint32_t train);

	// train control: procedure routines
	void place(uint32_t train, track_node* start);
	void stop(uint32_t train, location_t location);
	void halt(uint32_t train);
); // TrackServer

constexpr const char* TRACK_SERVER_NAME = "track server";
TrackServer& track_server();
