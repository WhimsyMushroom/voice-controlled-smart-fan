#include <stdint.h>

#include "esp_log.h"
#include "app_hw.h"
#include "app_wifi.h"
#include "app_aws.h"

static const char *TAG = "SMART_FAN";

static void fan_state_changed(uint8_t speed)
{
    apphw_set_state(speed);
    appaws_publish(speed);

    ESP_LOGI(TAG, "Fan speed changed to %u%%",
             (unsigned int)speed);
}

static void wifi_connected(void)
{
    ESP_LOGI(TAG, "Wi-Fi connected. Starting AWS MQTT...");
    appaws_connect(NULL);
}

static void wifi_failed(void)
{
    ESP_LOGW(TAG, "Wi-Fi disconnected.");
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting Voice-Controlled Smart Fan");

    appaws_init(fan_state_changed);

    apphw_init(fan_state_changed);

    connect_wifi_params_t wifi_params = {
        .on_connected = wifi_connected,
        .on_failed = wifi_failed
    };

    appwifi_connect(wifi_params);
}