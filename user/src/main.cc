#include <lib452.h>
#include "app/include.h"
#include "control/include.h"


// =================== //
// === Main Driver === //
// =================== //

void main() {
	run_app();
	run_tc();

	// temp
	Delay(200);
	track_server().place(15, track_graph().node("C15"));
	track_server().place(18, track_graph().node("B1"));
	Delay(100);
	track_server().tr(18, mrk_step_t::S10);
}
