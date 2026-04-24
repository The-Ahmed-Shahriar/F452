#pragma once


// include files from include/ (kernel)
#include "containers/buffer.h"
#include "containers/minheap.h"
#include "system/devices/mcp2515.h"
#include "system/devices/timer.h"
#include "system/devices/uart.h"
#include "system/util.h"
#include "config.h"

// from user library
#include "core/task.h"
#include "trains.h"
#include "debug.h"
#include "services.h"
#include "syscalls.h"
#include "types/float.h"
