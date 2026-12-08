#include "cli.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t id;
    char name[16];
    uint8_t priority;
    const char *state;
} cli_stub_task_t;

static cli_stub_task_t s_stub_tasks[12] = {
    {1, "sys_mon", 1, "RUNNING"},
    {2, "net_task", 2, "BLOCKED"}
};
static size_t s_stub_task_count = 2;
static uint32_t s_next_task_id = 3;

static void print_help(void) {
    printf("\nAvailable CLI Commands:\n");
    printf("  help                    Show this help message\n");
    printf("  create <name> <prio>    Create a demo task (e.g. create blink 2)\n");
    printf("  delete <id>             Delete a task by ID (e.g. delete 3)\n");
    printf("  ps                      List all tasks and their states\n");
    printf("  suspend <id>            Suspend a task by ID (e.g. suspend 3)\n");
    printf("  resume <id>             Resume a task by ID (e.g. resume 3)\n");
    printf("  priority <id> <prio>    Change task priority (e.g. priority 3 4)\n");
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

static int find_task_index_by_id(uint32_t id) {
    for (size_t i = 0; i < s_stub_task_count; ++i) {
        if (s_stub_tasks[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

static void stub_cmd_create(const char *name, uint32_t priority) {
    if (strlen(name) >= sizeof(s_stub_tasks[0].name)) {
        printf("Error: Task name too long (max 15 chars).\n");
        return;
    }
    if (s_stub_task_count >= 12) {
        printf("Error: Maximum task limit reached.\n");
        return;
    }
    cli_stub_task_t *t = &s_stub_tasks[s_stub_task_count++];
    t->id = s_next_task_id++;
    strncpy(t->name, name, sizeof(t->name) - 1);
    t->name[sizeof(t->name) - 1] = '\0';
    t->priority = (uint8_t)priority;
    t->state = "READY";
    printf("[STUB] Created task '%s' with ID=%lu and priority=%lu\n",
           t->name, (unsigned long)t->id, (unsigned long)priority);
}

static void stub_cmd_delete(uint32_t id) {
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        printf("Error: Task ID %lu not found.\n", (unsigned long)id);
        return;
    }
    for (size_t i = (size_t)idx; i + 1 < s_stub_task_count; ++i) {
        s_stub_tasks[i] = s_stub_tasks[i + 1];
    }
    s_stub_task_count--;
    printf("[STUB] Deleted task ID=%lu\n", (unsigned long)id);
}

static void stub_cmd_ps(void) {
    printf("\nID   | Name             | Priority | State\n");
    printf("-----+------------------+----------+----------\n");
    for (size_t i = 0; i < s_stub_task_count; ++i) {
        printf("%-4lu | %-16s | %-8u | %s\n",
               (unsigned long)s_stub_tasks[i].id,
               s_stub_tasks[i].name,
               (unsigned int)s_stub_tasks[i].priority,
               s_stub_tasks[i].state);
    }
    printf("\n");
}

static void stub_cmd_suspend(uint32_t id) {
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        printf("Error: Task ID %lu not found.\n", (unsigned long)id);
        return;
    }
    s_stub_tasks[idx].state = "SUSPENDED";
    printf("[STUB] Suspended task ID=%lu (%s)\n",
           (unsigned long)id, s_stub_tasks[idx].name);
}

static void stub_cmd_resume(uint32_t id) {
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        printf("Error: Task ID %lu not found.\n", (unsigned long)id);
        return;
    }
    s_stub_tasks[idx].state = "READY";
    printf("[STUB] Resumed task ID=%lu (%s)\n",
           (unsigned long)id, s_stub_tasks[idx].name);
}

static void stub_cmd_priority(uint32_t id, uint32_t priority) {
    int idx = find_task_index_by_id(id);
    if (idx < 0) {
        printf("Error: Task ID %lu not found.\n", (unsigned long)id);
        return;
    }
    s_stub_tasks[idx].priority = (uint8_t)priority;
    printf("[STUB] Updated task ID=%lu priority to %lu\n",
           (unsigned long)id, (unsigned long)priority);
}

static void stub_cmd_mem(void) {
    printf("[STUB] Free Heap: 180000 bytes | Min Free Heap: 150000 bytes\n");
}

static void stub_cmd_info(void) {
    printf("[STUB] Uptime: 125s | Free Heap: 180000 bytes | Min Heap: 150000 bytes | Tasks: %zu\n",
           s_stub_task_count);
}

void cli_init(void) {
    printf("\n=== ESP32 Mini OS CLI (Stub Mode) ===\n");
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
        stub_cmd_create(argv[1], prio);
    } else if (strcmp(cmd, "delete") == 0) {
        uint32_t id = 0;
        if (argc != 2 || !parse_uint32(argv[1], &id)) {
            printf("Usage: delete <id>\n");
            return;
        }
        stub_cmd_delete(id);
    } else if (strcmp(cmd, "ps") == 0) {
        stub_cmd_ps();
    } else if (strcmp(cmd, "suspend") == 0) {
        uint32_t id = 0;
        if (argc != 2 || !parse_uint32(argv[1], &id)) {
            printf("Usage: suspend <id>\n");
            return;
        }
        stub_cmd_suspend(id);
    } else if (strcmp(cmd, "resume") == 0) {
        uint32_t id = 0;
        if (argc != 2 || !parse_uint32(argv[1], &id)) {
            printf("Usage: resume <id>\n");
            return;
        }
        stub_cmd_resume(id);
    } else if (strcmp(cmd, "priority") == 0) {
        uint32_t id = 0, prio = 0;
        if (argc != 3 || !parse_uint32(argv[1], &id) || !parse_uint32(argv[2], &prio)) {
            printf("Usage: priority <id> <priority>\n");
            return;
        }
        stub_cmd_priority(id, prio);
    } else if (strcmp(cmd, "mem") == 0) {
        stub_cmd_mem();
    } else if (strcmp(cmd, "info") == 0) {
        stub_cmd_info();
    } else {
        printf("Unknown command: '%s'. Type 'help' for available commands.\n", cmd);
    }
}
