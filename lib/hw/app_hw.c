
#include "app_hw.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"
#include <stddef.h>

#define TAG "APP_HW"

static const char *fan_speed_label(uint8_t speed)
{
    switch (speed) {
        case 0:   return "OFF";
        case 33:  return "LOW";
        case 66:  return "MEDIUM";
        case 100: return "HIGH";
        default:  return "UNKNOWN";
    }
}

#define BUTTON_COUNT 4
#define RELAY_COUNT 3

#define RELAY_ON_LEVEL  1
#define RELAY_OFF_LEVEL 0

#define BUTTON_DEBOUNCE_MS 50

/* Button-to-speed mapping */
static const btn_map_t button_map[BUTTON_COUNT] = {
    {APP_BTN0, -1, 0},
    {APP_BTN1, APP_RELAY1, 33},
    {APP_BTN2, APP_RELAY2, 66},
    {APP_BTN3, APP_RELAY3, 100}
};

/* Relay GPIO pins */
static const gpio_num_t relay_pins[RELAY_COUNT] = {
    APP_RELAY1,
    APP_RELAY2,
    APP_RELAY3
};

static uint8_t fan_state = 0;
static appbtn_fan_changed_f state_callback = NULL;


/* Set fan speed */
void apphw_set_state(uint8_t val)
{
    if (val != 0 && val != 33 &&
        val != 66 && val != 100) {

        ESP_LOGW(TAG, "Invalid fan state: %u", val);
        return;
    }

    /* Turn off all relays first */
    for (int i = 0; i < RELAY_COUNT; i++) {
        gpio_set_level(relay_pins[i], RELAY_OFF_LEVEL);
    }

    /* Activate the selected relay */
    if (val == 33) {
        gpio_set_level(APP_RELAY1, RELAY_ON_LEVEL);
    }
    else if (val == 66) {
        gpio_set_level(APP_RELAY2, RELAY_ON_LEVEL);
    }
    else if (val == 100) {
        gpio_set_level(APP_RELAY3, RELAY_ON_LEVEL);
    }

    fan_state = val;

    ESP_LOGI(TAG, "Fan state: %s", fan_speed_label(val));
}


/* Get current fan speed */
uint8_t apphw_get_state(void)
{
    return fan_state;
}


/* Monitor physical buttons with debounce */
static void button_task(void *param)
{
    int last_read[BUTTON_COUNT];
    int stable_state[BUTTON_COUNT];

    TickType_t last_change[BUTTON_COUNT];

    TickType_t now = xTaskGetTickCount();

    /* Read initial button states */
    for (int i = 0; i < BUTTON_COUNT; i++) {

        last_read[i] =
            gpio_get_level(button_map[i].btn_pin);

        stable_state[i] = last_read[i];

        last_change[i] = now;

        ESP_LOGI(
            TAG,
            "Initial GPIO %d level: %d",
            button_map[i].btn_pin,
            last_read[i]
        );
    }

    while (1) {

        now = xTaskGetTickCount();

        for (int i = 0; i < BUTTON_COUNT; i++) {

            int reading =
                gpio_get_level(button_map[i].btn_pin);

            /* Detect a change in the raw reading */
            if (reading != last_read[i]) {

                last_read[i] = reading;
                last_change[i] = now;
            }

            /* Confirm the reading after debounce period */
            if ((now - last_change[i]) >=
                    pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS) &&
                stable_state[i] != last_read[i]) {

                stable_state[i] = last_read[i];

                ESP_LOGI(
                    TAG,
                    "GPIO %d stable level: %d",
                    button_map[i].btn_pin,
                    stable_state[i]
                );

                /* Buttons are active-low */
                if (stable_state[i] == 0) {

                    if (state_callback != NULL) {
                        state_callback(button_map[i].val);
                    }
                    else {
                        apphw_set_state(button_map[i].val);
                    }

                    ESP_LOGI(
                        TAG,
                        "Button pressed: %s",
                        fan_speed_label(button_map[i].val)
                    );
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


/* Initialize GPIO pins */
void apphw_init(appbtn_fan_changed_f callback)
{
    state_callback = callback;

    /* Configure button inputs */
    gpio_config_t button_config = {
        .pin_bit_mask =
            (1ULL << APP_BTN0) |
            (1ULL << APP_BTN1) |
            (1ULL << APP_BTN2) |
            (1ULL << APP_BTN3),

        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&button_config));

    /* Configure relay outputs */
    gpio_config_t relay_config = {
        .pin_bit_mask =
            (1ULL << APP_RELAY1) |
            (1ULL << APP_RELAY2) |
            (1ULL << APP_RELAY3),

        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&relay_config));

    /* Initialize relays to OFF */
    apphw_set_state(0);

    /* Configure logic converter enable pin */
    ESP_ERROR_CHECK(gpio_reset_pin(APP_OE));
    ESP_ERROR_CHECK(
        gpio_set_direction(APP_OE, GPIO_MODE_OUTPUT)
    );
    ESP_ERROR_CHECK(gpio_set_level(APP_OE, 1));

    /* Start button monitoring task */
    BaseType_t task_result = xTaskCreate(
        button_task,
        "button_task",
        2048,
        NULL,
        5,
        NULL
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create button task");
        return;
    }

    ESP_LOGI(TAG, "Hardware initialized");
}

