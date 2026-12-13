#include "cli.h"
#include "../core/os_core.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLI_PRIO_MIN 1U
#define CLI_PRIO_MAX 10U

static const char *os_state_to_str(os_task_state_t state) {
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
    for (const char *p = name; *p != '\0'; ++p) {
        if (!(isalnum((unsigned char)*p) || *p == '_')) {
            return 0;
        }
    }
    return 1;
}

static int map_os_status_to_code(os_status_t st) {
    switch (st) {
        case OS_OK:               return 200;
        case OS_ERR_NOT_FOUND:     return 404;
        case OS_ERR_INVALID_ARG:   return 400;
        case OS_ERR_LIMIT_REACHED: return 409;
        default:                  return 500;
    }
}

/* ============================================================================
- طبقة ربط الـ Core (متصلة مباشرة بـ os_core.c)
- ============================================================================ */

static int core_bridge_task_create(const char *name, uint8_t priority, uint32_t *out_id) {
    if (!is_valid_task_name(name)) {
        return 400;
    }
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        return 400;
    }
    uint32_t created_id = 0;
    os_status_t st = os_create_task(name, priority, &created_id);
    if (st == OS_OK) {
        if (out_id) {
            *out_id = created_id;
        }
        return 201;
    }
    return map_os_status_to_code(st);
}

static int core_bridge_task_delete(uint32_t id) {
    return map_os_status_to_code(os_delete_task(id));
}

static int core_bridge_task_suspend(uint32_t id) {
    return map_os_status_to_code(os_suspend_task(id));
}

static int core_bridge_task_resume(uint32_t id) {
    return map_os_status_to_code(os_resume_task(id));
}

static int core_bridge_task_set_priority(uint32_t id, uint8_t priority) {
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        return 400;
    }
    return map_os_status_to_code(os_set_priority(id, priority));
}

/* ============================================================================
- معالجات الأوامر (CLI Command Handlers)
- ============================================================================ */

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

static void cmd_create(const char *name, uint32_t priority) {
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        printf("Error [400]: Priority must be between %u and %u.\n",
               (unsigned int)CLI_PRIO_MIN, (unsigned int)CLI_PRIO_MAX);
        return;
    }
    uint32_t new_id = 0;
    int status = core_bridge_task_create(name, (uint8_t)priority, &new_id);
    if (status == 201) {
        printf("OK [201]: Created task '%s' (ID=%lu, priority=%lu)\n",
               name, (unsigned long)new_id, (unsigned long)priority);
    } else if (status == 409) {
        printf("Error [409]: Maximum task limit (%d) reached.\n", OS_MAX_TASKS);
    } else {
        printf("Error [400]: Invalid task name or length (max %d chars).\n", OS_TASK_NAME_MAX - 1);
    }
}

static void cmd_delete(uint32_t id) {
    int status = core_bridge_task_delete(id);
    if (status == 200) {
        printf("OK [200]: Deleted task ID=%lu\n", (unsigned long)id);
    } else {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    }
}

static void cmd_ps(void) {
    os_task_info_t items[OS_MAX_TASKS];
    uint8_t count = 0;

    if (os_get_tasks(items, OS_MAX_TASKS, &count) != OS_OK) {
        printf("Error [500]: Failed to read tasks from OS core.\n");
        return;
    }

    printf("\nID   | Name             | Priority | State\n");
    printf("-----+------------------+----------+----------\n");
    for (uint8_t i = 0; i < count; ++i) {
        printf("%-4lu | %-16s | %-8u | %s\n",
               (unsigned long)items[i].id,
               items[i].name,
               (unsigned int)items[i].priority,
               os_state_to_str(items[i].state));
    }
    printf("\n");
}

static void cmd_suspend(uint32_t id) {
    int status = core_bridge_task_suspend(id);
    if (status == 200) {
        printf("OK [200]: Suspended task ID=%lu\n", (unsigned long)id);
    } else {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    }
}

static void cmd_resume(uint32_t id) {
    int status = core_bridge_task_resume(id);
    if (status == 200) {
        printf("OK [200]: Resumed task ID=%lu\n", (unsigned long)id);
    } else {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    }
}

static void cmd_priority(uint32_t id, uint32_t priority) {
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        printf("Error [400]: Priority must be between %u and %u.\n",
               (unsigned int)CLI_PRIO_MIN, (unsigned int)CLI_PRIO_MAX);
        return;
    }
    int status = core_bridge_task_set_priority(id, (uint8_t)priority);
    if (status == 200) {
        printf("OK [200]: Updated task ID=%lu priority to %lu\n",
               (unsigned long)id, (unsigned long)priority);
    } else {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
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

/* ============================================================================
- التهيئة ومحلل الأوامر (Initialization & Parser)
- ============================================================================ */

void cli_init(void) {
    printf("\n=== ESP32 Mini OS CLI (OS Core Connected) ===\n");
    printf("Type 'help' to list available commands.\n");
}

void cli_process_line(const char *line) {
    if (!line) {
        return;
    }

    char buffer[CLI_MAX_LINE_LEN];
    strncpy(buffer, line, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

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
    while (token != NULL && argc < CLI_MAX_ARGS) {
        argv[argc++] = token;
        token = strtok(NULL, " \t");
    }

    if (argc == 0) {
        return;
    }

    const char *cmd = argv[0];

    if (strcmp(cmd, "help") == 0) {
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
        cmd_mem();
    } else if (strcmp(cmd, "info") == 0) {
        cmd_info();
    } else {
        printf("Unknown command: '%s'. Type 'help' for available commands.\n", cmd);
    }
}