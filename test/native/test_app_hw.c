#include <assert.h>
#include <stdio.h>

#include "app_hw.h"
#include "driver/gpio.h"

static void check_relays(int relay1, int relay2, int relay3)
{
    assert(mock_gpio_get_level(APP_RELAY1) == relay1);
    assert(mock_gpio_get_level(APP_RELAY2) == relay2);
    assert(mock_gpio_get_level(APP_RELAY3) == relay3);
}

int main(void)
{
    apphw_set_state(0);
    assert(apphw_get_state() == 0);
    check_relays(0, 0, 0);
    printf("PASS: Fan OFF\n");

    apphw_set_state(33);
    assert(apphw_get_state() == 33);
    check_relays(1, 0, 0);
    printf("PASS: Fan LOW (33%%)\n");

    apphw_set_state(66);
    assert(apphw_get_state() == 66);
    check_relays(0, 1, 0);
    printf("PASS: Fan MEDIUM (66%%)\n");

    apphw_set_state(100);
    assert(apphw_get_state() == 100);
    check_relays(0, 0, 1);
    printf("PASS: Fan HIGH (100%%)\n");

    apphw_set_state(50);
    assert(apphw_get_state() == 100);
    check_relays(0, 0, 1);
    printf("PASS: Invalid speed rejected\n");

    printf("\nAll hardware logic tests passed!\n");
    return 0;
}
