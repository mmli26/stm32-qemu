/*
 * Minimal line-oriented command shell. Hardware-independent: output goes through a
 * callback, so the same code runs on the target (USART1) and in host unit tests.
 */
#pragma once
#include <stdbool.h>

#define CLI_LINE_MAX 64
#define CLI_ARGV_MAX 6

typedef void (*cli_write_fn)(const char *s);
typedef int  (*cli_cmd_fn)(int argc, char **argv);

typedef struct {
    const char *name;
    const char *help;
    cli_cmd_fn  fn;
} cli_cmd_t;

typedef struct {
    cli_write_fn     write;
    const cli_cmd_t *cmds;
    unsigned         ncmds;
    bool             echo;       /* echo typed characters (interactive terminals) */
    bool             overflow;   /* current line exceeded CLI_LINE_MAX */
    unsigned         len;
    char             line[CLI_LINE_MAX];
} cli_t;

void cli_init(cli_t *cli, cli_write_fn write, const cli_cmd_t *cmds, unsigned ncmds, bool echo);
/* Feed one received character. Returns true when a complete line was executed. */
bool cli_input(cli_t *cli, char c);
/* Tokenize and run one line in place. Returns the command's result, or -1 if unknown. */
int  cli_execute(cli_t *cli, char *line);
void cli_prompt(const cli_t *cli);
