
#include "app_aws.h"

#include <stdio.h>
#include <stdlib.h>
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

#define AWS_SHADOW_UPDATE_TOPIC \
    "$aws/things/SmartFan_ESP32/shadow/update"

#define AWS_SHADOW_DELTA_TOPIC \
    "$aws/things/SmartFan_ESP32/shadow/update/delta"

static esp_mqtt_client_handle_t mqtt_client = NULL;
static fan_state_changed_f fan_callback = NULL;

static bool mqtt_started = false;
static bool mqtt_connected = false;

/* Check whether an MQTT topic matches exactly. */
static bool topic_matches(
    const char *received_topic,
    int received_length,
    const char *expected_topic)
{
    size_t expected_length = strlen(expected_topic);

    return received_topic != NULL &&
           received_length == (int)expected_length &&
           strncmp(received_topic, expected_topic,
                   expected_length) == 0;
}

/* Accept only the four supported fan speeds. */
static bool valid_fan_speed(int speed)
{
    return speed == 0 ||
           speed == 33 ||
           speed == 66 ||
           speed == 100;
}

/*
 * Publish both desired and reported fan speed
 * to keep the AWS Thing Shadow synchronized.
 */
static void publish_shadow_state(uint8_t fan_speed)
{
    if (mqtt_client == NULL || !mqtt_connected) {
        ESP_LOGW(TAG, "Cannot update Shadow: MQTT disconnected");
        return;
    }

    char payload[120];

    snprintf(
        payload,
        sizeof(payload),
        "{\"state\":{\"desired\":{\"fanSpeed\":%u},"
        "\"reported\":{\"fanSpeed\":%u}}}",
        (unsigned int)fan_speed,
        (unsigned int)fan_speed
    );

    int message_id = esp_mqtt_client_publish(
        mqtt_client,
        AWS_SHADOW_UPDATE_TOPIC,
        payload,
        0,
        1,
        0
    );

    if (message_id >= 0) {
        ESP_LOGI(
            TAG,
            "Published Shadow desired and reported fanSpeed: %u%%",
            (unsigned int)fan_speed
        );
    } else {
        ESP_LOGE(TAG, "Failed to publish Shadow state");
    }
}

/* Process a fan command received from AWS MQTT. */
static void process_fan_command(
    const char *data,
    int data_length)
{
    if (data == NULL || data_length <= 0 || data_length >= 8) {
        ESP_LOGW(TAG, "Invalid fan command length");
        return;
    }

    char command[8] = {0};

    memcpy(command, data, data_length);

    int fan_speed = -1;

    if (strcmp(command, "0") == 0) {
        fan_speed = 0;
    } else if (strcmp(command, "33") == 0) {
        fan_speed = 33;
    } else if (strcmp(command, "66") == 0) {
        fan_speed = 66;
    } else if (strcmp(command, "100") == 0) {
        fan_speed = 100;
    }

    if (!valid_fan_speed(fan_speed)) {
        ESP_LOGW(TAG, "Unsupported fan command: %s", command);
        return;
    }

    if (fan_callback != NULL) {
        ESP_LOGI(TAG, "Received fan command: %d%%", fan_speed);
        fan_callback((uint8_t)fan_speed);
    }
}

/* Process a fan-speed change received from Shadow delta. */
static void process_shadow_delta(
    const char *data,
    int data_length)
{
    if (data == NULL || data_length <= 0 || data_length >= 256) {
        ESP_LOGW(TAG, "Invalid Shadow delta length");
        return;
    }

    char payload[256] = {0};

    memcpy(payload, data, data_length);

    char *field = strstr(payload, "\"fanSpeed\"");

    if (field == NULL) {
        ESP_LOGW(TAG, "Shadow delta has no fanSpeed field");
        return;
    }

    char *colon = strchr(field, ':');

    if (colon == NULL) {
        ESP_LOGW(TAG, "Invalid Shadow fanSpeed field");
        return;
    }

    char *number = colon + 1;

    while (*number == ' ' || *number == '\t' ||
           *number == '\r' || *number == '\n') {
        number++;
    }

    char *end = NULL;

    long fan_speed = strtol(number, &end, 10);

    if (end == number ||
        (*end != ',' && *end != '}' &&
         *end != ' ' && *end != '\r' &&
         *end != '\n')) {
        ESP_LOGW(TAG, "Invalid Shadow fanSpeed number");
        return;
    }

    if (!valid_fan_speed((int)fan_speed)) {
        ESP_LOGW(
            TAG,
            "Unsupported Shadow fanSpeed: %ld",
            fan_speed
        );
        return;
    }

    ESP_LOGI(
        TAG,
        "Received Shadow fanSpeed: %ld%%",
        fan_speed
    );

    if (fan_callback != NULL) {
        fan_callback((uint8_t)fan_speed);
    }
}

/* MQTT event handler. */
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

            esp_mqtt_client_subscribe_single(
                mqtt_client,
                AWS_SHADOW_DELTA_TOPIC,
                1
            );

            ESP_LOGI(
                TAG,
                "Subscribed to fan command and Shadow delta"
            );

            break;

        case MQTT_EVENT_SUBSCRIBED:

            ESP_LOGI(
                TAG,
                "MQTT subscription confirmed, message ID: %d",
                event->msg_id
            );

            break;

        case MQTT_EVENT_DISCONNECTED:

            ESP_LOGW(TAG, "Disconnected from AWS IoT Core");

            mqtt_connected = false;

            break;

        case MQTT_EVENT_DATA:

            if (event->topic == NULL || event->data == NULL) {
                break;
            }

            /* Ignore incomplete or fragmented MQTT messages. */
            if (event->current_data_offset != 0 ||
                event->total_data_len != event->data_len) {

                ESP_LOGW(TAG, "Fragmented MQTT message ignored");

                break;
            }

            if (topic_matches(
                    event->topic,
                    event->topic_len,
                    AWS_COMMAND_TOPIC)) {

                process_fan_command(
                    event->data,
                    event->data_len
                );

            } else if (topic_matches(
                           event->topic,
                           event->topic_len,
                           AWS_SHADOW_DELTA_TOPIC)) {

                process_shadow_delta(
                    event->data,
                    event->data_len
                );
            }

            break;

        case MQTT_EVENT_ERROR:

            ESP_LOGE(TAG, "MQTT error event");

            if (event->error_handle != NULL) {

                esp_mqtt_error_codes_t *error =
                    event->error_handle;

                ESP_LOGE(
                    TAG,
                    "Error type: %d",
                    error->error_type
                );

                if (error->error_type ==
                    MQTT_ERROR_TYPE_TCP_TRANSPORT) {

                    ESP_LOGE(
                        TAG,
                        "TLS ESP error: 0x%x",
                        (unsigned int)error->esp_tls_last_esp_err
                    );

                    ESP_LOGE(
                        TAG,
                        "TLS stack error: %d",
                        error->esp_tls_stack_err
                    );

                    ESP_LOGE(
                        TAG,
                        "Certificate flags: %d",
                        error->esp_tls_cert_verify_flags
                    );

                    ESP_LOGE(
                        TAG,
                        "Socket errno: %d",
                        error->esp_transport_sock_errno
                    );

                } else if (error->error_type ==
                           MQTT_ERROR_TYPE_CONNECTION_REFUSED) {

                    ESP_LOGE(
                        TAG,
                        "Broker connection return code: %d",
                        error->connect_return_code
                    );
                }
            }

            break;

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

/* Start the AWS MQTT connection. */
void appaws_connect(void *arg)
{
    if (mqtt_client == NULL || mqtt_started) {
        return;
    }

    esp_err_t result = esp_mqtt_client_start(mqtt_client);

    if (result == ESP_OK) {

        mqtt_started = true;

        ESP_LOGI(TAG, "Starting AWS MQTT connection");

    } else {

        ESP_LOGE(
            TAG,
            "MQTT start failed: %s",
            esp_err_to_name(result)
        );
    }
}

/* Publish the fan state to the regular topic and Thing Shadow. */
void appaws_publish(uint8_t fan_speed)
{
    if (!valid_fan_speed(fan_speed)) {
        ESP_LOGW(TAG, "Invalid fan speed for publishing");
        return;
    }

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

    } else {

        ESP_LOGE(TAG, "Failed to publish fan state");
    }

    publish_shadow_state(fan_speed);
}
