#pragma once

#include <lib452.h>

// Forward declaration
struct Command;
class UIServer;

class UITrain;
class UITurnout;
class UISensor;


// ===================== //
// === UI ANSI Chars === //
// ===================== //

// Cursor positions for selective updates
constexpr const char* UI_START_POSN    = "\033[H";
constexpr const char* UI_IDLE_POSN     = "\033[2;50H";
constexpr const char* UI_CLOCK_POSN    = "\033[2;65H";
constexpr const char* UI_TRAIN_POSN    = "\033[8;11H";
constexpr const char* UI_SW_TB_POSN[3] = {
	"\033[13;1H",
	"\033[14;1H",
	"\033[16;1H"
};
constexpr const char* UI_SENS_TB_POSN[NUM_SENS_BNK] = {
	"\033[21;6H",
	"\033[22;6H",
	"\033[23;6H",
	"\033[24;6H",
	"\033[25;6H"
};
constexpr int UI_CMD_STAT_TOP           = 30;
constexpr int UI_CMD_STAT_BOT           = 35;
constexpr const char* UI_CMD_STAT_POSN  = "\033[35;1H";
constexpr const char* UI_CMD_STAT_END   = "\033[36;1H";
constexpr const char* UI_CMD_PMPT_POSN  = "\033[39;5H";
constexpr int UI_DEBUG_TOP          = 44;
constexpr const char* UI_DEBUG_POSN     = "\033[44;1H";

// Special ANSI char constants
constexpr const char* UI_SET_JMP  = "\033[s";
constexpr const char* UI_LNG_JMP  = "\033[u";

constexpr const char* UI_CLR_SCRN = "\033[2J";
constexpr const char* UI_CLR_LINE = "\033[K";
constexpr const char* UI_HIDE_CUR = "\033[?25l";


// ====================== //
// === UI Server Data === //
// ====================== //

enum class uicall_t {
	Data,		// incoming data from courier
	Train,		// train ui worker
	Turnout,	// turnout/swtich ui worker
	Sensor,		// sensor ui worker
};

typedef enum uicall_error_t {
	UICALL_OK     = 0,
	UICALL_NOT_OK = -1,
} uicall_error_t;

// Requisition type (* -> marklin server)
// Vary reply type, client/courier responsible for type matching
struct UIMessage {
	uicall_t id;
	TrackMeta* track;
  public:
	UIMessage(UIMessage&) = default;
	UIMessage(uicall_t id=uicall_t::Data, TrackMeta* track=nullptr);
};


// ================= //
// === UI Server === //
// ================= //

// global instance
constexpr const char UI_SERVER_NAME[] = "ui server";
UIServer& ui_server();

server(UIServer,
	// update logic
	bool train_ready, turnout_ready, sensor_ready;

	// UI workers
	UITrain* worker_train;
	UITurnout* worker_turnout;
	UISensor* worker_sensor;

	// UI courier
	int courier_tid;

	// message passing
	UIMessage msg, rp;
	int stid;
	
  private:
	void receive();
	void process();
	void reply(int rtid);

	void uicall_Data();
	void init();
	friend UIServer& ui_server();

  public:
	UIServer();
	void Data(UIMessage& req);
	void PrintStatus();
	void PrintStatus(const char* cause, const char* color, const char* msg);
	void PrintStatus(const char* cause, const char* color, Command& cmd);
	void DebugLog(int num, const char* msg);
);
