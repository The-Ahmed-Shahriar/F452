#pragma once

#include <stddef.h>
#include <stdint.h>
#include "core/assert.h"


// ====================== //
// === Message Header === //
// ====================== //

enum class message_t : uint8_t {
	DEFAULT=0,
	TASK_INIT,
	NAME_SERVER,
	RPS_SERVER,
	CLOCK_SERVER,
	IO_SERVER,
	IO_WORKER,
	CAN_SERVER,
	MK_SERVER,
	TERMINAL,
	UI_SERVER,
	TRACK_SERVER,
	COUNT
};

struct message_header_t {	// 4 bytes
	uint8_t type;
	uint8_t length2;
	uint8_t length1;
	uint8_t length0;
  public:
	message_header_t(message_t type, size_t length);
  	size_t get_length() const;
	void set_length(size_t length);
};

constexpr const char* ENTITY_RECEIVER = "Receiver";
constexpr const char* ENTITY_REPLIER = "Replier";


// ======================= //
// === Message Wrapper === //
// ======================= //

template<typename PAYLOAD_T>
struct Message {		// User Message
	message_header_t header;
	PAYLOAD_T        payload;
	
  public:
	Message(message_t type, PAYLOAD_T payload);
	char* marshall();
	static size_t size();
	static PAYLOAD_T unmarshall(message_t expected, char data[], const char* entity);
}; // Message


// ========================== //
// ===== Header Control ===== //
// ========================== //

inline message_header_t::message_header_t(message_t type, size_t length) {
	this->type = static_cast<uint8_t>(type);
	set_length(length);
}

inline size_t message_header_t::get_length() const {
	return ((size_t(length2) << 8) | (size_t(length1) << 4) | (size_t(length0)));
}

inline void message_header_t::set_length(size_t length) {
	length2 = ((length & 0x0F00) >> 8);
	length1 = ((length & 0x00F0) >> 4);
	length0 = (length & 0x000F);
}


// ========================== //
// ===== Implementation ===== //
// ========================== //

template<typename PAYLOAD_T>
Message<PAYLOAD_T>::Message(message_t type, PAYLOAD_T payload)
	: header(type, size()), payload(payload) {}

template<typename PAYLOAD_T>
char* Message<PAYLOAD_T>::marshall() {
	return reinterpret_cast<char*>(this);
}

template<typename PAYLOAD_T>
size_t Message<PAYLOAD_T>::size() {
	return sizeof(Message<PAYLOAD_T>);
}

template<typename PAYLOAD_T>
PAYLOAD_T Message<PAYLOAD_T>::unmarshall(message_t expected, char data[], const char* entity) {
	message_header_t& header = *reinterpret_cast<message_header_t*>(data);
	uint8_t head_type = static_cast<uint8_t>(header.type);
	uint8_t exp_type = static_cast<uint8_t>(expected);
	Assert(head_type == exp_type, "\"message smashing\": %s expected type %d, got type %d", entity, head_type, exp_type);
	Assert(header.get_length() == size(), "");
	return reinterpret_cast<Message<PAYLOAD_T>*>(data)->payload;
}
