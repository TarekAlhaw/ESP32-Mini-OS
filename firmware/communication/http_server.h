#pragma once
#include "esp_err.h"

// تشغيل خادم HTTP وربطه بدوال Mini OS Core
esp_err_t os_http_server_start(void);
void os_http_server_stop(void);