#include <string.h>
#include "cli.h"
#include "unity_lite.h"

static char g_out[1024];
static int  g_last_argc;
static char g_last_args[CLI_ARGV_MAX][CLI_LINE_MAX];

static void capture(const char *s) { strncat(g_out, s, sizeof g_out - strlen(g_out) - 1); }
static void reset_out(void)        { g_out[0] = '\0'; g_last_argc = -1; }

static int cmd_record(int argc, char **argv)
{
    g_last_argc = argc;
    for (int i = 0; i < argc; i++) strcpy(g_last_args[i], argv[i]);
    return 42;
}

static const cli_cmd_t k_cmds[] = {
    { "rec", "record args", cmd_record },
};

static void feed(cli_t *cli, const char *s)
{
    while (*s) cli_input(cli, *s++);
}

static void test_dispatch_and_args(void)
{
    cli_t cli;
    cli_init(&cli, capture, k_cmds, 1, false);
    reset_out();
    feed(&cli, "rec  a   bb\tccc\r");
    CHECK_EQ(g_last_argc, 4);
    CHECK_STR(g_last_args[0], "rec");
    CHECK_STR(g_last_args[1], "a");
    CHECK_STR(g_last_args[2], "bb");
    CHECK_STR(g_last_args[3], "ccc");
    CHECK(strstr(g_out, "> ") != NULL);      /* prompt re-printed */
}

static void test_execute_return_codes(void)
{
    cli_t cli;
    char line[CLI_LINE_MAX];
    cli_init(&cli, capture, k_cmds, 1, false);
    reset_out();
    strcpy(line, "rec x");     CHECK_EQ(cli_execute(&cli, line), 42);
    strcpy(line, "nope");      CHECK_EQ(cli_execute(&cli, line), -1);
    CHECK(strstr(g_out, "unknown command: nope") != NULL);
    strcpy(line, "   ");       CHECK_EQ(cli_execute(&cli, line), 0);
}

static void test_help_lists_commands(void)
{
    cli_t cli;
    cli_init(&cli, capture, k_cmds, 1, false);
    reset_out();
    feed(&cli, "help\n");
    CHECK(strstr(g_out, "rec - record args") != NULL);
}

static void test_crlf_and_blank_lines(void)
{
    cli_t cli;
    cli_init(&cli, capture, k_cmds, 1, false);
    reset_out();
    feed(&cli, "\r\n\r\n");
    CHECK_EQ(g_out[0], '\0');                /* blank lines are silent */
    feed(&cli, "rec\r\n");                   /* CRLF runs the command once */
    CHECK_EQ(g_last_argc, 1);
    CHECK_STR(g_out, "> ");
}

static void test_backspace_and_control_chars(void)
{
    cli_t cli;
    cli_init(&cli, capture, k_cmds, 1, false);
    reset_out();
    feed(&cli, "rex\bc \x01" "a\x7f" "b\r");     /* "rex" -> "re" -> "rec b" */
    CHECK_EQ(g_last_argc, 2);
    CHECK_STR(g_last_args[1], "b");
}

static void test_overflow_rejected(void)
{
    cli_t cli;
    cli_init(&cli, capture, k_cmds, 1, false);
    reset_out();
    for (int i = 0; i < CLI_LINE_MAX + 10; i++) cli_input(&cli, 'r');
    cli_input(&cli, '\r');
    CHECK_EQ(g_last_argc, -1);               /* not executed */
    CHECK(strstr(g_out, "line too long") != NULL);
    reset_out();
    feed(&cli, "rec ok\r");                  /* recovers on the next line */
    CHECK_EQ(g_last_argc, 2);
}

static void test_argv_limit(void)
{
    cli_t cli;
    cli_init(&cli, capture, k_cmds, 1, false);
    reset_out();
    feed(&cli, "rec 1 2 3 4 5 6 7 8\r");
    CHECK_EQ(g_last_argc, CLI_ARGV_MAX);     /* extra tokens ignored, no overrun */
}

static void test_echo(void)
{
    cli_t cli;
    cli_init(&cli, capture, k_cmds, 1, true);
    reset_out();
    feed(&cli, "ab\b");
    CHECK_STR(g_out, "ab\b \b");
}

int main(void)
{
    RUN(test_dispatch_and_args);
    RUN(test_execute_return_codes);
    RUN(test_help_lists_commands);
    RUN(test_crlf_and_blank_lines);
    RUN(test_backspace_and_control_chars);
    RUN(test_overflow_rejected);
    RUN(test_argv_limit);
    RUN(test_echo);
    TEST_MAIN_END();
}
