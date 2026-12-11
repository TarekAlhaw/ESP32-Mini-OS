#include "wifi_manager.h" 
#include <string.h> 
#include "esp_wifi.h" 
#include "esp_event.h" 
#include "esp_log.h" 
#include "nvs_flash.h" 
static const char *TAG = "WIFI_AP"; 
#define WIFI_SSID "ESP32-Mini-OS" 
#define WIFI_PASS "12345678" 
#define MAX_STA_CONN 4 
static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) { if (event_id == WIFI_EVENT_AP_STACONNECTED) { ESP_LOGI(TAG, "Mobile connected"); } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) { ESP_LOGI(TAG, "Mobile disconnected"); } } 
esp_err_t os_wifi_init_softap(void) { esp_err_t ret = nvs_flash_init(); if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) { ESP_ERROR_CHECK(nvs_flash_erase()); ret = nvs_flash_init(); } ESP_ERROR_CHECK(ret); ESP_ERROR_CHECK(esp_netif_init()); ESP_ERROR_CHECK(esp_event_loop_create_default()); esp_netif_create_default_wifi_ap(); wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT(); ESP_ERROR_CHECK(esp_wifi_init(&cfg)); ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL)); wifi_config_t wifi_config = { .ap = { .ssid = WIFI_SSID, .ssid_len = strlen(WIFI_SSID), .channel = 1, .password = WIFI_PASS, .max_connection = MAX_STA_CONN, .authmode = WIFI_AUTH_WPA2_PSK } }; ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP)); ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config)); ESP_ERROR_CHECK(esp_wifi_start()); ESP_LOGI(TAG, "Wi-Fi AP Started! SSID: %%s | IP: 192.168.4.1", WIFI_SSID); return ESP_OK; }
