#include "app/uiserver.h"
#include "attributor.h"


// ====================================== //
// ===== Attributor Main Controller ===== //
// ====================================== //

void Attributor::main() {
	int dx=0;
	int dt=0;
	track_edge* edge;

	// main controlling loop
	for (;;) {
		// fetch reference location
		edge = next_edge(obj->node);
		Assert(
			edge != nullptr,
			"attributor senses imminent collision with potential exit node: %s",
			(obj->node) ? obj->node->name : ""
		);

		// await for reaching the next target node
		msg = {obj->num, edge->dest, 0};
		rendezvous();

		// handle sensor triggers
		if (trajectory.contains(rp.node)) {
			dx = 0;
			while (trajectory.size() > 0) {
				edge = trajectory.pop();
				dx += edge->dist;
				if (rp.node == edge->dest) { break; }
			}
		}

		// // ignore accidental rendezvous responses
		// } else if (trajectory.size() > 0) { continue; }

		// mandatory state update
		if (obj->step != mrk_step_t::S0) { refill_trajectory(); }
		dt = rp.time - obj->timestamp;
		cached_sensor = obj->node;
		obj->node = rp.node;
		obj->timestamp = rp.time;

		// override cached data for recomputation
		cached_loc = {rp.node,0};
		cached_time = rp.time;

		// avoid online calib if differentials invalidated
		if (dt <= 0 || dx <= 0) { continue; }
		counter += 1;

		// online calibration of running velocity
		if (counter < SKIP_CALIB) { continue; }
		obj->velocity = ewma(obj->velocity, Float(dx,dt), 3);
	}
}

void Attributor::rendezvous() {
	Send<TrackMessage,TrackMessage>(server_tid, msg, rp, message_t::TRACK_SERVER);
}

void Attributor::refill_trajectory() {
	// compute padded stopping distance
	int stopdist = compute_stopdist();
	if (obj->step == mrk_step_t::S0) { return; }
	if (trajectory.distance() > stopdist) { return; }

	// discern latest node in trajectory, starting from current train location
	track_edge* edge;
	track_node* node = obj->node;
	if (trajectory.size() > 0) { node = trajectory.end(); }

	// keep refilling trajectory
	while (trajectory.distance() <= stopdist) {
		edge = next_edge(node);
		if (edge == nullptr) { break; }
		trajectory.push(edge);
		node = edge->dest;
	}
}

track_edge* Attributor::next_edge(track_node* node) const {
	if (node == nullptr) { return nullptr; }
	if (node->type == NODE_EXIT) { return nullptr; }
	if (node->type == NODE_BRANCH) { return &node->edge[track->get_dir(node->num)]; }
	else { return &node->edge[DIR_AHEAD]; }
}


// ============================================= //
// ===== Attributor Kinematics Computation ===== //
// ============================================= //

int Attributor::compute_stopdist() {
	static const int PAD = TRAIN_LENGTH;
	return PAD + 3*static_stopdist(obj->num, obj->step)/2;	// 1.5x overhead + one train length
}

int Attributor::compute_stoptime(int dist) {
	int now = Time();
	if (dist <= 0) { return now; }
	if (obj->velocity <= Float(0)) { return now; }
	return now + (Float(dist) / obj->velocity).toInt();
}


// ======================================= //
// ===== Attributor Access Interface ===== //
// ======================================= //

Attributor::Attributor() : server_tid(MyParentTid()), counter(0), cached_sensor{}, cached_loc{}, cached_time{} {
	// fetch track object reference
	msg.id = trcall_t::Initialize;
	rendezvous();
	track = static_cast<Track*>(rp.info_struct);
	Assert(track != nullptr, "attributor initialization failed (invalid %s%strack%s ref)");

	// fetch train object reference
	msg.id = trcall_t::Initialize;
	rendezvous();
	obj = static_cast<Train*>(rp.info_struct);
	Assert(obj != nullptr, "attributor initialization failed (invalid %s%strain%s ref)");

	// initialize cached locations
	cached_loc = {obj->node,0};
	cached_time = Time();

	// name the attributor task
	char name[] = "TC: Attributor __";
	name[15] = '0' + ((obj->num / 10) % 10);
	name[16] = '0' + (obj->num % 10);
	NameTask(name);
}

location_t Attributor::where() {
	// used cached location if train is not moving (and has stopped moving)
	if (obj->step == mrk_step_t::S0 && cached_time > obj->accel_stop) { return cached_loc; }
	
	// otherwise, compute location
	location_t loc = cached_loc;
	int t0 = cached_time;
	int now = Time();

	// model: three time slices - (i) pre-acceleration, (ii) acceleration, (iii) post-acceleration
	// given: t0 <= now
	// given: now >= obj->timestamp
	// given: pre-acceleration already accounted for by change_step()

	// (ii) acceleration time slice
	if (t0 <= obj->accel_stop) {
		int dt = min(now, obj->accel_stop) - t0;
		loc.offset += (obj->velocity * dt).toInt();					// (final) velocity term
		loc.offset -= ((obj->acceleration * dt * dt) >> 1).toInt();	// acceleration term
	}
	
	// (iii) post-acceleration time slice
	if (now > obj->accel_stop) {
		int dt = now - max(t0, obj->accel_stop);
		if (dt > 0) { loc.offset += (obj->velocity * dt).toInt(); }	// (constant) velocity term
	}

	// simplify location to minimum path inclusive edge
	track_edge* edge = next_edge(loc.node);
	while (edge != nullptr && edge->dist <= loc.offset) {
		loc.node = edge->dest;
		loc.offset -= edge->dist;
		edge = next_edge(loc.node);
	}

	// cache the computed location and timestamp
	cached_loc = loc;
	cached_time = now;
	return loc;
}

TrackPath& Attributor::get_trajectory() {
	return trajectory;
}


// ========================================= //
// ===== Attributor Control Procedures ===== //
// ========================================= //

void Attributor::reset(track_node* start) {
	obj->reset(start);
	cached_loc = {start,0};
	cached_time = Time();
	trajectory.reset();
}

void Attributor::change_step(mrk_step_t step) {
	// stamp initial velocity measurements
	mrk_step_t og_step = obj->step;
	Float v1 = obj->velocity;
	Float v2 = static_velocity(obj->num, step);

	// update cached location and timestamp before updating
	// higher order kinematics states
	location_t loc = where();
	ui_server().DebugLog("%s: loc = {%s, %d}", __func__, ((loc.node == nullptr) ? "__" : loc.node->name), loc.offset);

	// update velocity kinematics states
	obj->step = step;
	obj->velocity = v2;
	counter = 0;

	// atune acceleration to new step always, for tracking via `where()`
	obj->acceleration = static_acceleration(obj->num, og_step, step);
	obj->accel_start = Time();
	Float dt = (v2 - v1) / obj->acceleration;
	obj->accel_stop = obj->accel_start + dt.toInt();

	// wakeup train's workers if starting from rest
	if (og_step == mrk_step_t::S0 && step != mrk_step_t::S0) {
		// trajectory.reset();	// for safe measure
		TrackMessage starter = {obj->num, obj->node, Time()};
		Reply<TrackMessage>(Tid(), starter, message_t::TRACK_SERVER);

	// cutoff train's last edge
	} else if (step == mrk_step_t::S0) {
		trajectory.rawbuffer().pop_front();
	}
}

void Attributor::change_switch(track_node* branch) {
	if (branch == nullptr || branch->type != NODE_BRANCH) { return; }
	if (!trajectory.contains(branch)) { return; }
	trajectory.reset();
	refill_trajectory();
}

bool Attributor::colliding(Attributor* other) {
	// "I will be colliding with if other train's location is in my trajectory"
	if (trajectory.contains(other->obj->node)) { return true; }
	if (trajectory.contains(other->where().node)) { return true; }

	// "OR I will be colliding with if any of other train's trajectory src nodes are in my trajectory"
	for (int i = 0; i < other->trajectory.size(); ++i) {
		if (trajectory.contains(other->trajectory[i]->src)) { return true; }
		if (trajectory.contains(other->cached_sensor)) { return true; }
	}
	return false;
}






	// train attributed - update that train's trajectory and kinematics states
	// if (min_id >= 0) {
	// 	Train& obj = trains[min_id];
	// 	track_edge* edge;
	// 	int dx = 0;
	// 	int dt = obj.last_time;

	// 	// update train location to sensor
	// 	obj.counter += 1;
	// 	obj.last_time = msg.data;
	// 	int offset = (obj.velocity * (Time()-msg.data)).toInt();
	// 	obj.location = {sens_node, offset};

	// 	// update trajectory
	// 	while (obj.trajectory.size() > 0) {
	// 		edge = obj.trajectory.pop();
	// 		dx += edge->dist;
	// 		if (edge->dest == sens_node) { break; }
	// 	}
	// 	refill_trajectory(obj);

	// 	static const int SKIP_CALIB = 3;
	// 	if (obj.counter >= SKIP_CALIB) {
	// 		dt = obj.last_time - dt;
	// 		obj.velocity = ewma(obj.velocity, {dx,dt}, 3);
	// 	}
	// }
	
	// reply(stid);

// void TrackServer::refill_trajectory(Train& obj) {
// 	if (obj.route.size() == 0) {
// 		track_node* node = obj.location.node;
// 		track_edge* edge;
// 		const int N = obj.trajectory.size();

// 		for (int i = 0; i < Train::NUM_EDGES-N; ++i) {
// 			if (node->type == NODE_EXIT) { break; }
// 			if (node->type == NODE_BRANCH) { edge = &node->edge[track.get_dir(node->num)]; }
// 			else { edge = &node->edge[DIR_AHEAD]; }

// 			// LOG("\t[%srefill%s] edge[%d] %s -> %s", C_BLUE, Train::NUM_EDGES+i, edge->src->name, edge->dest->name);

// 			obj.trajectory.push(edge);
// 			node = edge->dest;
			
// 			// REVIEW: detect node overlap with other trains' trajectories
// 			for (int i = 0; i < NUM_TRAINS; ++i) {
// 				if (obj.id == i) { continue; }
// 				if (trains[i].trajectory.contains(obj.trajectory.end())) {
// 					halt(obj.num); return;
// 				}
// 			}
// 		}

// 	} else {
// 		track_edge* edge;
// 		const int N = obj.trajectory.size();

// 		for (int i = 0; i < Train::NUM_EDGES-N; ++i) {
// 			if (obj.routeidx == obj.route.size()) { halt(obj.num); return; }
// 			edge = obj.route[obj.routeidx++];
// 			switch_edge(edge);
// 			obj.trajectory.push(edge);
			
// 			// REVIEW: detect node overlap with other trains' trajectories
// 			for (int i = 0; i < NUM_TRAINS; ++i) {
// 				if (obj.id == i) { continue; }
// 				if (trains[i].trajectory.contains(obj.trajectory.end())) {
// 					halt(obj.num); return;
// 				}
// 			}
// 		}
// 	}
// }


