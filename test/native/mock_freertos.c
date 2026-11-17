#include "freertos/task.h"

TickType_t xTaskGetTickCount(void)
{
    return 0;
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

BaseType_t xTaskCreate(
    TaskFunction_t task,
    const char *name,
    uint32_t stack_size,
    void *parameter,
    unsigned priority,
    void *task_handle
)
{
    (void)task;
    (void)name;
    (void)stack_size;
    (void)parameter;
    (void)priority;
    (void)task_handle;

    return pdPASS;
}
