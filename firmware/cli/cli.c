#include "cli.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__has_include)
#  if __has_include("../core/os_core.h")
#    include "../core/os_core.h"
#    define CLI_HAS_OS_CORE_H 1
#  elif __has_include("os_core.h")
#    include "os_core.h"
#    define CLI_HAS_OS_CORE_H 1
#  endif
#endif

#ifndef CLI_HAS_OS_CORE_H
#define CLI_HAS_OS_CORE_H 0
#endif

#ifndef OS_MAX_TASKS
#define OS_MAX_TASKS 12
#endif

#dene CLI_PRIO_MIN 1U
#define CLI_PRIO_MAX 10U

typedef struct {
    uint32_t id;
    char name[16];
    uint8_t priority;
    const char *state;
} cli_core_task_t;

typedef struct {
    uint32_t free_heap_bytes;
    uint32_t min_free_heap_bytes;
    uint32_t uptime_sec;
    size_t task_count;
} cli_core_sys_info_t;

static cli_core_task_t s_tasks[OS_MAX_TASKS] = {
    {1, "blink", 2, "RUNNING"},
    {2, "sensor", 3, "BLOCKED"}
};
static size_t s_task_count = 2;
static uint32_t s_next_task_id = 3;

static int find_task_index_by_id(uint32_t id) {
    for (size_t i = 0; i < s_task_count; ++i) {
        if (s_tasks[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

static int is_valid_task_name(const char *name) {
    if (!name || name[0] == '\0' || strlen(name) >= sizeof(s_tasks[0].name)) {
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

/* ============================================================================
 * طبقة ربط الـ Core (Core Bridge - معزولة بالكامل لمنع تضارب الرموز عند الدمج)
 * ============================================================================ */

static int core_bridge_task_create(const char *name, uint8_t priority, uint32_t *out_id) {
    if (!is_valid_task_name(name)) {
        return 400;
    }
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        return 400;
    }
    if (s_task_count >= (size_t)OS_MAX_TASKS) {
        return 409;
    }
    cli_core_task_t *t = &s_tasks[s_task_count++];
    t->id = s_next_task_id++;
    strncpy(t->name, name, sizeof(t->name) - 1);
    t->name[sizeof(t->name) - 1] = '\0';
    t->priority = priority;
    t->state = "READY";
    if (out_id) {
        *out_id = t->id;
    }
    return 201;
}

static int core_bridge_task_delete(uint32_t id) {
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        return 404;
    }
    for (size_t i = (size_t)idx; i + 1 < s_task_count; ++i) {
        s_tasks[i] = s_tasks[i + 1];
    }
    s_task_count--;
    return 200;
}

static int core_bridge_task_suspend(uint32_t id, char *out_name, size_t name_len) {
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        return 404;
    }
    s_tasks[idx].state = "SUSPENDED";
    if (out_name && name_len > 0) {
        strncpy(out_name, s_tasks[idx].name, name_len - 1);
        out_name[name_len - 1] = '\0';
    }
    return 200;
}

static int core_bridge_task_resume(uint32_t id, char *out_name, size_t name_len) {
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        return 404;
    }
    s_tasks[idx].state = "READY";
    if (out_name && name_len > 0) {
        strncpy(out_name, s_tasks[idx].name, name_len - 1);
        out_name[name_len - 1] = '\0';
    }
    return 200;
}

static int core_bridge_task_set_priority(uint32_t id, uint8_t priority) {
    if (priority < CLI_PRIO_MIN || priority > CLI_PRIO_MAX) {
        return 400;
    }
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        return 404;
    }
    s_tasks[idx].priority = priority;
    return 200;
}

static void core_bridge_get_sys_info(cli_core_sys_info_t *out_info) {
    if (!out_info) {
        return;
    }
    out_info->free_heap_bytes = 180000U;
    out_info->min_free_heap_bytes = 150000U;
    out_info->uptime_sec = 125U;
    out_info->task_count = s_task_count;
}

/* ============================================================================
 * معالجات الأوامر (CLI Command Handlers)
 * ============================================================================ */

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
        printf("Error [400]: Invalid task name (must start with letter/_ and max 15 chars).\n");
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
    printf("\nID   | Name             | Priority | State\n");
    printf("-----+------------------+----------+----------\n");
    for (size_t i = 0; i < s_task_count; ++i) {
        printf("%-4lu | %-16s | %-8u | %s\n",
               (unsigned long)s_tasks[i].id,
               s_tasks[i].name,
               (unsigned int)s_tasks[i].priority,
               s_tasks[i].state);
    }
    printf("\n");
}

static void cmd_suspend(uint32_t id) {
    char name[16] = {0};
    int status = core_bridge_task_suspend(id, name, sizeof(name));
    if (status == 200) {
        printf("OK [200]: Suspended task ID=%lu (%s)\n", (unsigned long)id, name);
    } else {
        printf("Error [404]: Task ID %lu not found.\n", (unsigned long)id);
    }
}

static void cmd_resume(uint32_t id) {
    char name[16] = {0};
    int status = core_bridge_task_resume(id, name, sizeof(name));
    if (status == 200) {
        printf("OK [200]: Resumed task ID=%lu (%s)\n", (unsigned long)id, name);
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
    cli_core_sys_info_t info;
    core_bridge_get_sys_info(&info);
    printf("Free Heap: %lu bytes | Min Free Heap: %lu bytes\n",
           (unsigned long)info.free_heap_bytes,
           (unsigned long)info.min_free_heap_bytes);
}

static void cmd_info(void) {
    cli_core_sys_info_t info;
    core_bridge_get_sys_info(&info);
    printf("Uptime: %lus | Free Heap: %lu bytes | Min Heap: %lu bytes | Tasks: %zu/%d\n",
           (unsigned long)info.uptime_sec,
           (unsigned long)info.free_heap_bytes,
           (unsigned long)info.min_free_heap_bytes,
           info.task_count,
           OS_MAX_TASKS);
}

/* ============================================================================
 * التهيئة ومحلل الأوامر (Initialization & Hardened Parser)
 * ============================================================================ */

void cli_init(void) {
    printf("\n=== ESP32 Mini OS CLI (Core Bridge Ready) ===\n");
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
