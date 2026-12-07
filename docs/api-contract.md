# ESP32 Mini OS - Technical Rules & Contract Details 
 
- **Priority Range:** 1 to 10 (0 is reserved for FreeRTOS Idle Task). 
- **Max Managed Tasks:** 12 tasks simultaneously (OS_MAX_TASKS = 12). 
- **Task List Scope:** `os_get_tasks` returns ONLY user-managed demo tasks, excluding internal FreeRTOS/Wi-Fi system tasks. 
- **Demo Task Types:** `blink`, `sensor`, `counter`. 
- **HTTP Status Mapping:** 200 OK, 201 Created, 400 Invalid Arg, 404 Not Found, 409 Limit Reached / Conflict, 500 Internal Error.
