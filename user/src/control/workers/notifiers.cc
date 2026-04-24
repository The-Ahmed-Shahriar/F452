#include "app/marklinserver.h"
#include "notifiers.h"


// =========================== //
// ===== Sensor Notifier ===== //
// =========================== //

SensorNotifier::SensorNotifier() { NameTask("TC: SensorNotifier"); }

void SensorNotifier::main() {
	const int server_tid = MyParentTid();
	TrackMessage msg; char ch;
	sens_t sensor;

	for (;;) {
		sensor = mk_server().AwaitSensor();
		if (sensor.state != SENS_ON) { continue; }
		msg = {sensor, Time()};
		Send<TrackMessage,char>(server_tid, msg, ch, message_t::TRACK_SERVER);
	}
}


// =============================== //
// ===== Timer Notifier Task ===== //
// =============================== //

void TimerNotifier::main() {

}


// ==================================== //
// ===== Timer Notifier Interface ===== //
// ==================================== //

TimerNotifier::TimerNotifier() : is_avail(true), node(nullptr), target(0) {}

bool TimerNotifier::AwaitNode(track_node* node, int target) {
	TrackMessage rp;
}
