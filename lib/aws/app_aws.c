
#include "app_aws.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "esp_log.h"
#include "esp_err.h"
#include "mqtt_client.h"

#include "certs/embedded_certs.h"

static const char *TAG = "APP_AWS";

#define AWS_ENDPOINT \
    "a2s9qould9jo6b-ats.iot.ap-southeast-1.amazonaws.com"

#define AWS_COMMAND_TOPIC "smartfan/command"
#define AWS_STATE_TOPIC   "smartfan/state"

static esp_mqtt_client_handle_t mqtt_client = NULL;
static fan_state_changed_f fan_callback = NULL;

static bool mqtt_started = false;
static bool mqtt_connected = false;


/* Handle AWS MQTT events. */
static void mqtt_event_handler(
    void *handler_args,
    esp_event_base_t base,
    int32_t event_id,
    void *event_data)
{
    esp_mqtt_event_handle_t event =
        (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {

        case MQTT_EVENT_CONNECTED:

            ESP_LOGI(TAG, "Connected to AWS IoT Core");

            mqtt_connected = true;

            esp_mqtt_client_subscribe_single(
                mqtt_client,
                AWS_COMMAND_TOPIC,
                1
            );

            break;


        case MQTT_EVENT_DISCONNECTED:

            ESP_LOGW(TAG, "Disconnected from AWS IoT Core");

            mqtt_connected = false;

            break;


        case MQTT_EVENT_DATA: {

            if (event->topic == NULL || event->data == NULL) {
                break;
            }

            /* Ignore incomplete or fragmented messages. */
            if (event->current_data_offset != 0 ||
                event->total_data_len != event->data_len) {

                ESP_LOGW(TAG, "Fragmented MQTT message ignored");
                break;
            }

            /* Check whether the message uses the command topic. */
            if (event->topic_len != strlen(AWS_COMMAND_TOPIC) ||
                strncmp(
                    event->topic,
                    AWS_COMMAND_TOPIC,
                    event->topic_len
                ) != 0) {

                break;
            }

            char command[8] = {0};

            if (event->data_len <= 0 ||
                event->data_len >= sizeof(command)) {

                ESP_LOGW(TAG, "Invalid command length");
                break;
            }

            memcpy(command, event->data, event->data_len);

            int fan_speed = -1;

            if (strcmp(command, "0") == 0) {
                fan_speed = 0;
            }
            else if (strcmp(command, "33") == 0) {
                fan_speed = 33;
            }
            else if (strcmp(command, "66") == 0) {
                fan_speed = 66;
            }
            else if (strcmp(command, "100") == 0) {
                fan_speed = 100;
            }

            if (fan_speed >= 0 && fan_callback != NULL) {

                ESP_LOGI(
                    TAG,
                    "Received fan command: %d%%",
                    fan_speed
                );

                fan_callback((uint8_t)fan_speed);
            }

            break;
        }


        default:
            break;
    }
}


/* Initialize the AWS MQTT client. */
void appaws_init(fan_state_changed_f callback)
{
    fan_callback = callback;

    esp_mqtt_client_config_t mqtt_config = {
        .broker = {
            .address = {
                .uri = "mqtts://" AWS_ENDPOINT ":8883",
            },
            .verification = {
                .certificate = AWS_ROOT_CA,
            },
        },
        .credentials = {
            .client_id = AWS_THING_NAME,
            .authentication = {
                .certificate = AWS_DEVICE_CERT,
                .key = AWS_DEVICE_KEY,
            },
        },
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_config);

    if (mqtt_client == NULL) {

        ESP_LOGE(TAG, "Failed to initialize MQTT client");
        return;
    }

    ESP_ERROR_CHECK(
        esp_mqtt_client_register_event(
            mqtt_client,
            ESP_EVENT_ANY_ID,
            mqtt_event_handler,
            NULL
        )
    );

    ESP_LOGI(TAG, "AWS MQTT client initialized");
}


/* Called after Wi-Fi connects. */
void appaws_connect(void *arg)
{
    if (mqtt_client == NULL || mqtt_started) {
        return;
    }

    esp_err_t result = esp_mqtt_client_start(mqtt_client);

    if (result == ESP_OK) {

        mqtt_started = true;

        ESP_LOGI(TAG, "Starting AWS MQTT connection");
    }
    else {

        ESP_LOGE(
            TAG,
            "MQTT start failed: %s",
            esp_err_to_name(result)
        );
    }
}


/* Publish the current fan state to AWS. */
void appaws_publish(uint8_t fan_speed)
{
    if (mqtt_client == NULL || !mqtt_connected) {

        ESP_LOGW(TAG, "Cannot publish: MQTT is not connected");
        return;
    }

    char message[8];

    snprintf(
        message,
        sizeof(message),
        "%u",
        (unsigned int)fan_speed
    );

    int message_id = esp_mqtt_client_publish(
        mqtt_client,
        AWS_STATE_TOPIC,
        message,
        0,
        1,
        0
    );

    if (message_id >= 0) {

        ESP_LOGI(
            TAG,
            "Published fan state: %s%%",
            message
        );
    }
    else {

        ESP_LOGE(TAG, "Failed to publish fan state");
    }
}
