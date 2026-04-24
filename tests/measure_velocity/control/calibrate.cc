#include <lib452.h>
#include "app/include.h"
#include "calibrate.h"
#include "rebase.h"


#define CALIBRATE_LOG_ENABLE 1

#ifdef CALIBRATE_LOG_ENABLE
#define LOG(fmt, ...) ui_server().DebugLog(fmt __VA_OPT__(, __VA_ARGS__))
#else
#define LOG(fmt, ...)
#endif



void calibration_loop(mrk_step_t step) {
	int counter = -1;
	int start = Time();
	sens_t curr = {1};
	sens_t next = {2};

	// speed set
	mk_server().tr(TC1_TRAIN, step);
	Delay(1000);

	// setup for csv file formulation
	LOG("ID,Timestamp,SrcSensor,DstSensor,Distance,Interval,Velocity\r\n");

	// grab initial sensor
	curr = mk_server().AwaitSensor();
	start = Time();

	for (;;) {
		// wait for appropriate sensor detection
		next = mk_server().AwaitSensor();
		if (next.state != SENS_ON) { continue; }
		if (!current_cycle->hasNode(next)) {
			LOG("%sExtraneous%s: %s\r\n", C_ITALIC, C_RESET, track_graph().node_name(next));
			continue;
		}

		// control flow
		if (++counter == 0) {
			current_cycle->traverseTo(next);
			curr = next;
			start = Time();
			continue;
		}
		if (counter > MEASURE_CAP) { break; }

		// compute velocity
		int dx = current_cycle->traverseTo(next);
		int dt = Time() - start;
		Float v = {dx, dt}; char buf[Float::STRLEN];

		// log csv row
		LOG(
			"%d,%d,%s,%s,%d,%d,%s\r\n",
			counter, Time(),
			track_graph().node_name(curr),
			track_graph().node_name(next),
			dx, dt, v.toStr(buf)
		);

		// set next time
		curr = next;
		start = Time();
	}

	mk_server().tr(TC1_TRAIN, mrk_step_t::S0);
	mk_server().fn(TC1_TRAIN, 3, mrk_val_t::ON);	// sound the horn :|
	Getc();
	mk_server().fn(TC1_TRAIN, 3, mrk_val_t::OFF);	// un-sound the horn :|
}
