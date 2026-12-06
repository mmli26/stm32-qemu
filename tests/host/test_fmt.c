#include <stdint.h>
#include "fmt.h"
#include "unity_lite.h"

static void test_fmt_u32(void)
{
    char buf[11];
    CHECK_EQ(fmt_u32(buf, 0), 1);            CHECK_STR(buf, "0");
    CHECK_EQ(fmt_u32(buf, 7), 1);            CHECK_STR(buf, "7");
    CHECK_EQ(fmt_u32(buf, 1000), 4);         CHECK_STR(buf, "1000");
    CHECK_EQ(fmt_u32(buf, 4294967295u), 10); CHECK_STR(buf, "4294967295");
}

static void test_fmt_hex32(void)
{
    char buf[11];
    fmt_hex32(buf, 0);           CHECK_STR(buf, "0x00000000");
    fmt_hex32(buf, 0xCAFEF00Du); CHECK_STR(buf, "0xcafef00d");
    fmt_hex32(buf, 0x08000004u); CHECK_STR(buf, "0x08000004");
}

static void test_parse_u32(void)
{
    uint32_t v = 123;
    CHECK_EQ(parse_u32("0", &v), 0);           CHECK_EQ(v, 0u);
    CHECK_EQ(parse_u32("42", &v), 0);          CHECK_EQ(v, 42u);
    CHECK_EQ(parse_u32("0x2001F000", &v), 0);  CHECK_EQ(v, 0x2001F000u);
    CHECK_EQ(parse_u32("0xdeadbeef", &v), 0);  CHECK_EQ(v, 0xDEADBEEFu);
    CHECK_EQ(parse_u32("4294967295", &v), 0);  CHECK_EQ(v, 4294967295u);
    v = 5;
    CHECK_EQ(parse_u32("4294967296", &v), -1); /* overflow */
    CHECK_EQ(parse_u32("0x100000000", &v), -1);
    CHECK_EQ(parse_u32("", &v), -1);
    CHECK_EQ(parse_u32("0x", &v), -1);
    CHECK_EQ(parse_u32("12a", &v), -1);
    CHECK_EQ(parse_u32("-1", &v), -1);
    CHECK_EQ(parse_u32(NULL, &v), -1);
    CHECK_EQ(v, 5u);                           /* untouched on error */
}

int main(void)
{
    RUN(test_fmt_u32);
    RUN(test_fmt_hex32);
    RUN(test_parse_u32);
    TEST_MAIN_END();
}
