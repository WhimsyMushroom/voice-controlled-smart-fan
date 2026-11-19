#include <assert.h>
#include <stdio.h>
#include <stdint.h>

#include "fan_logic.h"

static void test_off(void)
{
    assert(appfan_speed_is_valid(0));
    assert(appfan_relay_mask(0) == 0x00);
    printf("PASS: OFF selects no relays\n");
}

static void test_low(void)
{
    assert(appfan_speed_is_valid(33));
    assert(appfan_relay_mask(33) == 0x01);
    printf("PASS: LOW selects relay 1\n");
}

static void test_medium(void)
{
    assert(appfan_speed_is_valid(66));
    assert(appfan_relay_mask(66) == 0x02);
    printf("PASS: MEDIUM selects relay 2\n");
}

static void test_high(void)
{
    assert(appfan_speed_is_valid(100));
    assert(appfan_relay_mask(100) == 0x04);
    printf("PASS: HIGH selects relay 3\n");
}

static void test_invalid_values(void)
{
    const uint8_t invalid_values[] = {
        1, 10, 25, 34, 50, 67, 75, 99, 101, 255
    };

    for (size_t i = 0;
         i < sizeof(invalid_values) / sizeof(invalid_values[0]);
         i++) {

        assert(!appfan_speed_is_valid(invalid_values[i]));
        assert(appfan_relay_mask(invalid_values[i]) == 0x00);
    }

    printf("PASS: Invalid fan speeds are rejected\n");
}

int main(void)
{
    printf("\nSMART FAN NATIVE UNIT TESTS\n\n");

    test_off();
    test_low();
    test_medium();
    test_high();
    test_invalid_values();

    printf("\nALL TESTS PASSED\n");

    return 0;
}
