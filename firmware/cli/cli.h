#ifndef CLI_H
#define CLI_H

#include <stddef.h>
#include <stdint.h>

#define CLI_MAX_LINE_LEN 128
#define CLI_MAX_ARGS     8

/**
 * @brief تهيئة واجهة سطر الأوامر (CLI) وطباعة رسالة الترحيب والأوامر المتاحة.
 */
void cli_init(void);

/**
 * @brief معالجة سطر نصي كامل قادم من منفذ Serial.
 * @param line السطر النصي المدخل من المستخدم.
 */
void cli_process_line(const char *line);

#endif // CLI_H