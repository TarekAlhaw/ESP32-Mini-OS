#include "cli.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__has_include)
#  if __has_include("../core/os_core.h")
#    include "../core/os_core.h"
#    define CLI_USE_REAL_CORE 1
#  elif __has_include("os_core.h")
#    include "os_core.h"
#    define CLI_USE_REAL_CORE 1
#  endif
#endif

#ifndef CLI_USE_REAL_CORE
#define CLI_USE_REAL_CORE 0
#endif

#ifndef OS_TASK_NAME_MAX
#define OS_TASK_NAME_MAX 16
#endif

#ifndef OS_MAX_TASKS
#define OS_MAX_TASKS 12
#endif

#define CLI_PRIO_MIN 1U
#define CLI_PRIO_MAX 10U

#if !CLI_USE_REAL_CORE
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

static os_task_info_t s_fallback_tasks[OS_MAX_TASKS] = {
    {1, "blink", 2, OS_TASK_RUNNING},
    {2, "sensor", 3, OS_TASK_BLOCKED}
};
static uint8_t s_fallback_count = 2;
static uint32_t s_fallback_next_id = 3;

static int fallback_find_idx(uint32_t id) {
    for (uint8_t i = 0; i < s_fallback_count; ++i) {
        if (s_fallback_tasks[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

static os_status_t os_create_task(const char *name, uint8_t priority, uint32_t *created_id) {
    if (!name || name[0] == '\0' || strlen(name) >= OS_TASK_NAME_MAX) {
        return OS_ERR_INVALID_ARG;
    }
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        return OS_ERR_INVALID_ARG;
    }
    if (s_fallback_count >= (uint8_t)OS_MAX_TASKS) {
        return OS_ERR_LIMIT_REACHED;
    }
    os_task_info_t *t = &s_fallback_tasks[s_fallback_count++];
    t->id = s_fallback_next_id++;
    strncpy(t->name, name, OS_TASK_NAME_MAX - 1);
    t->name[OS_TASK_NAME_MAX - 1] = '\0';
    t->priority = priority;
    t->state = OS_TASK_READY;
    if (created_id) {
        *created_id = t->id;
    }
    return OS_OK;
}

static os_status_t os_delete_task(uint32_t id) {
    int idx = fallback_find_idx(id);
    if (idx < 0) {
        return OS_ERR_NOT_FOUND;
    }
    for (uint8_t i = (uint8_t)idx; (uint8_t)(i + 1) < s_fallback_count; ++i) {
        s_fallback_tasks[i] = s_fallback_tasks[i + 1];
    }
    s_fallback_count--;
    return OS_OK;
}

static os_status_t os_suspend_task(uint32_t id) {
    int idx = fallback_find_idx(id);
    if (idx < 0) {
        return OS_ERR_NOT_FOUND;
    }
    s_fallback_tasks[idx].state = OS_TASK_SUSPENDED;
    return OS_OK;
}

static os_status_t os_resume_task(uint32_t id) {
    int idx = fallback_find_idx(id);
    if (idx < 0) {
        return OS_ERR_NOT_FOUND;
    }
    s_fallback_tasks[idx].state = OS_TASK_READY;
    return OS_OK;
}

static os_status_t os_set_priority(uint32_t id, uint8_t priority) {
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        return OS_ERR_INVALID_ARG;
    }
    int idx = fallback_find_idx(id);
    if (idx < 0) {
        return OS_ERR_NOT_FOUND;
    }
    s_fallback_tasks[idx].priority = priority;
    return OS_OK;
}

static os_status_t os_get_tasks(os_task_info_t *items, uint8_t capacity, uint8_t *count) {
    if (!items || !count || capacity == 0) {
        return OS_ERR_INVALID_ARG;
    }
    uint8_t n = (s_fallback_count < capacity) ? s_fallback_count : capacity;
    for (uint8_t i = 0; i < n; ++i) {
        items[i] = s_fallback_tasks[i];
    }
    *count = n;
    return OS_OK;
}

static os_status_t os_get_system_info(os_system_info_t *info) {
    if (!info) {
        return OS_ERR_INVALID_ARG;
    }
    info->uptime_seconds = 120U;
    info->free_heap_bytes = 180000U;
    info->minimum_free_heap_bytes = 150000U;
    info->task_count = s_fallback_count;
    return OS_OK;
}
#endif /* !CLI_USE_REAL_CORE */

static const char *task_state_to_str(os_task_state_t state) {
    switch (state) {
        case OS_TASK_RUNNING:   return "RUNNING";
        case OS_TASK_READY:     return "READY";
        case OS_TASK_BLOCKED:   return "BLOCKED";
        case OS_TASK_SUSPENDED: return "SUSPENDED";
        case OS_TASK_DELETED:   return "DELETED";
        default:                return "UNKNOWN";
    }
}

static int is_valid_task_name(const char *name) {
    if (!name || name[0] == '\0' || strlen(name) >= OS_TASK_NAME_MAX) {
        return 0;
    }
    if (!(isalpha((unsigned char)name[0]) || name[0] == '_')) {
        return 0;
    }
    for (const char *p = name + 1; *p != '\0'; ++p) {
        if (!(isalnum((unsigned char)*p) || *p == '_')) {
            return 0;
        }
    }
    return 1;
}

static int parse_uint32(const char *str, uint32_t *out_val) {
    if (!str || *str == '\0' || !out_val) {
        return 0;
    }
    for (const char *p = str; *p != '\0'; ++p) {
        if (!isdigit((unsigned char)*p)) {
            return 0;
        }
    }
    char *endptr = NULL;
    unsigned long val = strtoul(str, &endptr, 10);
    if (*endptr != '\0') {
        return 0;
    }
    *out_val = (uint32_t)val;
    return 1;
}

static void print_help(void) {
    printf("\nAvailable CLI Commands:\n");
    printf("  help                    Show this help message\n");
    printf("  create <name> <prio>    Create task (prio 1..10, e.g. create counter 4)\n");
    printf("  delete <id>             Delete a task by ID (e.g. delete 3)\n");
    printf("  ps                      List user-managed tasks (max %d)\n", OS_MAX_TASKS);
    printf("  suspend <id>            Suspend a task by ID (e.g. suspend 3)\n");
    printf("  resume <id>             Resume a task by ID (e.g. resume 3)\n");
    printf("  priority <id> <prio>    Change task priority 1..10 (e.g. priority 3 6)\n");
    printf("  mem                     Show free heap memory info\n");
    printf("  info                    Show system info (uptime, heap, tasks)\n\n");
}

static void cmd_create(const char *name, uint32_t priority) {
    if (!is_valid_task_name(name) || priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        printf("Error [400]: Invalid name or priority (must be %u..%u).\n",
               (unsigned int)CLI_PRIO_MIN, (unsigned int)CLI_PRIO_MAX);
        return;
    }
    uint32_t created_id = 0;
    os_status_t st = os_create_task(name, (uint8_t)priority, &created_id);
    if (st == OS_OK) {
        printf("OK [201]: Created task '%s' (ID=%lu, priority=%lu)\n",
               name, (unsigned long)created_id, (unsigned long)priority);
    } else if (st == OS_ERR_LIMIT_REACHED || st == OS_ERR_NO_MEMORY) {
        printf("Error [409]: Maximum task limit (%d) reached or out of memory.\n", OS_MAX_TASKS);
    } else if (st == OS_ERR_INVALID_ARG) {
        printf("Error [400]: Invalid task argument.\n");
    } else {
        printf("Error [500]: Failed to create task.\n");
    }
}

static void cmd_delete(uint32_t id) {
    os_status_t st = os_delete_task(id);
    if (st == OS_OK) {
        printf("OK [200]: Deleted task ID=%lu\n", (unsigned long)id);
    } else if (st == OS_ERR_NOT_FOUND) {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    } else {
        printf("Error [500]: Failed to delete task ID=%lu.\n", (unsigned long)id);
    }
}

static void cmd_ps(void) {
    os_task_info_t tasks[OS_MAX_TASKS];
    uint8_t count = 0;
    os_status_t st = os_get_tasks(tasks, (uint8_t)OS_MAX_TASKS, &count);
    if (st != OS_OK) {
        printf("Error [500]: Failed to retrieve task list.\n");
        return;
    }
    printf("\nID   | Name             | Priority | State\n");
    printf("-----+------------------+----------+----------\n");
    for (uint8_t i = 0; i < count; ++i) {
        printf("%-4lu | %-16s | %-8u | %s\n",
               (unsigned long)tasks[i].id,
               tasks[i].name,
               (unsigned int)tasks[i].priority,
               task_state_to_str(tasks[i].state));
    }
    printf("\n");
}

static void cmd_suspend(uint32_t id) {
    os_status_t st = os_suspend_task(id);
    if (st == OS_OK) {
        printf("OK [200]: Suspended task ID=%lu\n", (unsigned long)id);
    } else if (st == OS_ERR_NOT_FOUND) {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    } else {
        printf("Error [500]: Failed to suspend task ID=%lu.\n", (unsigned long)id);
    }
}

static void cmd_resume(uint32_t id) {
    os_status_t st = os_resume_task(id);
    if (st == OS_OK) {
        printf("OK [200]: Resumed task ID=%lu\n", (unsigned long)id);
    } else if (st == OS_ERR_NOT_FOUND) {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    } else {
        printf("Error [500]: Failed to resume task ID=%lu.\n", (unsigned long)id);
    }
}

static void cmd_priority(uint32_t id, uint32_t priority) {
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        printf("Error [400]: Priority must be between %u and %u.\n",
               (unsigned int)CLI_PRIO_MIN, (unsigned int)CLI_PRIO_MAX);
        return;
    }
    os_status_t st = os_set_priority(id, (uint8_t)priority);
    if (st == OS_OK) {
        printf("OK [200]: Updated task ID=%lu priority to %lu\n",
               (unsigned long)id, (unsigned long)priority);
    } else if (st == OS_ERR_NOT_FOUND) {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    } else if (st == OS_ERR_INVALID_ARG) {
        printf("Error [400]: Invalid priority argument.\n");
    } else {
        printf("Error [500]: Failed to update priority.\n");
    }
}

static void cmd_mem(void) {
    os_system_info_t info;
    if (os_get_system_info(&info) != OS_OK) {
        printf("Error [500]: Failed to read memory info.\n");
        return;
    }
    printf("Free Heap: %lu bytes | Min Free Heap: %lu bytes\n",
           (unsigned long)info.free_heap_bytes,
           (unsigned long)info.minimum_free_heap_bytes);
}

static void cmd_info(void) {
    os_system_info_t info;
    if (os_get_system_info(&info) != OS_OK) {
        printf("Error [500]: Failed to read system info.\n");
        return;
    }
    printf("Uptime: %lus | Free Heap: %lu bytes | Min Heap: %lu bytes | Tasks: %u/%d\n",
           (unsigned long)info.uptime_seconds,
           (unsigned long)info.free_heap_bytes,
           (unsigned long)info.minimum_free_heap_bytes,
           (unsigned int)info.task_count,
           OS_MAX_TASKS);
}

void cli_init(void) {
    printf("\n=== ESP32 Mini OS CLI Ready ===\n");
    printf("Type 'help' to list available commands.\n");
}

void cli_process_line(const char *line) {
    if (!line) {
        return;
    }

    if (strlen(line) >= CLI_MAX_LINE_LEN) {
        printf("Error [400]: Command line too long (max %d chars).\n", CLI_MAX_LINE_LEN - 1);
        return;
    }

    char buffer[CLI_MAX_LINE_LEN];
    strcpy(buffer, line);

    size_t len = strlen(buffer);
    while (len > 0 && (buffer[len - 1] == '\r' || buffer[len - 1] == '\n' ||
                       isspace((unsigned char)buffer[len - 1]))) {
        buffer[--len] = '\0';
    }

    char *start = buffer;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }

    if (*start == '\0') {
        return;
    }

    char *argv[CLI_MAX_ARGS] = {0};
    int argc = 0;

    char *token = strtok(start, " \t");
    while (token != NULL) {
        if (argc >= CLI_MAX_ARGS) {
            printf("Error [400]: Too many arguments (max %d).\n", CLI_MAX_ARGS - 1);
            return;
        }
        argv[argc++] = token;
        token = strtok(NULL, " \t");
    }

    const char *cmd = argv[0];

    if (strcmp(cmd, "help") == 0) {
        if (argc != 1) {
            printf("Usage: help\n");
            return;
        }
        print_help();
    } else if (strcmp(cmd, "create") == 0) {
        uint32_t prio = 0;
        if (argc != 3 || !parse_uint32(argv[2], &prio)) {
            printf("Usage: create <name> <priority>\n");
            return;
        }
        cmd_create(argv[1], prio);
    } else if (strcmp(cmd, "delete") == 0) {
        uint32_t id = 0;
        if (argc != 2 || !parse_uint32(argv[1], &id)) {
            printf("Usage: delete <id>\n");
            return;
        }
        cmd_delete(id);
    } else if (strcmp(cmd, "ps") == 0) {
        if (argc != 1) {
            printf("Usage: ps\n");
            return;
        }
        cmd_ps();
    } else if (strcmp(cmd, "suspend") == 0) {
        uint32_t id = 0;
        if (argc != 2 || !parse_uint32(argv[1], &id)) {
            printf("Usage: suspend <id>\n");
            return;
        }
        cmd_suspend(id);
    } else if (strcmp(cmd, "resume") == 0) {
        uint32_t id = 0;
        if (argc != 2 || !parse_uint32(argv[1], &id)) {
            printf("Usage: resume <id>\n");
            return;
        }
        cmd_resume(id);
    } else if (strcmp(cmd, "priority") == 0) {
        uint32_t id = 0, prio = 0;
        if (argc != 3 || !parse_uint32(argv[1], &id) || !parse_uint32(argv[2], &prio)) {
            printf("Usage: priority <id> <priority>\n");
            return;
        }
        cmd_priority(id, prio);
    } else if (strcmp(cmd, "mem") == 0) {
        if (argc != 1) {
            printf("Usage: mem\n");
            return;
        }
        cmd_mem();
    } else if (strcmp(cmd, "info") == 0) {
        if (argc != 1) {
            printf("Usage: info\n");
            return;
        }
        cmd_info();
    } else {
        printf("Unknown command: '%s'. Type 'help' for available commands.\n", cmd);
    }
}
