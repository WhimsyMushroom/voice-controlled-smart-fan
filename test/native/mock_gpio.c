#include "driver/gpio.h"

static int gpio_levels[64] = {0};

esp_err_t gpio_set_level(gpio_num_t gpio, uint32_t level)
{
    if (gpio < 0 || gpio >= 64) return -1;
    gpio_levels[gpio] = (int)level;
    return ESP_OK;
}

int gpio_get_level(gpio_num_t gpio)
{
    if (gpio < 0 || gpio >= 64) return 1;
    return gpio_levels[gpio];
}

esp_err_t gpio_config(const gpio_config_t *config)
{
    return config != 0 ? ESP_OK : -1;
}

esp_err_t gpio_reset_pin(gpio_num_t gpio)
{
    return (gpio >= 0 && gpio < 64) ? ESP_OK : -1;
}

esp_err_t gpio_set_direction(gpio_num_t gpio, gpio_mode_t mode)
{
    return (gpio >= 0 && gpio < 64) ? ESP_OK : -1;
}

int mock_gpio_get_level(gpio_num_t gpio)
{
    return gpio_get_level(gpio);
}
