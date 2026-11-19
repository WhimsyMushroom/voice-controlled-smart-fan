#ifndef FAN_LOGIC_H
#define FAN_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

bool appfan_speed_is_valid(uint8_t speed);
uint8_t appfan_relay_mask(uint8_t speed);

#endif
