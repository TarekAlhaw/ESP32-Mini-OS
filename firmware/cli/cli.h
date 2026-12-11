#ifndef CLI_H
#define CLI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CLI_MAX_LINE_LEN 128
#define CLI_MAX_ARGS     6

void cli_init(void);
void cli_process_line(const char *line);

#ifdef __cplusplus
}
#endif

#endif /* CLI_H */
