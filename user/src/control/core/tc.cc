#include <lib452.h>
#include "app/uiserver.h"
#include "control/trackserver.h"
#include "control/core/routing.h"
#include "tc.h"


TrainControl* controllers[NUM_TRAINS] = {};
TrainControl::TrainControl() : train(-1), path() {}

void TrainControl::main() {
	// rendezvous with parent for train number and default speed step
	int parent;
	TCConfig config;
	Receive<TCConfig>(&parent, config, message_t::DEFAULT);
	Reply<TrainControl*>(parent, this, message_t::DEFAULT);

	// initialize data
	train = config.train;
	id = TRAIN_ID(train);
	step = config.step;
	src_loc = config.init_loc;

	// reserve initial location
	// sens_t sensor = { track_graph().node_id(src_loc.node)+1 };
	track_server().place(train, src_loc.node);
	
	// start tc loop, continue until told to stop (assume starting stopped)
	while (controllers[id] == this) {
		do {
			// pick random destination
			int dst_id = Time() % RAND_MAX;
			dst_loc = {track_graph().node(dst_id),0};
			src_loc = track_server().where(train);
			
			// check feasiblity of random destination
			djikstras(path, src_loc.node, dst_loc.node);
			if (path.distance() >= MIN_DIST) { break; }
			djikstras(path, src_loc.node->reverse, dst_loc.node);
			if (path.distance() >= MIN_DIST) {
				track_server().rv(train);
				break;
			}
		} while(true);
		ui_server().DebugLog("[%sTC%s] train %d routing to %s", C_L_RED, C_RESET, train, dst_loc.node->name);

		// start the train :)
		if (controllers[id] != this) { break; }
		track_server().tr(train, step);
		Delay(400);	// wait 1 second for speedup
		
		// TODO: + reservations
		track_server().stop(train, dst_loc);
		ui_server().DebugLog("[%sTC%s] train %d REACHED dst %s", C_L_RED, C_RESET, train, dst_loc.node->name);
		Delay(200);	// wait 1 second for speedup
	}
}
