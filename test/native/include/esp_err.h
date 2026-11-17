#ifndef MOCK_ESP_ERR_H
#define MOCK_ESP_ERR_H

#include "driver/gpio.h"

#define ESP_ERROR_CHECK(expression) \
    do {                             \
        esp_err_t result = (expression); \
        if (result != ESP_OK) return;    \
    } while (0)

#endif
