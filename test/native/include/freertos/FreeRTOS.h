#ifndef MOCK_FREERTOS_H
#define MOCK_FREERTOS_H

#include <stdint.h>

typedef uint32_t TickType_t;
typedef int BaseType_t;

#define pdPASS 1
#define pdMS_TO_TICKS(ms) (ms)

#endif
