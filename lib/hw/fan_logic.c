#include "fan_logic.h"

bool appfan_speed_is_valid(uint8_t speed)
{
    return speed == 0 ||
           speed == 33 ||
           speed == 66 ||
           speed == 100;
}

uint8_t appfan_relay_mask(uint8_t speed)
{
    switch (speed) {
        case 0:
            return 0x00;

        case 33:
            return 0x01;

        case 66:
            return 0x02;

        case 100:
            return 0x04;

        default:
            return 0x00;
    }
}
