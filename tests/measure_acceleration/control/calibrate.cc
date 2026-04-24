#include <lib452.h>
#include "trains/train_data.h"
#include "app/include.h"
#include "calibrate.h"
#include "rebase.h"


#define CALIBRATE_LOG_ENABLE 1

#ifdef CALIBRATE_LOG_ENABLE
#define LOG(fmt, ...) ui_server().DebugLog(fmt __VA_OPT__(, __VA_ARGS__))
#else
#define LOG(fmt, ...)
#endif


#if __TRACK == TRACK_C
	static const sens_t SENS_START = {BANK_B, 1, SENS_ON};
	static const sens_t SENS_STOP  = {BANK_D, 14, SENS_ON};
	static const sens_t SENS_RESET = {BANK_E, 6, SENS_ON};
	static const sens_t SENS_QUIT  = {BANK_E, 9, SENS_ON};
#elif __TRACK == TRACK_D
	static const sens_t SENS_START = {BANK_D, 4, SENS_ON};
	static const sens_t SENS_STOP  = {BANK_B, 6, SENS_ON};
	static const sens_t SENS_RESET = {BANK_C, 10, SENS_ON};
	static const sens_t SENS_QUIT  = {BANK_A, 4, SENS_ON};
#endif


void calibration_loop(uint16_t speed1, uint16_t speed2) {
	int counter = 0;
	int start = Time();
	sens_t curr = {1};
	sens_t next = {2};

	// fetch offline average velocity measurements
	const Float& v1 = VELOCITIES[TRAIN_ID(TC1_TRAIN)][SPEED_ID(speed1)];
	const Float& v2 = VELOCITIES[TRAIN_ID(TC1_TRAIN)][SPEED_ID(speed2)];
	Float va = (v1 + v2) / 2;
	Float dv = v2 - v1;
	Float dv_squared = dv * dv;

	// float string buffer management
	char v1buf[Float::STRLEN]; v1.toStr(v1buf);
	char v2buf[Float::STRLEN]; v2.toStr(v2buf);
	char vabuf[Float::STRLEN]; va.toStr(vabuf);
	char vbuf[Float::STRLEN];
	char abuf[Float::STRLEN];

	// speed set
	mk_server().tr(TC1_TRAIN, speed1);
	Delay(500);

	// setup for csv file formulation
	LOG("ID,Timestamp,Speed1,Speed2,Velocity1,Velocity2,AvgVelocity,Distance,Interval,Velocity,Acceleration\r\n");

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
		if (next.id == SENS_START.id) {
			if (counter >= MEASURE_CAP) { break; }
			mk_server().tr(TC1_TRAIN, speed2);
			current_cycle->traverseTo(next);
			curr = next;
			start = Time();
			continue;
		} else if (next.id == SENS_RESET.id) {
			mk_server().tr(TC1_TRAIN, speed1);
			continue;
		} else if (next.id != SENS_STOP.id) {
			continue;
		}

		// compute velocity
		int dx = current_cycle->traverseTo(next);
		int dt = Time() - start;
		Float v = {dx, dt};

		// compute acceleration
		Float a;
		// scenario 1: speedup done between sensors
		if (v > va) { a = dv_squared / ((v2*dt - dx) * 2); }
		// scenario 2: speedup done after this sensor
		else { a = (v - v1) * 2 / dt; }
		
		// log csv row
		LOG(
			"%d,%d,%d,%d,%s,%s,%s,%d,%d,%s,%s\r\n",
			++counter, Time(), speed1, speed2,
			v1buf, v2buf, vabuf,
			dx, dt, v.toStr(vbuf), a.toStr(abuf, 6)
		);

		// set next time
		curr = next;
		start = Time();
	}

	// epilogue
	mk_server().tr(TC1_TRAIN, 6);
	while (mk_server().AwaitSensor().id != SENS_QUIT.id) { Delay(50); }
	Delay(50);
	mk_server().tr(TC1_TRAIN, 0);
	mk_server().fn(TC1_TRAIN, 3, mrk_val_t::ON);	// sound the horn :|
	Getc();
	mk_server().fn(TC1_TRAIN, 3, mrk_val_t::OFF);	// un-sound the horn :|
}
