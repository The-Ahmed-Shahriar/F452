#include <lib452.h>
#include "app/include.h"
#include "control/core/routing.h"
#include "control/workers/attributor.h"
#include "control/workers/notifiers.h"
#include "trackserver.h"

#define LOG(fmt, color, ...) ui_server().DebugLog(fmt, color, C_RESET __VA_OPT__(, __VA_ARGS__))


// ====================================== //
// ===== Track Server Communication ===== //
// ====================================== //

void location_t::reverse() {
	if (node == nullptr) { return; }
	if (offset <= 0) {
		offset = -offset;
		node = node->reverse;
	} else {
		track_edge* forward = &node->edge[DIR_AHEAD];
		offset = forward->dist - offset;
		node = forward->dest->reverse;
	}
}

TrackMessage::TrackMessage() 										: id(trcall_t::None), 		tid(MyTid()) {}
TrackMessage::TrackMessage(sens_t sensor, int time) 				: id(trcall_t::Sensor), 	tid(MyTid()), node(track_graph().node(sensor)), time(time) {}
TrackMessage::TrackMessage(int train, track_node* node, int time) 	: id(trcall_t::Attribute), 	tid(MyTid()), node(node), train(train), time(time) {}

bool TrackMessage::operator<=(TrackMessage& other) const { return time <= other.time; }

TrackServer& track_server() {
	static TrackServer* ts = Create<TrackServer,SERVER_PRIO>();
	return *ts;
}


// ================================ //
// ===== Track Data Structure ===== //
// ================================ //

Track::Track() : sw_single{}, sw_double{} {
	for (int i = 0; i < NUM_SWITCHES_S; ++i) { sw_single[i] = DIR_CURVED; }
	sw_single[9] = sw_single[12] = sw_single[15] = sw_single[16] = DIR_STRAIGHT;
	sw_double[0] = sw_double[2] = DIR_CURVED;
	sw_double[1] = sw_double[3] = DIR_STRAIGHT;
}

int Track::get_dir(int brnum) const {
	if (brnum >= 1 && brnum <= 18) { return sw_single[brnum-1]; }
	if (brnum >= SW_0_0 && brnum <= SW_1_1) { return sw_double[brnum-SW_0_0]; }
	return -1;
}
void Track::set_dir(int brnum, sw_posn_t posn) {
	int dir = (posn == sw_posn_t::SW_CURVED);
	if (brnum >= 1 && brnum <= 18) { sw_single[brnum-1] = dir; }
	if (brnum >= SW_0_0 && brnum <= SW_1_1) { sw_double[brnum-SW_0_0] = dir; }
}


// ================================ //
// ===== Train Data Structure ===== //
// ================================ //

track_node* Train::DEFAULT_START =
	(TRACK == TRACK_C) ? track_graph().node("EN7")
	: track_graph().node("EN5");

Train::Train(int num)
	: num(num), id(TRAIN_ID(num)),
	  node(DEFAULT_START), timestamp(0),
	  velocity(0), step(mrk_step_t::S0),
	  acceleration(0), accel_start(0), accel_stop(0)
{}

void Train::reset(track_node* node) {
	Assert(node != nullptr, "Assigning to non-existent node");
	this->node = node;
	timestamp = Time();

	velocity = {0};
	step = mrk_step_t::S0;

	acceleration = {0};
	accel_start = timestamp;
	accel_stop = timestamp;
}


// =================================== //
// ===== Track Server Components ===== //
// =================================== //

void TrackServer::receive() {
	Receive<TrackMessage>(&stid, msg, message_t::TRACK_SERVER);
}
void TrackServer::process() {
	// Dispatch update
	switch (msg.id) {
		case trcall_t::Sensor: 		trcall_Sensor(); break;
		case trcall_t::Attribute: 	trcall_Attribute(); break;
		// case trcall_t::Reserve:		trcall_Reserve(); break;
		// case trcall_t::Release:		trcall_Release(); break;
		default: break;		// ignore
	}
}
void TrackServer::reply(int rtid) {
	Reply<TrackMessage>(rtid, rp, message_t::TRACK_SERVER);
}
void TrackServer::reply_char(int rtid) {
	Reply<char>(rtid, '0', message_t::TRACK_SERVER);
}
void TrackServer::reply_true(int rtid) {
	Reply<bool>(rtid, true, message_t::TRACK_SERVER);
}
void TrackServer::reply_false(int rtid) {
	Reply<bool>(rtid, false, message_t::TRACK_SERVER);
}


// ============================ //
// ===== Track Server API ===== //
// ============================ //

void TrackServer::trcall_Sensor() {
	// duplicate sensor notifications somehow every time - ignore second notification
	static int dup_counter = 0;
	static track_node* last_node = nullptr;

	dup_counter += 1;
	track_node* sens_node = msg.node;
	Assert(sens_node->type == NODE_SENSOR, "non-sensor detected as a sensor node");
	if (last_node == sens_node && dup_counter == 1) { reply_char(stid); return; }

	dup_counter = 0;
	last_node = sens_node;
	
	// prep for sensor attribution
	int dist;
	int min_id = -1;
	int min_dist = INT32_MAX;
	
	// attribute to a single train via the attributors
	for (int i = 0; i < NUM_TRAINS; ++i) {
		// fetch train attribution objects
		Train& obj = trains[i];
		TrackPath& trajectory = attributors[i]->get_trajectory();
		
		// detect whether train already stumped node by timer first
		if (trajectory.begin() == sens_node) {
			min_id = i;
			min_dist = -1;
			break;
		}

		// verify if train is still expecting the sensor
		if (obj.velocity <= Float(0)) { continue; }
		if (!trajectory.contains(sens_node)) { continue; }

		// iterate trajectory to find matching node
		dist = 0;
		for (int j = 0; j < trajectory.size(); ++j) {
			dist += trajectory[j]->dist;
			track_node* node = trajectory[j]->dest;

			// ignore non-matching nodes and non-minimal distances
			if (node->type != NODE_SENSOR) { continue; }
			if (node != sens_node) { continue; }

			// update closest train identification
			if (dist >= min_dist) { continue; }
			min_id = i;
			min_dist = dist;
		}
	}

	// wakeup rendezvous of closest train attribution, if any, then the sensor notifier
	if (min_id >= 0) {
		int train = trains[min_id].num;
		rp = {train, sens_node, msg.time};
		reply(attributors[min_id]->Tid());
		LOG("\t[%sSensor%s] attributing train %d to %s", C_GREEN, train, sens_node->name);

		// REVIEW: collision detection
		for (int i = 0; i < NUM_TRAINS; ++i) {
			if (i == min_id) { continue; }
			if (attributors[min_id]->colliding(attributors[i])) {
				halt(train); break;
			}
		}

	} else {
		LOG("\t[%sSensor%s] extraneous: %s", C_L_PURPLE, sens_node->name);
	}
	reply_char(stid);
}

void TrackServer::trcall_Attribute() {
	// validate train identification
	int id = TRAIN_ID(msg.train);
	if (id == NUM_TRAINS) { return; }

	// don't wake attributor back up unless still moving
	TrackPath& trajectory = attributors[id]->get_trajectory();
	if (trains[id].velocity <= Float(0) && trajectory.size() == 0) { return; }	
}


// =================================================== //
// ===== Track Server Interface: Config Routines ===== //
// =================================================== //

TrackServer::TrackServer() : Super(TRACK_SERVER_NAME), msg(), rp(), stid(-1), track(), trains{} {
	NameTask("TrackServer");

	// pre-register all trains with same starting location
	for (int i = 0; i < NUM_TRAINS; ++i) { trains[i] = Train(TRAINS[i]); }

	// === 1. location tracking === //
	sensor_notifier = Create<SensorNotifier,SERVER_PRIO-1>();
	for (int i = 0; i < NUM_TRAINS; ++i) {
		attributors[i] = Create<Attributor,SERVER_PRIO>();
		// handshake 1: track object reference
		receive(); rp = {&track}; reply(stid);
		// handshake 2: train object reference
		receive(); rp = {&trains[i]}; reply(stid);
		// handshake 3: initial halt
		receive();
	}
}


// ========================================================== //
// ===== Track Server Interface: Track/Train Primitives ===== //
// ========================================================== //

void TrackServer::tr(uint32_t train, mrk_step_t step) {
	// validate train identification
	int id = TRAIN_ID(train);
	if (id == NUM_TRAINS) { return; }

	// mark velocity and step settings before the halt
	Train& obj = trains[id];
	Float v_initial = obj.velocity;
	mrk_step_t og_step = obj.step;
	location_t loc;

	// execute train command, update velocity
	mk_server().tr(train, step);

	// update location tracking states if we want to stop
	attributors[id]->change_step(step);
	loc = attributors[id]->where();
	int time = trains[id].timestamp;
	LOG("[%sstep%s] (@%d) starting from {%s, %d}", C_L_BLUE, time, loc.node->name, loc.offset);

	// don't execute extra steps if stopping
	// TODO: replace with timer passive removal
	if (step != mrk_step_t::S0) { return; }
	
	// Float decelration = static_acceleration(train, og_step, mrk_step_t::S0);
	Float stoptime = Float(static_stopdist(train, og_step)+TRAIN_LENGTH) / v_initial;
	// Float stopcompute = -v_initial / decelration;
	// int delay = ((ewma(stoptime, stopcompute, 2) * 99) / 100).toInt();	// average
	int delay = stoptime.toInt();

	int start = Time();
	Delay(delay);
	int stop = Time();

	// cooperate with attributor and reset it trajectory
	// attributors[id]->get_trajectory().reset();
	loc = attributors[id]->where();
	LOG("[%shalt%s] (t: %d -> %d) location: {%s, %d}", C_L_RED, start, stop, loc.node->name, loc.offset);
}

void TrackServer::rv(uint32_t train) {
	// validate train identification
	int id = TRAIN_ID(train);
	if (id == NUM_TRAINS) { return; }

	// stop the train
	mrk_step_t og_step = trains[id].step;
	halt(train);
	location_t loc = where(train);

	// flip direction
	mk_server().dir(train, mrk_dir_t::FLIP);
	loc.reverse();
	LOG("[%s  rv  %s] reversed node; restarting from {%s, %d}", C_YELLOW, loc.node->name, loc.offset);

	// restart the train
	tr(train, og_step);
}

void TrackServer::sw(uint32_t turnout, sw_posn_t posn) {
	// execute turnout command
	mk_server().sw(turnout, posn);
	track.set_dir(turnout, posn);

	// update trajectories of each train with that branch
	int node_id = 80 + 2*((turnout >= SW_0_0 && turnout <= SW_1_1) ? 18+turnout-SW_0_0 : turnout-1);
	track_node* branch = track_graph().node(node_id);
	for (int i = 0; i < NUM_TRAINS; ++i) { attributors[i]->change_switch(branch); }
}


// =========================================== //
// ===== Train Control Accessor Routines ===== //
// =========================================== //

location_t TrackServer::where(uint32_t train) {
	// validate train identification
	int id = TRAIN_ID(train);
	if (id == NUM_TRAINS) { return {}; }
	return attributors[id]->where();
}

Float TrackServer::get_velocity(uint32_t train) const {
	// validate train identification
	int id = TRAIN_ID(train);
	if (id == NUM_TRAINS) { return {0}; }
	return trains[id].velocity;
}

TrackPath& TrackServer::get_trajectory(uint32_t train) {
	// validate train identification
	static TrackPath garbage;
	int id = TRAIN_ID(train);
	if (id == NUM_TRAINS) { return garbage; }
	return attributors[id]->get_trajectory();
}


// ============================================ //
// ===== Train Control Procedure Routines ===== //
// ============================================ //

void TrackServer::place(uint32_t train, track_node* start) {
	// ignore trains we don't have
	int id = TRAIN_ID(train);
	if (id == NUM_TRAINS) { return; }

	// set the train location if its not moving
	if (trains[id].velocity > Float(0)) { return; }
	attributors[id]->reset(start);
}

void TrackServer::halt(uint32_t train) {
	// validate train identification
	int id = TRAIN_ID(train);
	if (id == NUM_TRAINS) { return; }

	// stop the train
	tr(train, mrk_step_t::S0);
}

void TrackServer::stop(uint32_t train, location_t dst_loc) {
	// identify locomotive locationing
	location_t src_loc = where(train);
	track_node* src = src_loc.node;
	track_node* dst = dst_loc.node;
	int id = TRAIN_ID(train);
	
	// run checks
	if (src == nullptr) { return; }
	if (dst == nullptr) { return; }
	
	// compute shortest path (without reversing)
	TrackPath route;
	djikstras(route, src, dst);
	LOG(
		"[%sstop%s] routing(%d) %s ==> %s", C_CYAN, route.distance(),
		track_graph().node_name(src), track_graph().node_name(dst)
	);
	
	// set track conditions
	switch_path(route);
	
	// compute stopping distance
	int stopdist = static_stopdist(train, trains[id].step) + TRAIN_LENGTH;
	stopdist += src_loc.offset + dst_loc.offset;	// account for offsets
	
	// stop when appropriate
	Float dx = {route.distance()-stopdist};
	Float dt = (dx / trains[id].velocity);
	Delay(dt.toInt());
	halt(train);
}
