#include "http_server.h"
#include "../core/os_core.h"
#include <string.h>
#include <stdlib.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "cJSON.h"

static const char *TAG = "HTTP_SERVER";
static httpd_handle_t s_server = NULL;

static const char* state_to_str(os_task_state_t st) {
    switch (st) {
        case OS_TASK_RUNNING:   return "RUNNING";
        case OS_TASK_READY:     return "READY";
        case OS_TASK_BLOCKED:   return "BLOCKED";
        case OS_TASK_SUSPENDED: return "SUSPENDED";
        case OS_TASK_DELETED:   return "DELETED";
        default:                return "UNKNOWN";
    }
}

static esp_err_t send_error_json(httpd_req_t *req, const char *status_str, const char *err_code, const char *msg) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddBoolToObject(root, "ok", false);
    cJSON_AddStringToObject(root, "error", err_code);
    cJSON_AddStringToObject(root, "message", msg);
    char *json_str = cJSON_PrintUnformatted(root);

    httpd_resp_set_status(req, status_str);
    httpd_resp_set_type(req, "application/json"); httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*"); httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"); httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_sendstr(req, json_str);

    free(json_str);
    cJSON_Delete(root);
    return ESP_OK;
}

static esp_err_t send_status_mapped(httpd_req_t *req, os_status_t st, const char *ok_msg) {
    if (st == OS_OK) {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddBoolToObject(root, "ok", true);
        cJSON_AddStringToObject(root, "message", ok_msg);
        char *json_str = cJSON_PrintUnformatted(root);
        httpd_resp_set_type(req, "application/json"); httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*"); httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"); httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
        httpd_resp_sendstr(req, json_str);
        free(json_str);
        cJSON_Delete(root);
        return ESP_OK;
    }
    if (st == OS_ERR_NOT_FOUND) return send_error_json(req, "404 Not Found", "TASK_NOT_FOUND", "No managed task with this ID");
    if (st == OS_ERR_INVALID_ARG) return send_error_json(req, "400 Bad Request", "INVALID_ARG", "Invalid arguments");
    if (st == OS_ERR_LIMIT_REACHED) return send_error_json(req, "409 Conflict", "LIMIT_REACHED", "Max tasks limit reached");
    return send_error_json(req, "500 Internal Server Error", "INTERNAL_ERROR", "Core internal failure");
}

// GET /api/system
static esp_err_t handle_get_system(httpd_req_t *req) {
    os_system_info_t info;
    if (os_get_system_info(&info) != OS_OK) {
        return send_error_json(req, "500 Internal Server Error", "INTERNAL_ERROR", "Failed to read system info");
    }
    cJSON *root = cJSON_CreateObject();
    cJSON_AddBoolToObject(root, "ok", true);
    cJSON_AddNumberToObject(root, "uptime_seconds", info.uptime_seconds);
    cJSON_AddNumberToObject(root, "free_heap_bytes", info.free_heap_bytes);
    cJSON_AddNumberToObject(root, "minimum_free_heap_bytes", info.minimum_free_heap_bytes);
    cJSON_AddNumberToObject(root, "task_count", info.task_count);

    char *json_str = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json"); httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*"); httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"); httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_sendstr(req, json_str);
    free(json_str);
    cJSON_Delete(root);
    return ESP_OK;
}

// GET /api/tasks
static esp_err_t handle_get_tasks(httpd_req_t *req) {
    os_task_info_t items[OS_MAX_TASKS];
    uint8_t count = 0;
    if (os_get_tasks(items, OS_MAX_TASKS, &count) != OS_OK) {
        return send_error_json(req, "500 Internal Server Error", "INTERNAL_ERROR", "Failed to fetch tasks");
    }
    cJSON *root = cJSON_CreateObject();
    cJSON_AddBoolToObject(root, "ok", true);
    cJSON *arr = cJSON_AddArrayToObject(root, "tasks");
    for (uint8_t i = 0; i < count; i++) {
        cJSON *t = cJSON_CreateObject();
        cJSON_AddNumberToObject(t, "id", items[i].id);
        cJSON_AddStringToObject(t, "name", items[i].name);
        cJSON_AddNumberToObject(t, "priority", items[i].priority);
        cJSON_AddStringToObject(t, "state", state_to_str(items[i].state));
        cJSON_AddItemToArray(arr, t);
    }
    char *json_str = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json"); httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*"); httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"); httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_sendstr(req, json_str);
    free(json_str);
    cJSON_Delete(root);
    return ESP_OK;
}

// POST /api/tasks
static esp_err_t handle_post_task(httpd_req_t *req) {
    char buf[128];
    int ret = httpd_req_recv(req, buf, sizeof(buf) - 1);
    if (ret <= 0) return send_error_json(req, "400 Bad Request", "BAD_BODY", "Empty or invalid body");
    buf[ret] = '\0';

    cJSON *body = cJSON_Parse(buf);
    if (!body) return send_error_json(req, "400 Bad Request", "INVALID_JSON", "Malformed JSON");

    cJSON *name = cJSON_GetObjectItem(body, "name");
    cJSON *prio = cJSON_GetObjectItem(body, "priority");
    if (!cJSON_IsString(name) || !cJSON_IsNumber(prio)) {
        cJSON_Delete(body);
        return send_error_json(req, "400 Bad Request", "MISSING_FIELDS", "Required: name (string), priority (number)");
    }

    uint32_t new_id = 0;
    os_status_t st = os_create_task(name->valuestring, (uint8_t)prio->valueint, &new_id);
    cJSON_Delete(body);

    if (st == OS_OK) {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddBoolToObject(root, "ok", true);
        cJSON_AddNumberToObject(root, "id", new_id);
        cJSON_AddStringToObject(root, "message", "Task created");
        char *json_str = cJSON_PrintUnformatted(root);
        httpd_resp_set_status(req, "201 Created");
        httpd_resp_set_type(req, "application/json"); httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*"); httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"); httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
        httpd_resp_sendstr(req, json_str);
        free(json_str);
        cJSON_Delete(root);
        return ESP_OK;
    }
    return send_status_mapped(req, st, "");
}

// معالج موحد للمسارات الديناميكية: /api/tasks/{id}[/action]
static esp_err_t handle_task_dynamic(httpd_req_t *req) {
    // المسار يبدأ بـ "/api/tasks/" (طوله 11 حرفاً)
    const char *sub = req->uri + 11;
    char *endptr = NULL;
    uint32_t id = (uint32_t)strtoul(sub, &endptr, 10);
    if (endptr == sub || id == 0) {
        return send_error_json(req, "400 Bad Request", "INVALID_ID", "Invalid task ID in URL");
    }

    if (req->method == HTTP_DELETE && *endptr == '\0') {
        return send_status_mapped(req, os_delete_task(id), "Task deleted");
    }
    if (req->method == HTTP_POST && strcmp(endptr, "/suspend") == 0) {
        return send_status_mapped(req, os_suspend_task(id), "Task suspended");
    }
    if (req->method == HTTP_POST && strcmp(endptr, "/resume") == 0) {
        return send_status_mapped(req, os_resume_task(id), "Task resumed");
    }
    if (req->method == HTTP_PUT && strcmp(endptr, "/priority") == 0) {
        char buf[64];
        int ret = httpd_req_recv(req, buf, sizeof(buf) - 1);
        if (ret <= 0) return send_error_json(req, "400 Bad Request", "BAD_BODY", "Missing JSON body");
        buf[ret] = '\0';
        cJSON *body = cJSON_Parse(buf);
        cJSON *prio = body ? cJSON_GetObjectItem(body, "priority") : NULL;
        if (!cJSON_IsNumber(prio)) {
            if (body) cJSON_Delete(body);
            return send_error_json(req, "400 Bad Request", "MISSING_PRIORITY", "Required: priority (number)");
        }
        uint8_t p = (uint8_t)prio->valueint;
        cJSON_Delete(body);
        return send_status_mapped(req, os_set_priority(id, p), "Priority updated");
    }

    return send_error_json(req, "404 Not Found", "NOT_FOUND", "Unknown endpoint or method");
}

esp_err_t os_http_server_start(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.uri_match_fn = httpd_uri_match_wildcard;

    if (httpd_start(&s_server, &config) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server");
        return ESP_FAIL;
    }

    httpd_uri_t u_sys   = { .uri = "/api/system",  .method = HTTP_GET,    .handler = handle_get_system }; httpd_uri_t u_root = { .uri = "/", .method = HTTP_GET, .handler = handle_get_tasks };
    httpd_uri_t u_list  = { .uri = "/api/tasks",   .method = HTTP_GET,    .handler = handle_get_tasks };
    httpd_uri_t u_add   = { .uri = "/api/tasks",   .method = HTTP_POST,   .handler = handle_post_task };
    httpd_uri_t u_del   = { .uri = "/api/tasks/*", .method = HTTP_DELETE, .handler = handle_task_dynamic };
    httpd_uri_t u_post  = { .uri = "/api/tasks/*", .method = HTTP_POST,   .handler = handle_task_dynamic };
    httpd_uri_t u_put   = { .uri = "/api/tasks/*", .method = HTTP_PUT,    .handler = handle_task_dynamic };

    httpd_register_uri_handler(s_server, &u_sys); httpd_register_uri_handler(s_server, &u_root);
    httpd_register_uri_handler(s_server, &u_list);
    httpd_register_uri_handler(s_server, &u_add);
    httpd_register_uri_handler(s_server, &u_del);
    httpd_register_uri_handler(s_server, &u_post);
    httpd_register_uri_handler(s_server, &u_put);

    ESP_LOGI(TAG, "HTTP Server started on port %d", config.server_port);
    return ESP_OK;
}

void os_http_server_stop(void) {
    if (s_server) {
        httpd_stop(s_server);
        s_server = NULL;
    }
}