#include <stdint.h>

#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "app_hw.h"
#include "app_wifi.h"
#include "app_aws.h"

#define FAN_EVENT_QUEUE_LENGTH 8
#define CONTROL_TASK_STACK_SIZE 3072
#define CONTROL_TASK_PRIORITY 5

static const char *TAG = "SMART_FAN";

static QueueHandle_t fan_event_queue = NULL;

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

/*
 * Receives fan-state requests from the hardware
 * button callback or AWS callback and places them
 * into the FreeRTOS queue.
 */
static void fan_state_changed(uint8_t speed)
{
    if (fan_event_queue == NULL) {
        ESP_LOGE(TAG, "Fan event queue is not initialized");
        return;
    }

    if (speed != 0 && speed != 33 &&
        speed != 66 && speed != 100) {
        ESP_LOGW(TAG, "Invalid fan state rejected: %u", speed);
        return;
    }

    if (xQueueSend(fan_event_queue, &speed, 0) != pdPASS) {
        ESP_LOGW(TAG, "Fan event queue is full. Request dropped.");
    }
}

/*
 * Dedicated FreeRTOS task for processing fan-state events.
 */
static void fan_control_task(void *parameter)
{
    uint8_t requested_speed = 0;

    (void)parameter;

    while (1) {
        if (xQueueReceive(
                fan_event_queue,
                &requested_speed,
                portMAX_DELAY
            ) == pdPASS) {

            /* Apply the requested relay state. */
            apphw_set_state(requested_speed);

            /* Publish the state to AWS IoT Core. */
            appaws_publish(requested_speed);

            ESP_LOGI(
                TAG,
                "Fan state processed: %s (%u%%)",
                fan_speed_label(requested_speed),
                requested_speed
            );
        }
    }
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
    ESP_LOGI(TAG, "Starting FreeRTOS Voice-Controlled Smart Fan");

    /* Create the FreeRTOS event queue. */
    fan_event_queue = xQueueCreate(
        FAN_EVENT_QUEUE_LENGTH,
        sizeof(uint8_t)
    );

    if (fan_event_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create fan event queue");
        return;
    }

    /* Create the fan-control task. */
    BaseType_t task_result = xTaskCreate(
        fan_control_task,
        "fan_control",
        CONTROL_TASK_STACK_SIZE,
        NULL,
        CONTROL_TASK_PRIORITY,
        NULL
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create fan control task");

        vQueueDelete(fan_event_queue);
        fan_event_queue = NULL;

        return;
    }

    /* Initialize AWS and hardware callbacks. */
    appaws_init(fan_state_changed);
    apphw_init(fan_state_changed);

    /* Initialize Wi-Fi. */
    connect_wifi_params_t wifi_params = {
        .on_connected = wifi_connected,
        .on_failed = wifi_failed
    };

    appwifi_connect(wifi_params);
}
