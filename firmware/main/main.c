#include <stdio.h> 
#include <string.h> 
#include "freertos/FreeRTOS.h" 
#include "freertos/task.h" 
#include "esp_log.h" 
#include "../core/os_core.h" 
#include "../cli/cli.h" 
#include "../communication/wifi_manager.h" 
#include "../communication/http_server.h" 
static const char *TAG = "MAIN"; 
static void serial_cli_task(void *pvParameters) { cli_init(); char line[CLI_MAX_LINE_LEN]; size_t pos = 0; while (1) { int c = getchar(); if (c != EOF) { if (c == '\r' || c == '\n') { if (pos > 0) { line[pos] = '\0'; printf("\n"); cli_process_line(line); pos = 0; } } else if (c == '\b' || c == 127) { if (pos > 0) { pos--; printf("\b \b"); } } else if (pos < CLI_MAX_LINE_LEN - 1) { line[pos++] = (char)c; putchar(c); } fflush(stdout); } vTaskDelay(pdMS_TO_TICKS(20)); } } 
void app_main(void) { ESP_LOGI(TAG, "=== Booting ESP32 Mini OS ==="); if (os_wifi_init_softap() == OS_OK) { os_http_server_start(); } xTaskCreate(serial_cli_task, "serial_cli", 4096, NULL, 5, NULL); }
