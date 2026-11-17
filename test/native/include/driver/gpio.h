#ifndef MOCK_GPIO_H
#define MOCK_GPIO_H

#include <stdint.h>

typedef int gpio_num_t;
typedef int esp_err_t;

typedef enum {
    GPIO_MODE_INPUT,
    GPIO_MODE_OUTPUT
} gpio_mode_t;

typedef enum {
    GPIO_PULLUP_DISABLE,
    GPIO_PULLUP_ENABLE
} gpio_pullup_t;

typedef enum {
    GPIO_PULLDOWN_DISABLE,
    GPIO_PULLDOWN_ENABLE
} gpio_pulldown_t;

typedef enum {
    GPIO_INTR_DISABLE
} gpio_int_type_t;

typedef struct {
    uint64_t pin_bit_mask;
    gpio_mode_t mode;
    gpio_pullup_t pull_up_en;
    gpio_pulldown_t pull_down_en;
    gpio_int_type_t intr_type;
} gpio_config_t;

#define ESP_OK 0

esp_err_t gpio_set_level(gpio_num_t gpio, uint32_t level);
int gpio_get_level(gpio_num_t gpio);
esp_err_t gpio_config(const gpio_config_t *config);
esp_err_t gpio_reset_pin(gpio_num_t gpio);
esp_err_t gpio_set_direction(gpio_num_t gpio, gpio_mode_t mode);

int mock_gpio_get_level(gpio_num_t gpio);

#endif

