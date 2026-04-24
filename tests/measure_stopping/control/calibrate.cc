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

task(Waiter,
	bool ready;

	void main() {
		const int server_tid = MyParentTid();
		sens_t sensor;
		int stid, dist = 0;

		for (;;) {
			Send<int,int>(server_tid, dist, dist, message_t::DEFAULT);
			ready = false;
			sensor = mk_server().AwaitSensor();
			ready = true;
			dist = current_cycle->traverseTo(sensor);
		}
	}
  public:
	Waiter() : ready(true) {}
	void Restart() {
		if (!ready) { return; }
		int stid, num;
		Receive<int>(&stid, num, message_t::DEFAULT);
		Reply<int>(stid, num, message_t::DEFAULT);
	}
	int Async() {
		if (!ready) { Delay(300); }
		if (!ready) { return -1; }
		int stid, dist;
		Receive<int>(&stid, dist, message_t::DEFAULT);
		Reply<int>(stid, 0, message_t::DEFAULT);
		return dist;
	}
);


void calibration_loop(uint16_t speed) {
	int counter = 0;
	sens_t next = {2};

	// spawn sensor notifier
	Waiter* waiter = Create<Waiter,2>();

	// speed set
	mk_server().tr(TC1_TRAIN, speed);
	Delay(500);

	// set stopping sensor
	sens_t SENS_STOP;
	if (TRACK == TRACK_D && speed < 13) 		{ SENS_STOP = {BANK_E, 6, SENS_ON}; }
	else if (TRACK == TRACK_D && speed >= 13) 	{ SENS_STOP = {BANK_E, 14, SENS_ON}; }
	else if (TRACK == TRACK_C && speed < 13) 	{ SENS_STOP = {BANK_E, 13, SENS_ON}; }
	else if (TRACK == TRACK_C && speed >= 13) 	{ SENS_STOP = {BANK_E, 5, SENS_ON}; }

	// setup for csv file formulation
	LOG("ID,Timestamp,SensDist,StopDist\r\n");

	for (;;) {
		// wait for appropriate sensor detection
		next = mk_server().AwaitSensor();
		if (speed >= 13 && counter == 2*MEASURE_CAP) { break; }
		if (speed < 13 && counter == MEASURE_CAP) { break; }
		if (next.id != SENS_STOP.id) { continue; }
		if (next.state != SENS_ON) { continue; }
		current_cycle->traverseTo(next);

		// control flow
		if (speed >= 13) {
			if (counter%2 == 0) { counter += 1; continue; }
			if (counter > 2*MEASURE_CAP) { break; }
		} else {
			if (counter > MEASURE_CAP) { break; }
		}

		// track next few sensors for distance after stopping
		mk_server().tr(TC1_TRAIN, 0);
		int dist, total = 0;
		waiter->Restart();
		while ((dist = waiter->Async()) >= 0) { total += dist; }

		// log csv row
		counter += 1;
		int id = (speed >= 13) ? counter/2 : counter;
		LOG("%d,%d,%d,", id, Time(), total);

		// input stopping distance manually
		char ch; int ch_count = 0;
		for (;;) {
			ch = Getc();
			if (is_nl(ch)) { LOG("\r\n"); break; }
			if (ch == '\b' && ch_count == 0) { continue; }
			if (ch == '\b') {
				LOG("\b%s", UI_CLR_LINE);
				ch_count -= 1;
				continue;
			}
			LOG("%c", ch);
			ch_count += 1;
		}
		
		// set next time
		mk_server().tr(TC1_TRAIN, speed);
		Delay(500);
	}

	mk_server().tr(TC1_TRAIN, 0);
	mk_server().fn(TC1_TRAIN, 3, mrk_val_t::ON);	// sound the horn :|
	Getc();
	mk_server().fn(TC1_TRAIN, 3, mrk_val_t::OFF);	// un-sound the horn :|
}
