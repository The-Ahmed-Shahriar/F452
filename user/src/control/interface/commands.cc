#include "app/include.h"
#include "control/core/tc.h"
#include "control/interface/commands.h"
#include "control/trackserver.h"


// COMMAND:
// reset
CommandReturn handle_reset(CommandRegistration&, Command& cmd) {
	ui_server().PrintStatus("dispatching", C_ITALIC, cmd);
	mk_server().ResetTrack();
	return {};
}

// COMMAND:
// where <train number>
CommandReturn handle_where(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;
	uint32_t train;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// log where
	location_t loc = track_server().where(train);
	ui_server().DebugLog("train %d at %s offset %d mm", train, loc.node->name, loc.offset);
	return {};
}

// COMMAND:
// place <train number> <node name (uppercase)>
CommandReturn handle_place(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;
	uint32_t train; int dst_id;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	dst_id = track_graph().node_id(cmd.argv[2]);
	if (dst_id < 0) { return {cmd_stat_t::WARN_DOMAIN, MSG_WARN_NODE_NAME}; }

	// dispatch place
	track_server().place(train, track_graph().node(dst_id));
	return {};
}

// COMMAND:
// stop <train number> <node name (uppercase)>
CommandReturn handle_stop(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;
	uint32_t train; int dst_id;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	dst_id = track_graph().node_id(cmd.argv[2]);
	if (dst_id < 0) { return {cmd_stat_t::WARN_DOMAIN, MSG_WARN_NODE_NAME}; }

	// dispatch stop
	ui_server().PrintStatus("dispatching", C_ITALIC, cmd);
	track_server().stop(train, {track_graph().node(dst_id), 0});
	return {};
}


// COMMAND:
// tc2 <train number> <node name (uppercase)>
CommandReturn handle_tc2(CommandRegistration& creg, Command& cmd) {
	// set required variables
	int ret;
	uint32_t train; int src_id;

	// parse first arg
	ret = parse_uint(cmd.argv[1], 10, &train);
	if (ret < 0) { return {cmd_stat_t::WARN_TYPE, creg.usage}; }

	// parse second arg
	src_id = track_graph().node_id(cmd.argv[2]);
	if (src_id < 0) { return {cmd_stat_t::WARN_DOMAIN, MSG_WARN_NODE_NAME}; }

	// spawn train control task
	ui_server().PrintStatus("dispatching", C_ITALIC, cmd);
	int id = TRAIN_ID(train);
	TCConfig config = {train, static_cast<mrk_step_t>(SPEED), {track_graph().node(src_id), 0}};
	controllers[id] = Create<TrainControl,2>();
	Send<TCConfig,TrainControl*>(controllers[id]->Tid(), config, controllers[id], message_t::DEFAULT);
	return {};
}

// COMMAND:
// f452
CommandReturn handle_f452(CommandRegistration&, Command&) {
	static const int ROW = 3;
	static const int COL = 85;
	PosnPrintf(ROW+0, COL, "%s        █████████████       ███    ██████████  ████████   %s", C_L_RED, C_RESET);
	PosnPrintf(ROW+1, COL, "%s       ███ █████████    ██████    ███                ███  %s", C_L_RED, C_RESET);
	PosnPrintf(ROW+2, COL, "%s      ███ ██          ██  ███    ███                  ███ %s", C_L_RED, C_RESET);
	PosnPrintf(ROW+3, COL, "%s     ███ ██         ██   ███    ███                 ███   %s", C_L_RED, C_RESET);
	PosnPrintf(ROW+4, COL, "%s    ███ ████████  ████████████   ████████      ███████    %s", C_L_RED, C_RESET);
	PosnPrintf(ROW+5, COL, "%s   ███ ██              ███             ███   ███          %s", C_L_RED, C_RESET);
	PosnPrintf(ROW+6, COL, "%s  ███ ██              ███             ███   ███           %s", C_L_RED, C_RESET);
	PosnPrintf(ROW+7, COL, "%s ███ ██              ███       ███████       █████████    %s", C_L_RED, C_RESET);
	return {};
}
