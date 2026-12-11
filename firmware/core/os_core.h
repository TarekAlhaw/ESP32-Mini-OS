// os_core.h
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define OS_TASK_NAME_MAX 16
#define OS_MAX_TASKS 12

typedef enum {
    OS_OK = 0,
    OS_ERR_INVALID_ARG,
    OS_ERR_NOT_FOUND,
    OS_ERR_NO_MEMORY,
    OS_ERR_LIMIT_REACHED,
    OS_ERR_INTERNAL
} os_status_t;

typedef enum {
    OS_TASK_RUNNING,
    OS_TASK_READY,
    OS_TASK_BLOCKED,
    OS_TASK_SUSPENDED,
    OS_TASK_DELETED,
    OS_TASK_UNKNOWN
} os_task_state_t;

typedef struct {
    uint32_t id;
    char name[OS_TASK_NAME_MAX];
    uint8_t priority;
    os_task_state_t state;
} os_task_info_t;

typedef struct {
    uint32_t uptime_seconds;
    uint32_t free_heap_bytes;
    uint32_t minimum_free_heap_bytes;
    uint8_t task_count;
} os_system_info_t;

os_status_t os_create_task(
    const char *name, uint8_t priority, uint32_t *created_id
);
os_status_t os_delete_task(uint32_t id);
os_status_t os_suspend_task(uint32_t id);
os_status_t os_resume_task(uint32_t id);
os_status_t os_set_priority(uint32_t id, uint8_t priority);

os_status_t os_get_tasks(
    os_task_info_t *items, uint8_t capacity, uint8_t *count
);
os_status_t os_get_system_info(os_system_info_t *info);