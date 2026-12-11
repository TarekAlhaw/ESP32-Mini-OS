#include "os_core.h"
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_system.h"

static const char *TAG = "OS_CORE";

typedef struct {
    bool in_use;
    uint32_t id;
    char name[OS_TASK_NAME_MAX];
    uint8_t priority;
    TaskHandle_t handle;
} internal_task_entry_t;

static internal_task_entry_t s_tasks[OS_MAX_TASKS];
static SemaphoreHandle_t s_core_mutex = NULL;
static uint32_t s_next_task_id = 1;

// تهيئة الـ Mutex تلقائياً عند أول استدعاء
static void ensure_initialized(void) {
    if (s_core_mutex == NULL) {
        s_core_mutex = xSemaphoreCreateMutex();
        memset(s_tasks, 0, sizeof(s_tasks));
    }
}

// تحويل حالة FreeRTOS إلى حالة Mini OS
static os_task_state_t map_freertos_state(eTaskState state) {
    switch (state) {
        case eRunning:   return OS_TASK_RUNNING;
        case eReady:     return OS_TASK_READY;
        case eBlocked:   return OS_TASK_BLOCKED;
        case eSuspended: return OS_TASK_SUSPENDED;
        case eDeleted:   return OS_TASK_DELETED;
        default:         return OS_TASK_UNKNOWN;
    }
}

// دالة Demo Task عامة تحاكي عمل المهام (blink, worker, etc.)
static void demo_task_runner(void *pvParameters) {
    const char *task_name = (const char *)pvParameters;
    uint32_t tick = 0;

    while (1) {
        tick++;
        ESP_LOGD(TAG, "[Task: %s] running cycle %lu", task_name, tick);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

os_status_t os_create_task(const char *name, uint8_t priority, uint32_t *created_id) {
    ensure_initialized();

    if (name == NULL || strlen(name) == 0 || strlen(name) >= OS_TASK_NAME_MAX || created_id == NULL) {
        return OS_ERR_INVALID_ARG;
    }

    // التحقق من نطاق الأولويات المسموح في FreeRTOS
    if (priority >= configMAX_PRIORITIES) {
        return OS_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_core_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return OS_ERR_INTERNAL;
    }

    // البحث عن مكان فارغ في الجدول
    int slot = -1;
    for (int i = 0; i < OS_MAX_TASKS; i++) {
        if (!s_tasks[i].in_use) {
            slot = i;
            break;
        }
    }

    if (slot == -1) {
        xSemaphoreGive(s_core_mutex);
        return OS_ERR_LIMIT_REACHED;
    }

    // تجهيز بيانات المهمة
    uint32_t new_id = s_next_task_id++;
    strncpy(s_tasks[slot].name, name, OS_TASK_NAME_MAX - 1);
    s_tasks[slot].name[OS_TASK_NAME_MAX - 1] = '\0';
    s_tasks[slot].id = new_id;
    s_tasks[slot].priority = priority;
    s_tasks[slot].in_use = true;

    BaseType_t res = xTaskCreate(
        demo_task_runner,
        s_tasks[slot].name,
        2048,
        (void *)s_tasks[slot].name,
        priority,
        &s_tasks[slot].handle
    );

    if (res != pdPASS) {
        s_tasks[slot].in_use = false;
        xSemaphoreGive(s_core_mutex);
        return OS_ERR_NO_MEMORY;
    }

    *created_id = new_id;
    xSemaphoreGive(s_core_mutex);
    ESP_LOGI(TAG, "Created task '%s' (ID: %lu, Priority: %u)", s_tasks[slot].name, new_id, priority);
    return OS_OK;
}

os_status_t os_delete_task(uint32_t id) {
    ensure_initialized();

    if (xSemaphoreTake(s_core_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return OS_ERR_INTERNAL;
    }

    for (int i = 0; i < OS_MAX_TASKS; i++) {
        if (s_tasks[i].in_use && s_tasks[i].id == id) {
            TaskHandle_t h = s_tasks[i].handle;
            s_tasks[i].in_use = false;
            s_tasks[i].handle = NULL;
            xSemaphoreGive(s_core_mutex);

            vTaskDelete(h);
            ESP_LOGI(TAG, "Deleted task ID: %lu", id);
            return OS_OK;
        }
    }

    xSemaphoreGive(s_core_mutex);
    return OS_ERR_NOT_FOUND;
}

os_status_t os_suspend_task(uint32_t id) {
    ensure_initialized();

    if (xSemaphoreTake(s_core_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return OS_ERR_INTERNAL;
    }

    for (int i = 0; i < OS_MAX_TASKS; i++) {
        if (s_tasks[i].in_use && s_tasks[i].id == id) {
            vTaskSuspend(s_tasks[i].handle);
            xSemaphoreGive(s_core_mutex);
            ESP_LOGI(TAG, "Suspended task ID: %lu", id);
            return OS_OK;
        }
    }

    xSemaphoreGive(s_core_mutex);
    return OS_ERR_NOT_FOUND;
}

os_status_t os_resume_task(uint32_t id) {
    ensure_initialized();

    if (xSemaphoreTake(s_core_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return OS_ERR_INTERNAL;
    }

    for (int i = 0; i < OS_MAX_TASKS; i++) {
        if (s_tasks[i].in_use && s_tasks[i].id == id) {
            vTaskResume(s_tasks[i].handle);
            xSemaphoreGive(s_core_mutex);
            ESP_LOGI(TAG, "Resumed task ID: %lu", id);
            return OS_OK;
        }
    }

    xSemaphoreGive(s_core_mutex);
    return OS_ERR_NOT_FOUND;
}

os_status_t os_set_priority(uint32_t id, uint8_t priority) {
    ensure_initialized();

    if (priority >= configMAX_PRIORITIES) {
        return OS_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_core_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return OS_ERR_INTERNAL;
    }

    for (int i = 0; i < OS_MAX_TASKS; i++) {
        if (s_tasks[i].in_use && s_tasks[i].id == id) {
            vTaskPrioritySet(s_tasks[i].handle, priority);
            s_tasks[i].priority = priority;
            xSemaphoreGive(s_core_mutex);
            ESP_LOGI(TAG, "Updated task ID %lu priority to %u", id, priority);
            return OS_OK;
        }
    }

    xSemaphoreGive(s_core_mutex);
    return OS_ERR_NOT_FOUND;
}

os_status_t os_get_tasks(os_task_info_t *items, uint8_t capacity, uint8_t *count) {
    ensure_initialized();

    if (items == NULL || count == NULL) {
        return OS_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_core_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return OS_ERR_INTERNAL;
    }

    uint8_t found = 0;
    for (int i = 0; i < OS_MAX_TASKS && found < capacity; i++) {
        if (s_tasks[i].in_use) {
            items[found].id = s_tasks[i].id;
            strncpy(items[found].name, s_tasks[i].name, OS_TASK_NAME_MAX);
            items[found].priority = (uint8_t)uxTaskPriorityGet(s_tasks[i].handle);
            items[found].state = map_freertos_state(eTaskGetState(s_tasks[i].handle));
            found++;
        }
    }

    *count = found;
    xSemaphoreGive(s_core_mutex);
    return OS_OK;
}

os_status_t os_get_system_info(os_system_info_t *info) {
    ensure_initialized();

    if (info == NULL) {
        return OS_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_core_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return OS_ERR_INTERNAL;
    }

    uint8_t active_count = 0;
    for (int i = 0; i < OS_MAX_TASKS; i++) {
        if (s_tasks[i].in_use) {
            active_count++;
        }
    }

    xSemaphoreGive(s_core_mutex);

    info->uptime_seconds = (uint32_t)(esp_timer_get_time() / 1000000ULL);
    info->free_heap_bytes = esp_get_free_heap_size();
    info->minimum_free_heap_bytes = esp_get_minimum_free_heap_size();
    info->task_count = active_count;

    return OS_OK;
}