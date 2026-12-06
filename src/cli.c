#include "cli.h"
#include <string.h>

void cli_init(cli_t *cli, cli_write_fn write, const cli_cmd_t *cmds, unsigned ncmds, bool echo)
{
    cli->write = write;
    cli->cmds = cmds;
    cli->ncmds = ncmds;
    cli->echo = echo;
    cli->overflow = false;
    cli->len = 0;
}

void cli_prompt(const cli_t *cli)
{
    cli->write("> ");
}

static void cli_help(const cli_t *cli)
{
    cli->write("commands:\r\n  help\r\n");
    for (unsigned i = 0; i < cli->ncmds; i++) {
        cli->write("  ");
        cli->write(cli->cmds[i].name);
        cli->write(" - ");
        cli->write(cli->cmds[i].help);
        cli->write("\r\n");
    }
}

static int tokenize(char *line, char **argv)
{
    int argc = 0;
    char *p = line;
    while (*p && argc < CLI_ARGV_MAX) {
        while (*p == ' ' || *p == '\t') *p++ = '\0';
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
    }
    return argc;
}

int cli_execute(cli_t *cli, char *line)
{
    char *argv[CLI_ARGV_MAX];
    int argc = tokenize(line, argv);
    if (argc == 0)
        return 0;
    if (strcmp(argv[0], "help") == 0) {
        cli_help(cli);
        return 0;
    }
    for (unsigned i = 0; i < cli->ncmds; i++)
        if (strcmp(argv[0], cli->cmds[i].name) == 0)
            return cli->cmds[i].fn(argc, argv);
    cli->write("unknown command: ");
    cli->write(argv[0]);
    cli->write("\r\n");
    return -1;
}

bool cli_input(cli_t *cli, char c)
{
    if (c == '\r' || c == '\n') {
        if (cli->echo) cli->write("\r\n");
        if (cli->len == 0 && !cli->overflow) {
            /* Ignore the second half of a CRLF pair and blank lines. */
            return false;
        }
        if (cli->overflow) {
            cli->write("error: line too long\r\n");
        } else {
            cli->line[cli->len] = '\0';
            cli_execute(cli, cli->line);
        }
        cli->len = 0;
        cli->overflow = false;
        cli_prompt(cli);
        return true;
    }
    if (c == '\b' || c == 0x7F) {          /* backspace / DEL */
        if (cli->len > 0) {
            cli->len--;
            if (cli->echo) cli->write("\b \b");
        }
        return false;
    }
    if (c == '\t')                         /* tokenizer splits on spaces; keep tabs as separators */
        c = ' ';
    if (c < ' ' || c > '~')                /* drop other control / non-ASCII bytes */
        return false;
    if (cli->len >= CLI_LINE_MAX - 1) {
        cli->overflow = true;
        return false;
    }
    cli->line[cli->len++] = c;
    if (cli->echo) {
        char s[2] = { c, '\0' };
        cli->write(s);
    }
    return false;
}
