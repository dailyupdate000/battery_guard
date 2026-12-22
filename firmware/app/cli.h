/* cli.h -- serial console (115200 8N1). Commands: type "help".
 * Full reference: docs/05_user_manual.md, section "Console". */
#ifndef CLI_H
#define CLI_H

void cli_banner(void);
void cli_feed(char ch);            /* one received character           */
void cli_exec(char *line);         /* one complete line (tests use it) */
void cli_print(const char *s);
void cli_printf(const char *f, ...);

#endif
