/*
  Conformance tests for nanoprintf.

  This file is compiled once per flag combination, both as C and as C++.
  The test function name is injected via -DNPF_TEST_FUNC=npf_test_combo_NNN.
  NANOPRINTF_VISIBILITY_STATIC keeps all symbols file-local so all .o files link.
*/

#define NANOPRINTF_VISIBILITY_STATIC
#define NANOPRINTF_IMPLEMENTATION
#include "../nanoprintf.h"

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int npf_test_pass_count;
static int npf_test_fail_count;
static char npf_test_buf[512];
static char npf_test_sys_buf[512];

static void npf_test_null_putc(int c, void *ctx) { (void)c; (void)ctx; }

/* fmt is captured inside __VA_ARGS__ to avoid ##__VA_ARGS__ (a GNU extension
   unsupported by MSVC). __VA_ARGS__ always has at least one element (the format
   string), so no trailing-comma issue arises. */

#define NPF_TEST(expected, ...) do { \
    npf_snprintf(npf_test_buf, sizeof(npf_test_buf), __VA_ARGS__); \
    if (strcmp(npf_test_buf, expected) != 0) { \
        snprintf(npf_test_sys_buf, sizeof(npf_test_sys_buf), __VA_ARGS__); \
        fprintf(stderr, "FAIL [%s:%d]: expected=\"%s\" got=\"%s\" sys=\"%s\"\n", \
                __FILE__, __LINE__, expected, npf_test_buf, npf_test_sys_buf); \
        ++npf_test_fail_count; \
    } else { ++npf_test_pass_count; } \
} while(0)

#define NPF_TEST_DYN(expected_expr, ...) do { \
    const char *npf_test_dyn_exp_ = (expected_expr); \
    npf_snprintf(npf_test_buf, sizeof(npf_test_buf), __VA_ARGS__); \
    if (strcmp(npf_test_buf, npf_test_dyn_exp_) != 0) { \
        snprintf(npf_test_sys_buf, sizeof(npf_test_sys_buf), __VA_ARGS__); \
        fprintf(stderr, "FAIL [%s:%d]: expected=\"%s\" got=\"%s\" sys=\"%s\"\n", \
                __FILE__, __LINE__, npf_test_dyn_exp_, npf_test_buf, npf_test_sys_buf); \
        ++npf_test_fail_count; \
    } else { ++npf_test_pass_count; } \
} while(0)

#define NPF_TEST_SYS(...) do { \
    snprintf(npf_test_sys_buf, sizeof(npf_test_sys_buf), __VA_ARGS__); \
    npf_snprintf(npf_test_buf, sizeof(npf_test_buf), __VA_ARGS__); \
    if (strcmp(npf_test_buf, npf_test_sys_buf) != 0) { \
        fprintf(stderr, "FAIL [%s:%d]: sys=\"%s\" got=\"%s\"\n", \
                __FILE__, __LINE__, npf_test_sys_buf, npf_test_buf); \
        ++npf_test_fail_count; \
    } else { ++npf_test_pass_count; } \
} while(0)

#define NPF_TEST_RET(expected_ret, ...) do { \
    int npf_test_ret_ = npf_snprintf(npf_test_buf, sizeof(npf_test_buf), __VA_ARGS__); \
    if (npf_test_ret_ != (expected_ret)) { \
        fprintf(stderr, "FAIL [%s:%d]: expected_ret=%d got_ret=%d\n", \
                __FILE__, __LINE__, (expected_ret), npf_test_ret_); \
        ++npf_test_fail_count; \
    } else { ++npf_test_pass_count; } \
} while(0)

#define NPF_TEST_WB(expected_val, actual_val) do { \
    if ((expected_val) != (actual_val)) { \
        fprintf(stderr, "FAIL [%s:%d]: writeback expected=%d got=%d\n", \
                __FILE__, __LINE__, (int)(expected_val), (int)(actual_val)); \
        ++npf_test_fail_count; \
    } else { ++npf_test_pass_count; } \
} while(0)

#ifdef __cplusplus
extern "C" {
#endif

int NPF_TEST_PASS_COUNT;

int NPF_TEST_FUNC(void) {
    npf_test_pass_count = 0;
    npf_test_fail_count = 0;

    /* ===== percent ===== */
    NPF_TEST("%", "%%");
    NPF_TEST("%%", "%%%%");
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("%", "%-%");
#endif
    NPF_TEST("%", "% %");
    NPF_TEST("%", "%+%");
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("%", "%#%");
#endif

    /* ===== snprintf return value ===== */
    NPF_TEST_RET(0, "");
    NPF_TEST_RET(5, "hello");
    NPF_TEST_RET(1, "%%");
    NPF_TEST_RET(2, "%%%%");
    NPF_TEST_RET(5, "%s", "hello");
    NPF_TEST_RET(0, "%s", "");
    NPF_TEST_RET(3, "%d", 100);
    NPF_TEST_RET(4, "%d", -100);
    NPF_TEST_RET(1, "%c", 'A');
    /* truncation: return value is would-be length, not bytes written */
    { char buf[4];
      NPF_TEST_WB(5, npf_snprintf(buf, sizeof(buf), "hello")); }
    { char buf[4];
      NPF_TEST_WB(5, npf_snprintf(buf, sizeof(buf), "%s", "hello")); }
    { char buf[1];
      NPF_TEST_WB(5, npf_snprintf(buf, sizeof(buf), "hello")); }
    /* size 0: returns would-be length, writes nothing */
    { char buf[1]; buf[0] = 'X';
      NPF_TEST_WB(5, npf_snprintf(buf, 0, "hello"));
      NPF_TEST_WB('X', buf[0]); }
    /* NULL buf with size 0: length-only calculation */
    NPF_TEST_WB(5, npf_snprintf((char *)0, 0, "hello"));
    NPF_TEST_WB(0, npf_snprintf((char *)0, 0, ""));
    NPF_TEST_WB(3, npf_snprintf((char *)0, 0, "%d", 100));

    /* ===== char ===== */
    /* every char except the NUL char */
    { int i;
      for (i = 1; i < CHAR_MAX; ++i) {
          char output[2];
          output[0] = (char)i;
          output[1] = 0;
          NPF_TEST_DYN(output, "%c", i);
      }
    }

    /* NUL char: %c with '\0' must return 1, not 0 */
    NPF_TEST_RET(1, "%c", 0);

    /* %c converts its int argument to unsigned char; the high bits are dropped */
    NPF_TEST("a", "%c", 'a' + 256);
    NPF_TEST("a", "%c", 'a' - 256);
    NPF_TEST("a", "%c", (int)('a' + (UINT_MAX << 8)));
    NPF_TEST("\xff", "%c", 0xFF);
    NPF_TEST("\xff", "%c", 0xFF - 256);
    NPF_TEST("\xff", "%c", 0x100 + 0xFF);
    NPF_TEST_RET(1, "%c", 0x100);

    NPF_TEST("A", "%+c", 'A');

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    /* right justify field width */
    NPF_TEST("A", "%1c", 'A');
    NPF_TEST(" A", "%2c", 'A');
    NPF_TEST("  A", "%3c", 'A');

    /* left justify field width */
    NPF_TEST("A", "%-1c", 'A');
    NPF_TEST("A ", "%-2c", 'A');
    NPF_TEST("A  ", "%-3c", 'A');

    NPF_TEST("     A", "% 6c", 'A');
    NPF_TEST("   A", "%+4c", 'A');
#endif

    /* ===== string ===== */
    NPF_TEST("Hello testing", "Hello testing");
    NPF_TEST("", "%s", "");
    NPF_TEST("one", "%s", "one");
    NPF_TEST("onetwothree", "%s%s%s", "one", "two", "three");
    NPF_TEST("Hello testing", "%s", "Hello testing");
    NPF_TEST("A Test", "%s", "A Test");

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("       two", "%10s", "two");
    NPF_TEST("B---       E", "B%-10sE", "---");
    NPF_TEST("B       ---E", "B%10sE", "---");
    NPF_TEST("Hello testing", "%1s", "Hello testing");
    NPF_TEST("               Hello", "%20s", "Hello");
    NPF_TEST("Hello               ", "%-20s", "Hello");
    NPF_TEST("Hello               ", "%0-20s", "Hello");
#endif

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("thr", "%.3s", "three");
    NPF_TEST("four", "%.100s", "four");
    NPF_TEST("", "%.0s", "five");
    NPF_TEST("This", "%.4s", "This is a test");
    NPF_TEST("test", "%.4s", "test");
    NPF_TEST("123", "%.7s", "123");
    NPF_TEST("", "%.7s", "");
    NPF_TEST("1234ab", "%.4s%.2s", "123456", "abcdef");
    NPF_TEST("123", "%.*s", 3, "123456");
    NPF_TEST("foo", "%.3s", "foobar");
#endif

#if (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    NPF_TEST("       six", "%10.3s", "sixAAAAAAAA");
    NPF_TEST("", "%.0s", "Hello testing");
    NPF_TEST("                    ", "%20.0s", "Hello testing");
    NPF_TEST("", "%.s", "Hello testing");
    NPF_TEST("                    ", "%20.s", "Hello testing");
#endif

    /* non-standard: malformed precision */
    NPF_TEST("%.4.2s", "%.4.2s", "123456");

    /* ===== signed int / %d / %i ===== */
    NPF_TEST("-2147483648", "%i", INT_MIN);
    NPF_TEST("0", "%i", 0);
    NPF_TEST("2147483647", "%i", INT_MAX);
    NPF_TEST("-1", "%+i", -1);
    NPF_TEST("+0", "%+i", 0);
    NPF_TEST("+1", "%+i", 1);
    NPF_TEST("1024", "%d", 1024);
    NPF_TEST("-1024", "%d", -1024);
    NPF_TEST("1024", "%i", 1024);
    NPF_TEST("-1024", "%i", -1024);
    NPF_TEST("0", "%i", 0);
    NPF_TEST("1234", "%i", 1234);
    NPF_TEST("32767", "%i", 32767);
    NPF_TEST("-32767", "%i", -32767);
    NPF_TEST("30", "%li", 30L);
    NPF_TEST("-2147483647", "%li", -2147483647L);
    NPF_TEST("2147483647", "%li", 2147483647L);

    /* space flag on signed */
    NPF_TEST(" 42", "% d", 42);
    NPF_TEST("-42", "% d", -42);
    NPF_TEST(" 1024", "% d", 1024);
    NPF_TEST("-1024", "% d", -1024);
    NPF_TEST(" 1024", "% i", 1024);
    NPF_TEST("-1024", "% i", -1024);
    NPF_TEST(" 0", "% d", 0);
    NPF_TEST(" 0", "% i", 0);

    /* + flag on signed */
    NPF_TEST("+42", "%+d", 42);
    NPF_TEST("-42", "%+d", -42);
    NPF_TEST("+1024", "%+d", 1024);
    NPF_TEST("-1024", "%+d", -1024);
    NPF_TEST("+1024", "%+i", 1024);
    NPF_TEST("-1024", "%+i", -1024);

    /* + overrides space (C standard) */
    NPF_TEST("+42", "%+ d", 42);
    NPF_TEST("+42", "% +d", 42);
    NPF_TEST("-42", "%+ d", -42);
    NPF_TEST("+0", "%+ d", 0);

#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 1
    NPF_TEST("-128", "%hhi", 128);
    NPF_TEST("0", "%hhd", 256);
    NPF_TEST("-1", "%hhd", 255);
    NPF_TEST("127", "%hhd", 127);
#if CHAR_MIN < 0
    NPF_TEST("127", "%hhd", CHAR_MAX);
    NPF_TEST("-128", "%hhd", CHAR_MIN);
#else
    NPF_TEST("-1", "%hhd", CHAR_MAX);
    NPF_TEST("0", "%hhd", CHAR_MIN);
#endif
    NPF_TEST("32767", "%hd", SHRT_MAX);
    NPF_TEST("-32768", "%hd", SHRT_MIN);
    /* 'hh' and 'h' convert the promoted int argument to signed char / short,
       even when the caller passes a value that doesn't fit. */
    NPF_TEST("0", "%hhi", INT_MIN);
    NPF_TEST("-1", "%hhi", INT_MAX);
    NPF_TEST("-1", "%hhi", (int)UINT_MAX);
    NPF_TEST("0", "%hi", INT_MIN);
    NPF_TEST("-1", "%hi", INT_MAX);
    NPF_TEST("-1", "%hi", (int)UINT_MAX);
    NPF_TEST("-32768", "%hi", 32768);
    NPF_TEST("-128", "%hhi", 0x7F00 + 128);
#endif

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("  -1", "% 4i", -1);
    NPF_TEST("   0", "% 4i", 0);
    NPF_TEST("   1", "% 4i", 1);
    NPF_TEST("  +1", "%+4i", 1);
    NPF_TEST("  +0", "%+4i", 0);
    NPF_TEST("  -1", "%+4i", -1);
    NPF_TEST("0001", "%04i", 1);
    NPF_TEST("0000", "%04i", 0);
    NPF_TEST("-001", "%04i", -1);
    NPF_TEST("+001", "%+04i", 1);

    /* space flag with field width */
    NPF_TEST("   42", "% 5d", 42);
    NPF_TEST("  -42", "% 5d", -42);
    NPF_TEST("             42", "% 15d", 42);
    NPF_TEST("            -42", "% 15d", -42);

    /* + flag with field width */
    NPF_TEST("  +42", "%+5d", 42);
    NPF_TEST("  -42", "%+5d", -42);
    NPF_TEST("            +42", "%+15d", 42);
    NPF_TEST("            -42", "%+15d", -42);

    /* 0 flag */
    NPF_TEST("42", "%0d", 42);
    NPF_TEST("42", "%0ld", 42L);
    NPF_TEST("-42", "%0d", -42);
    NPF_TEST("00042", "%05d", 42);
    NPF_TEST("-0042", "%05d", -42);
    NPF_TEST("000000000000042", "%015d", 42);
    NPF_TEST("-00000000000042", "%015d", -42);

    /* - flag */
    NPF_TEST("42", "%-d", 42);
    NPF_TEST("-42", "%-d", -42);
    NPF_TEST("42   ", "%-5d", 42);
    NPF_TEST("-42  ", "%-5d", -42);
    NPF_TEST("42             ", "%-15d", 42);
    NPF_TEST("-42            ", "%-15d", -42);

    /* - flag and non-standard 0 modifier */
    NPF_TEST("42", "%-0d", 42);
    NPF_TEST("-42", "%-0d", -42);
    NPF_TEST("42   ", "%-05d", 42);
    NPF_TEST("-42  ", "%-05d", -42);
    NPF_TEST("42             ", "%-015d", 42);
    NPF_TEST("-42            ", "%-015d", -42);
    NPF_TEST("42", "%0-d", 42);
    NPF_TEST("-42", "%0-d", -42);
    NPF_TEST("42   ", "%0-5d", 42);
    NPF_TEST("-42  ", "%0-5d", -42);
    NPF_TEST("42             ", "%0-15d", 42);
    NPF_TEST("-42            ", "%0-15d", -42);

    /* width */
    NPF_TEST("1024", "%1d", 1024);
    NPF_TEST("-1024", "%1d", -1024);
    NPF_TEST("1024", "%1i", 1024);
    NPF_TEST("-1024", "%1i", -1024);

    /* width 20 */
    NPF_TEST("                1024", "%20d", 1024);
    NPF_TEST("               -1024", "%20d", -1024);
    NPF_TEST("                1024", "%20i", 1024);
    NPF_TEST("               -1024", "%20i", -1024);
    NPF_TEST("                   0", "%20i", 0);

    /* width *20 */
    NPF_TEST("                1024", "%*d", 20, 1024);
    NPF_TEST("               -1024", "%*d", 20, -1024);
    NPF_TEST("                1024", "%*i", 20, 1024);
    NPF_TEST("               -1024", "%*i", 20, -1024);

    /* width -20 */
    NPF_TEST("1024                ", "%-20d", 1024);
    NPF_TEST("-1024               ", "%-20d", -1024);
    NPF_TEST("1024                ", "%-20i", 1024);
    NPF_TEST("-1024               ", "%-20i", -1024);

    /* width 0-20 */
    NPF_TEST("1024                ", "%0-20d", 1024);
    NPF_TEST("-1024               ", "%0-20d", -1024);
    NPF_TEST("1024                ", "%0-20i", 1024);
    NPF_TEST("-1024               ", "%0-20i", -1024);

    /* padding 20 */
    NPF_TEST("00000000000000001024", "%020d", 1024);
    NPF_TEST("-0000000000000001024", "%020d", -1024);
    NPF_TEST("00000000000000001024", "%020i", 1024);
    NPF_TEST("-0000000000000001024", "%020i", -1024);

    /* misc width/alignment */
    NPF_TEST("|    9| |9 | |    9|", "|%5d| |%-2d| |%5d|", 9, 9, 9);
    NPF_TEST("|   10| |10| |   10|", "|%5d| |%-2d| |%5d|", 10, 10, 10);
    NPF_TEST("|    9| |9           | |    9|", "|%5d| |%-12d| |%5d|", 9, 9, 9);
    NPF_TEST("|   10| |10          | |   10|", "|%5d| |%-12d| |%5d|", 10, 10, 10);

    /* padding neg numbers */
    NPF_TEST("-5", "% 1d", -5);
    NPF_TEST("-5", "% 2d", -5);
    NPF_TEST(" -5", "% 3d", -5);
    NPF_TEST("  -5", "% 4d", -5);
    NPF_TEST("-5", "%01d", -5);
    NPF_TEST("-5", "%02d", -5);
    NPF_TEST("-05", "%03d", -5);
    NPF_TEST("-005", "%04d", -5);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    /* # flag non-standard on d/i/u */
    NPF_TEST("00000000000000001024", "%#020d", 1024);
    NPF_TEST("-0000000000000001024", "%#020d", -1024);
    NPF_TEST("00000000000000001024", "%#020i", 1024);
    NPF_TEST("-0000000000000001024", "%#020i", -1024);
    NPF_TEST("                1024", "%#20d", 1024);
    NPF_TEST("               -1024", "%#20d", -1024);
    NPF_TEST("                1024", "%#20i", 1024);
    NPF_TEST("               -1024", "%#20i", -1024);
#endif
#endif /* NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS */

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("", "%.0i", 0);
    NPF_TEST("+", "%+.0i", 0);
    NPF_TEST("+01", "%+.2i", 1);
    NPF_TEST("+", "%+.0d", 0);
    NPF_TEST("", "%.d", 0);
    NPF_TEST("", "%.i", 0);
    NPF_TEST("1", "%.d", 1);
    NPF_TEST("00042", "%.5d", 42);
    NPF_TEST("-00042", "%.5d", -42);
    NPF_TEST("00042", "%.5i", 42);
    NPF_TEST("-00042", "%.5i", -42);
#endif

#if (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    NPF_TEST(" +01", "%+4.2i", 1);
    NPF_TEST(" 0", "%02.1d", 0);

    /* precision overrides 0 flag for integers */
    NPF_TEST("  042", "%05.3d", 42);
    NPF_TEST(" -042", "%05.3d", -42);
    NPF_TEST("  042", "%05.3i", 42);
    NPF_TEST(" -042", "%05.3i", -42);

    /* padding 20.5 */
    NPF_TEST("               01024", "%20.5d", 1024);
    NPF_TEST("              -01024", "%20.5d", -1024);
    NPF_TEST("               01024", "%20.5i", 1024);
    NPF_TEST("              -01024", "%20.5i", -1024);

    /* padding .20 */
    NPF_TEST("00000000000000001024", "%.20d", 1024);
    NPF_TEST("-00000000000000001024", "%.20d", -1024);
    NPF_TEST("00000000000000001024", "%.20i", 1024);
    NPF_TEST("-00000000000000001024", "%.20i", -1024);

    /* length tests */
    NPF_TEST("                1024", "%20.0d", 1024);
    NPF_TEST("               -1024", "%20.0d", -1024);
    NPF_TEST("                    ", "%20.d", 0);
    NPF_TEST("                1024", "%20.0i", 1024);
    NPF_TEST("               -1024", "%20.i", -1024);
    NPF_TEST("                    ", "%20.i", 0);
    NPF_TEST("     00004", "%10.5d", 4);
    NPF_TEST("00123               ", "%-20.5i", 123);

    /* non-standard */
    NPF_TEST("  ", "%02.0d", 0);
#endif

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST(" ", "% .0d", 0);
    NPF_TEST("1", "%.*d", -1, 1);
#endif

    /* extremal signed integer values */
    NPF_TEST("-2147483648", "%d", INT_MIN);
    NPF_TEST("2147483647", "%d", INT_MAX);
#if LONG_MAX == 2147483647L
    NPF_TEST("-2147483648", "%ld", LONG_MIN);
    NPF_TEST("2147483647", "%ld", LONG_MAX);
#else
    NPF_TEST("-9223372036854775808", "%ld", LONG_MIN);
    NPF_TEST("9223372036854775807", "%ld", LONG_MAX);
#endif

#if (NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1)
#if LLONG_MAX == 9223372036854775807ll
    NPF_TEST("9223372036854775807", "%lli", LLONG_MAX);
#else
    NPF_TEST("2147483647", "%lli", LLONG_MAX);
#endif

#if INTMAX_MAX == 9223372036854775807ll
    NPF_TEST("9223372036854775807", "%ji", INTMAX_MAX);
#else
    NPF_TEST("2147483647", "%ji", INTMAX_MAX);
#endif

/* SSIZE_MAX is POSIX, not C standard. Provide a fallback. */
#ifndef SSIZE_MAX
  #ifdef _MSC_VER
    #define SSIZE_MAX LONG_MAX
  #elif SIZE_MAX == 0xffffffffu
    #define SSIZE_MAX 2147483647
  #else
    #define SSIZE_MAX 9223372036854775807ll
  #endif
#endif

#if SSIZE_MAX == 2147483647
    NPF_TEST("2147483647", "%zi", SSIZE_MAX);
#else
    NPF_TEST("9223372036854775807", "%zi", SSIZE_MAX);
#endif

#if PTRDIFF_MAX == 9223372036854775807ll
    NPF_TEST("9223372036854775807", "%ti", PTRDIFF_MAX);
#else
    NPF_TEST("2147483647", "%ti", PTRDIFF_MAX);
#endif

    NPF_TEST("30", "%lli", 30LL);
    NPF_TEST("-9223372036854775807", "%lli", -9223372036854775807LL);
    NPF_TEST("9223372036854775807", "%lli", 9223372036854775807LL);
    NPF_TEST("-2147483647", "%ji", (intmax_t)-2147483647L);
#if LLONG_MAX == 9223372036854775807ll
    NPF_TEST("-9223372036854775808", "%lld", LLONG_MIN);
    NPF_TEST("9223372036854775807", "%lld", LLONG_MAX);
#else
    NPF_TEST("-2147483648", "%lld", LLONG_MIN);
    NPF_TEST("2147483647", "%lld", LLONG_MAX);
#endif
#endif /* NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS */

    /* ===== unsigned int ===== */
    NPF_TEST("0", "%u", 0);
    NPF_TEST("4294967295", "%u", UINT_MAX);
    NPF_TEST("0", "%+u", 0);
    NPF_TEST("1", "%+u", 1);
    NPF_TEST("1024", "%u", 1024);
    NPF_TEST("4294966272", "%u", 4294966272U);
    NPF_TEST("0", "%lu", 0UL);
    NPF_TEST("100000", "%lu", 100000L);
    NPF_TEST("4294967295", "%lu", 0xFFFFFFFFL);

    /* space/plus flag non-standard on unsigned */
    NPF_TEST("1024", "% u", 1024);
    NPF_TEST("4294966272", "% u", 4294966272U);
    NPF_TEST("1024", "%+u", 1024);
    NPF_TEST("4294966272", "%+u", 4294966272U);

#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 1
    NPF_TEST("0", "%hhu", 256u);
    NPF_TEST("13", "%hu", (1 << 21u) + 13u);
    NPF_TEST("255", "%hhu", (unsigned char)0xFFU);
    NPF_TEST("4660", "%hu", (unsigned short)0x1234u);
    NPF_TEST("255", "%hhu", (unsigned char)UCHAR_MAX);
    NPF_TEST("65535", "%hu", (unsigned short)USHRT_MAX);
    /* 'hh' and 'h' convert the promoted unsigned argument to unsigned char /
       unsigned short, even when the caller passes a value that doesn't fit. */
    NPF_TEST("0", "%hhu", INT_MIN);
    NPF_TEST("255", "%hhu", UINT_MAX);
    NPF_TEST("0", "%hu", INT_MIN);
    NPF_TEST("65535", "%hu", UINT_MAX);
    NPF_TEST("377", "%hho", UINT_MAX);
    NPF_TEST("177777", "%ho", UINT_MAX);
    NPF_TEST("ff", "%hhx", UINT_MAX);
    NPF_TEST("ffff", "%hx", UINT_MAX);
#endif

#if ULONG_MAX > UINT_MAX
    NPF_TEST("4294967296", "%lu", (unsigned long)UINT_MAX + 1u);
#endif

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("   1", "%+4u", 1);
    NPF_TEST("     0", "% 6u", 0);

    /* width */
    NPF_TEST("1024", "%1u", 1024);
    NPF_TEST("4294966272", "%1u", 4294966272U);

    /* width 20 */
    NPF_TEST("                1024", "%20u", 1024);
    NPF_TEST("          4294966272", "%20u", 4294966272U);

    /* width *20 */
    NPF_TEST("                1024", "%*u", 20, 1024);
    NPF_TEST("          4294966272", "%*u", 20, 4294966272U);

    /* width -20 */
    NPF_TEST("1024                ", "%-20u", 1024);
    NPF_TEST("4294966272          ", "%-20u", 4294966272U);

    /* width 0-20 */
    NPF_TEST("1024                ", "%0-20u", 1024);
    NPF_TEST("4294966272          ", "%0-20u", 4294966272U);

    /* padding 20 */
    NPF_TEST("00000000000000001024", "%020u", 1024);
    NPF_TEST("00000000004294966272", "%020u", 4294966272U);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("00000000000000001024", "%#020u", 1024);
    NPF_TEST("00000000004294966272", "%#020u", 4294966272U);
    NPF_TEST("                1024", "%#20u", 1024);
    NPF_TEST("          4294966272", "%#20u", 4294966272U);
#endif
#endif /* NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS */

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("", "%.0u", 0);
    NPF_TEST("", "%.u", 0);
    NPF_TEST("01", "%.2u", 1);
    NPF_TEST("00042", "%.5u", 42);

    /* padding .20 */
    NPF_TEST("00000000000000001024", "%.20u", 1024);
    NPF_TEST("00000000004294966272", "%.20u", 4294966272U);
#endif

#if (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    NPF_TEST("    0123", "%8.4u", 123);
    /* precision overrides 0 flag for unsigned */
    NPF_TEST("  00042", "%07.5u", 42);

    /* padding 20.5 */
    NPF_TEST("               01024", "%20.5u", 1024);
    NPF_TEST("          4294966272", "%20.5u", 4294966272U);

    /* length tests */
    NPF_TEST("                1024", "%20.u", 1024);
    NPF_TEST("          4294966272", "%20.0u", 4294966272U);
    NPF_TEST("                    ", "%20.u", 0U);

    /* non-standard */
    NPF_TEST("  ", "%02.0u", 0U);
#endif

#if ULONG_MAX == 4294967295UL
    NPF_TEST("4294967295", "%lu", ULONG_MAX);
#else
    NPF_TEST("18446744073709551615", "%lu", ULONG_MAX);
#endif

#if (NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1)
#if ULLONG_MAX == 18446744073709551615llu
    NPF_TEST("18446744073709551615", "%llu", ULLONG_MAX);
#else
    NPF_TEST("4294967295", "%llu", ULLONG_MAX);
#endif
#if UINTMAX_MAX == 18446744073709551615llu
    NPF_TEST("18446744073709551615", "%ju", UINTMAX_MAX);
#else
    NPF_TEST("4294967295", "%ju", UINTMAX_MAX);
#endif
#if SIZE_MAX == 18446744073709551615llu
    NPF_TEST("18446744073709551615", "%zu", SIZE_MAX);
    NPF_TEST("18446744073709551615", "%tu", SIZE_MAX);
#else
    NPF_TEST("4294967295", "%zu", SIZE_MAX);
    NPF_TEST("4294967295", "%tu", SIZE_MAX);
#endif

    NPF_TEST("281474976710656", "%llu", 281474976710656LLU);
    NPF_TEST("18446744073709551615", "%llu", 18446744073709551615LLU);
    NPF_TEST("2147483647", "%zu", (size_t)2147483647UL);
    NPF_TEST("2147483647", "%zd", (size_t)2147483647UL);
    NPF_TEST("-2147483647", "%zi", (npf_ssize_t)-2147483647L);
    {
        char ptrdiff_buf[11];
        NPF_TEST("a", "%tx", &ptrdiff_buf[10] - &ptrdiff_buf[0]);
    }

#endif /* NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS */

    /* ===== octal ===== */
    NPF_TEST("0", "%o", 0);
    NPF_TEST("37777777777", "%o", UINT_MAX);
    NPF_TEST("777", "%o", 511);
    NPF_TEST("37777777001", "%o", 4294966785U);
    NPF_TEST("165140", "%o", 60000);
    NPF_TEST("57060516", "%lo", 12345678L);

    /* space/plus flag non-standard on octal */
    NPF_TEST("777", "% o", 511);
    NPF_TEST("37777777001", "% o", 4294966785U);
    NPF_TEST("777", "%+o", 511);
    NPF_TEST("37777777001", "%+o", 4294966785U);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0", "%#o", 0);
    NPF_TEST("01", "%#o", 1);
    NPF_TEST("010", "%#o", 8);
    NPF_TEST("0377", "%#o", 255);
    NPF_TEST("0777", "%#o", 511);
#endif

#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 1
    NPF_TEST("17", "%ho", (1 << 29u) + 15u);
    NPF_TEST("2", "%hho", 258u);
#endif

#if ULONG_MAX > UINT_MAX
    NPF_TEST("40000000000", "%lo", (unsigned long)UINT_MAX + 1u);
#endif

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("      2322", "%10o", 1234);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("     02322", "%#10o", 1234);
#endif
    NPF_TEST("0001", "%04o", 1);
    NPF_TEST("0000", "%04o", 0);
    NPF_TEST("0", "%+o", 0);
    NPF_TEST("1", "%+o", 1);
    NPF_TEST("   1", "%+4o", 1);
    NPF_TEST("     1", "% 6o", 1);

    /* width */
    NPF_TEST("777", "%1o", 511);
    NPF_TEST("37777777001", "%1o", 4294966785U);

    /* width 20 */
    NPF_TEST("                 777", "%20o", 511);
    NPF_TEST("         37777777001", "%20o", 4294966785U);

    /* width *20 */
    NPF_TEST("                 777", "%*o", 20, 511);
    NPF_TEST("         37777777001", "%*o", 20, 4294966785U);

    /* width -20 */
    NPF_TEST("777                 ", "%-20o", 511);
    NPF_TEST("37777777001         ", "%-20o", 4294966785U);

    /* width 0-20 */
    NPF_TEST("777                 ", "%0-20o", 511);
    NPF_TEST("37777777001         ", "%0-20o", 4294966785U);

    /* padding 20 */
    NPF_TEST("00000000000000000777", "%020o", 511);
    NPF_TEST("00000000037777777001", "%020o", 4294966785U);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    /* # flag with field width */
    NPF_TEST("0", "%#0o", 0);
    NPF_TEST("   0", "%#4o", 0);
    NPF_TEST("01", "%#0o", 1);
    NPF_TEST("  01", "%#4o", 1);
    NPF_TEST("01001", "%#04o", 01001);

    /* padding #020 */
    NPF_TEST("00000000000000000777", "%#020o", 511);
    NPF_TEST("00000000037777777001", "%#020o", 4294966785U);

    /* padding #20 */
    NPF_TEST("                0777", "%#20o", 511);
    NPF_TEST("        037777777001", "%#20o", 4294966785U);
#endif
#endif /* NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS */

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("", "%.0o", 0);
    NPF_TEST("", "%.o", 0);
    NPF_TEST("00777", "%.5o", 511);
    NPF_TEST("00001", "%.5o", 1);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0", "%#.0o", 0);
    NPF_TEST("0", "%#.1o", 0);
    NPF_TEST("0000", "%#.4o", 0);
    NPF_TEST("01", "%#.0o", 1);
    NPF_TEST("01", "%#.1o", 1);
    NPF_TEST("0001", "%#.4o", 1);
#endif

    /* padding .20 */
    NPF_TEST("00000000000000000777", "%.20o", 511);
    NPF_TEST("00000000037777777001", "%.20o", 4294966785U);
#endif

#if (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    /* padding 20.5 */
    NPF_TEST("               00777", "%20.5o", 511);
    NPF_TEST("         37777777001", "%20.5o", 4294966785U);

    /* length tests */
    NPF_TEST("                 777", "%20.o", 511);
    NPF_TEST("         37777777001", "%20.0o", 4294966785U);
    NPF_TEST("                    ", "%20.o", 0U);
#endif

#if (NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1)
#if ULLONG_MAX == 01777777777777777777777llu
    NPF_TEST("1777777777777777777777", "%llo", ULLONG_MAX);
#else
    NPF_TEST("37777777777", "%llo", ULLONG_MAX);
#endif

#if UINTMAX_MAX == 01777777777777777777777llu
    NPF_TEST("1777777777777777777777", "%jo", UINTMAX_MAX);
#else
    NPF_TEST("37777777777", "%jo", UINTMAX_MAX);
#endif

#if SIZE_MAX == 01777777777777777777777llu
    NPF_TEST("1777777777777777777777", "%zo", SIZE_MAX);
    NPF_TEST("1777777777777777777777", "%to", SIZE_MAX);
#else
    NPF_TEST("37777777777", "%zo", SIZE_MAX);
    NPF_TEST("37777777777", "%to", SIZE_MAX);
#endif

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0", "%#llo", (long long)0);
    NPF_TEST("01", "%#llo", (long long)1);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("0", "%#0llo", (long long)0);
    NPF_TEST("   0", "%#4llo", (long long)0);
    NPF_TEST("01", "%#0llo", (long long)1);
    NPF_TEST("  01", "%#4llo", (long long)1);
    NPF_TEST("01001", "%#04llo", (long long)01001);
#endif
#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("0", "%#.0llo", (long long)0);
    NPF_TEST("0", "%#.1llo", (long long)0);
    NPF_TEST("0000", "%#.4llo", (long long)0);
    NPF_TEST("01", "%#.0llo", (long long)1);
    NPF_TEST("01", "%#.1llo", (long long)1);
    NPF_TEST("0001", "%#.4llo", (long long)1);
#endif
#endif /* NANOPRINTF_USE_ALT_FORM_FLAG */
#endif /* NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS */

    /* ===== hex ===== */
    NPF_TEST("0", "%x", 0);
    NPF_TEST("12345678", "%x", 0x12345678);
    NPF_TEST("ffffffff", "%x", UINT_MAX);
    NPF_TEST("0", "%X", 0);
    NPF_TEST("90ABCDEF", "%X", 0x90ABCDEF);
    NPF_TEST("FFFFFFFF", "%X", UINT_MAX);
    NPF_TEST("0", "%+x", 0);
    NPF_TEST("1", "%+x", 1);
    NPF_TEST("1234abcd", "%x", 305441741);
    NPF_TEST("edcb5433", "%x", 3989525555U);
    NPF_TEST("1234ABCD", "%X", 305441741);
    NPF_TEST("EDCB5433", "%X", 3989525555U);
    NPF_TEST("12345678", "%lx", 0x12345678L);
    NPF_TEST("abcdefab", "%lx", 0xabcdefabL);
    NPF_TEST("ABCDEFAB", "%lX", 0xabcdefabL);

    /* space/plus flag non-standard on hex */
    NPF_TEST("1234abcd", "% x", 305441741);
    NPF_TEST("edcb5433", "% x", 3989525555U);
    NPF_TEST("1234ABCD", "% X", 305441741);
    NPF_TEST("EDCB5433", "% X", 3989525555U);
    NPF_TEST("1234abcd", "%+x", 305441741);
    NPF_TEST("edcb5433", "%+x", 3989525555U);
    NPF_TEST("1234ABCD", "%+X", 305441741);
    NPF_TEST("EDCB5433", "%+X", 3989525555U);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0", "%#x", 0);
    NPF_TEST("0", "%#X", 0);
    NPF_TEST("0x1", "%#x", 1);
    NPF_TEST("0xff", "%#x", 255);
    NPF_TEST("0X1", "%#X", 1);
    NPF_TEST("0XFF", "%#X", 255);
    NPF_TEST("0xffffffff", "%#x", UINT_MAX);
    NPF_TEST("0XFFFFFFFF", "%#X", UINT_MAX);
#endif

#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 1
    NPF_TEST("7b", "%hx", (1 << 26u) + 123u);
    NPF_TEST("b", "%hhx", 256u + 0xb);
#endif

#if ULONG_MAX > UINT_MAX
    NPF_TEST("100000000", "%lx", (unsigned long)UINT_MAX + 1u);
#endif

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("      1234", "%10x", 0x1234);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("    0x1234", "%#10x", 0x1234);
    NPF_TEST("0x1001", "%#04x", 0x1001);
#endif
    NPF_TEST("0001", "%04u", 1);
    NPF_TEST("0000", "%04u", 0);
    NPF_TEST("     0", "% 6x", 0);
    NPF_TEST("     1", "% 6x", 1);

    /* width */
    NPF_TEST("1234abcd", "%1x", 305441741);
    NPF_TEST("edcb5433", "%1x", 3989525555U);
    NPF_TEST("1234ABCD", "%1X", 305441741);
    NPF_TEST("EDCB5433", "%1X", 3989525555U);

    /* width 20 */
    NPF_TEST("            1234abcd", "%20x", 305441741);
    NPF_TEST("            edcb5433", "%20x", 3989525555U);
    NPF_TEST("            1234ABCD", "%20X", 305441741);
    NPF_TEST("            EDCB5433", "%20X", 3989525555U);
    NPF_TEST("                   0", "%20X", 0);
    NPF_TEST("                   0", "%20X", 0U);

    /* width *20 */
    NPF_TEST("            1234abcd", "%*x", 20, 305441741);
    NPF_TEST("            edcb5433", "%*x", 20, 3989525555U);
    NPF_TEST("            1234ABCD", "%*X", 20, 305441741);
    NPF_TEST("            EDCB5433", "%*X", 20, 3989525555U);

    /* width -20 */
    NPF_TEST("1234abcd            ", "%-20x", 305441741);
    NPF_TEST("edcb5433            ", "%-20x", 3989525555U);
    NPF_TEST("1234ABCD            ", "%-20X", 305441741);
    NPF_TEST("EDCB5433            ", "%-20X", 3989525555U);

    /* width 0-20 */
    NPF_TEST("1234abcd            ", "%0-20x", 305441741);
    NPF_TEST("edcb5433            ", "%0-20x", 3989525555U);
    NPF_TEST("1234ABCD            ", "%0-20X", 305441741);
    NPF_TEST("EDCB5433            ", "%0-20X", 3989525555U);

    /* padding 20 */
    NPF_TEST("0000000000001234abcd", "%020x", 305441741);
    NPF_TEST("000000000000edcb5433", "%020x", 3989525555U);
    NPF_TEST("0000000000001234ABCD", "%020X", 305441741);
    NPF_TEST("000000000000EDCB5433", "%020X", 3989525555U);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    /* padding #020 */
    NPF_TEST("0x00000000001234abcd", "%#020x", 305441741);
    NPF_TEST("0x0000000000edcb5433", "%#020x", 3989525555U);
    NPF_TEST("0X00000000001234ABCD", "%#020X", 305441741);
    NPF_TEST("0X0000000000EDCB5433", "%#020X", 3989525555U);

    /* padding #20 */
    NPF_TEST("          0x1234abcd", "%#20x", 305441741);
    NPF_TEST("          0xedcb5433", "%#20x", 3989525555U);
    NPF_TEST("          0X1234ABCD", "%#20X", 305441741);
    NPF_TEST("          0XEDCB5433", "%#20X", 3989525555U);
#endif

#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
    NPF_TEST("                   0", "%20llX", 0ULL);
#endif
#endif /* NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS */

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("", "%.0x", 0);
    NPF_TEST("", "%.0X", 0);
    NPF_TEST("", "%.x", 0);
    NPF_TEST("", "%.X", 0);
    NPF_TEST("000ff", "%.5x", 255);
    NPF_TEST("000FF", "%.5X", 255);
    NPF_TEST("00001", "%.5x", 1);
    NPF_TEST("00001", "%.5X", 1);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("", "%#.0X", 0);
    NPF_TEST("", "%#.0x", 0);
    NPF_TEST("0x0000614e", "%#.8x", 0x614e);
#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
    NPF_TEST("", "%#.0llx", (long long)0);
    NPF_TEST("0x0000614e", "%#.8llx", (long long)0x614e);
#endif
#endif

    /* padding .20 */
    NPF_TEST("0000000000001234abcd", "%.20x", 305441741);
    NPF_TEST("000000000000edcb5433", "%.20x", 3989525555U);
    NPF_TEST("0000000000001234ABCD", "%.20X", 305441741);
    NPF_TEST("000000000000EDCB5433", "%.20X", 3989525555U);
#endif

#if (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    /* padding 20.5 */
    NPF_TEST("            1234abcd", "%20.5x", 305441741);
    NPF_TEST("          00edcb5433", "%20.10x", 3989525555U);
    NPF_TEST("            1234ABCD", "%20.5X", 305441741);
    NPF_TEST("          00EDCB5433", "%20.10X", 3989525555U);

    /* length tests */
    NPF_TEST("            1234abcd", "%20.x", 305441741);
    NPF_TEST("                                          1234abcd", "%50.x", 305441741);
    NPF_TEST("                                          1234abcd     12345", "%50.x%10.u", 305441741, 12345);
    NPF_TEST("            edcb5433", "%20.0x", 3989525555U);
    NPF_TEST("                    ", "%20.x", 0U);
    NPF_TEST("            1234ABCD", "%20.X", 305441741);
    NPF_TEST("            EDCB5433", "%20.0X", 3989525555U);
    NPF_TEST("                    ", "%20.X", 0U);
#endif

#if (NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1)
#if ULLONG_MAX == 0xffffffffffffffffllu
    NPF_TEST("ffffffffffffffff", "%llx", ULLONG_MAX);
#else
    NPF_TEST("ffffffff", "%llx", ULLONG_MAX);
#endif

#if UINTMAX_MAX == 0xffffffffffffffffllu
    NPF_TEST("ffffffffffffffff", "%jx", UINTMAX_MAX);
#else
    NPF_TEST("ffffffff", "%jx", UINTMAX_MAX);
#endif

#if SIZE_MAX == 0xffffffffffffffffllu
    NPF_TEST("ffffffffffffffff", "%zx", SIZE_MAX);
    NPF_TEST("ffffffffffffffff", "%tx", SIZE_MAX);
#else
    NPF_TEST("ffffffff", "%zx", SIZE_MAX);
    NPF_TEST("ffffffff", "%tx", SIZE_MAX);
#endif

    NPF_TEST("1234567891234567", "%llx", 0x1234567891234567LLU);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("0x1001", "%#04llx", (long long)0x1001);
#endif
#endif
#endif /* NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS */

    /* ===== binary ===== */
#if NANOPRINTF_USE_BINARY_FORMAT_SPECIFIERS == 1
    NPF_TEST("0", "%b", 0);
    NPF_TEST("1", "%b", 1);
    NPF_TEST("101", "%b", 5);
    NPF_TEST("11111111", "%b", 255);
    NPF_TEST("1110101001100000", "%b", 60000);
    NPF_TEST("101111000110000101001110", "%lb", 12345678L);
    NPF_TEST("11111111111111111111111111111111", "%b", UINT_MAX);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0", "%#b", 0);
    NPF_TEST("0b1", "%#b", 1);
    NPF_TEST("0b101", "%#b", 5);
    NPF_TEST("0b110", "%#b", 6);
    NPF_TEST("0b11111111", "%#b", 255);
#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
    NPF_TEST("0b110", "%#llb", (long long)6);
#endif
#endif

#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 1
    NPF_TEST("11111111", "%hhb", 0xFFu);
    NPF_TEST("0", "%hhb", 256u);
    NPF_TEST("1111111111111111", "%hb", 0xFFFFu);
    NPF_TEST("11111111", "%hhb", UINT_MAX);
    NPF_TEST("1111111111111111", "%hb", UINT_MAX);
#endif

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("       101", "%10b", 5);
    NPF_TEST("101       ", "%-10b", 5);
    NPF_TEST("0000000101", "%010b", 5);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("     0b101", "%#10b", 5);
    NPF_TEST("0b101     ", "%#-10b", 5);
    NPF_TEST("0b00000101", "%#010b", 5);
#endif
#endif

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("", "%.0b", 0);
    NPF_TEST("1", "%.0b", 1);
    NPF_TEST("00000101", "%.8b", 5);
    NPF_TEST("00000001", "%.8b", 1);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("", "%#.0b", 0);
    NPF_TEST("0b00000101", "%#.8b", 5);
#endif
#endif

#if (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    NPF_TEST("  00000101", "%10.8b", 5);
    NPF_TEST("00000101  ", "%-10.8b", 5);
    /* C23 7.23.6.1p6: a precision makes b and B ignore the '0' flag */
    NPF_TEST("     101", "%08.3b", 5);
    NPF_TEST("     ", "%05.0b", 0);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("     0b101", "%#010.3b", 5);
#endif
#endif

#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
    NPF_TEST("101", "%llb", 5ULL);
#endif
#endif

    /* ===== pointer ===== */
#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
  #if UINTPTR_MAX > 0xffffffffu
    NPF_TEST("0000000000001234", "%p", (void *)0x1234u);
    NPF_TEST("0000000012345678", "%p", (void *)0x12345678u);
    NPF_TEST("0000000012345678-000000007edcba98", "%p-%p",
        (void *)0x12345678u, (void *)0x7edcba98u);
    NPF_TEST("00000000ffffffff", "%p", (void *)(uintptr_t)0xffffffffu);
    NPF_TEST("0000000000000000", "%p", (void *)0);
  #else
    NPF_TEST("00001234", "%p", (void *)0x1234u);
    NPF_TEST("12345678", "%p", (void *)0x12345678u);
    NPF_TEST("12345678-7edcba98", "%p-%p",
        (void *)0x12345678u, (void *)0x7edcba98u);
    NPF_TEST("ffffffff", "%p", (void *)(uintptr_t)0xffffffffu);
    NPF_TEST("00000000", "%p", (void *)0);
  #endif
#else
    NPF_TEST("1234", "%p", (void *)0x1234u);
    NPF_TEST("12345678", "%p", (void *)0x12345678u);
    NPF_TEST("12345678-7edcba98", "%p-%p",
        (void *)0x12345678u, (void *)0x7edcba98u);
    NPF_TEST("ffffffff", "%p", (void *)(uintptr_t)0xffffffffu);
    NPF_TEST("0", "%p", (void *)0);
#endif

    /* ===== writeback ===== */
#if NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS == 1
    { int wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "%n", &wb);
      NPF_TEST_WB(0, wb); }
    { int wb = -1;
      npf_pprintf(npf_test_null_putc, 0, " %n", &wb);
      NPF_TEST_WB(1, wb); }
    { int wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "  %n", &wb);
      NPF_TEST_WB(2, wb); }
    { int wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "%s%n", "abcd", &wb);
      NPF_TEST_WB(4, wb); }
    { int wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "%u%s%n", 0, "abcd", &wb);
      NPF_TEST_WB(5, wb); }

    /* An argument behind %n. A writeback that failed to consume its own pointer
       would leave every later conversion reading the wrong slot. */
    { int wb = -1;
      NPF_TEST("abcd1234", "%s%n%i", "abcd", &wb, 1234);
      NPF_TEST_WB(4, wb); }

    /* The writeback stores through the modifier's type, so nothing on either side
       of the target may move. volatile is what keeps the guard reads, which can
       only fail on UB, from being folded away. */
    { struct { volatile int lo; int wb; volatile int hi; } g;
      g.lo = -1; g.wb = -1; g.hi = -1;
      npf_pprintf(npf_test_null_putc, 0, "1234%n", &g.wb);
      NPF_TEST_WB(4, g.wb); NPF_TEST_WB(-1, g.lo); NPF_TEST_WB(-1, g.hi); }

    /* snprintf writeback */
    { char wbbuf[100]; int wb = 1234;
      npf_snprintf(wbbuf, sizeof(wbbuf), "%n", &wb);
      NPF_TEST_WB(0, wb); }
    { char wbbuf[100]; int wb = 1234;
      npf_snprintf(wbbuf, sizeof(wbbuf), "foo%nbar", &wb);
      NPF_TEST_WB(3, wb);
      NPF_TEST("foobar", "foo%nbar", &wb); }

    /* writeback long */
    { long wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "1234567%ln", &wb);
      NPF_TEST_WB(7, wb); }

#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 1
    /* writeback short */
    { short wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "1234%hn", &wb);
      NPF_TEST_WB(4, wb); }
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    /* writeback truncates to the modifier's type, like the value conversions:
       a count of 200 wraps to -56 in a signed char */
    { signed char wb = 0;
      npf_pprintf(npf_test_null_putc, 0, "%200d%hhn", 0, &wb);
      NPF_TEST_WB(-56, wb); }
#endif
    /* writeback char */
    { signed char wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "1234567%hhn", &wb);
      NPF_TEST_WB(7, wb); }

    /* A store wider than the modifier's type would run into the bytes behind the
       target. An array rather than neighboring members so that no padding can
       absorb it, and volatile so the guard reads survive. */
    { signed char wb[4]; signed char volatile *v = wb;
      wb[0] = -1; wb[1] = -1; wb[2] = -1; wb[3] = -1;
      npf_pprintf(npf_test_null_putc, 0, "1234%hhn", &wb[0]);
      NPF_TEST_WB(4, v[0]);
      NPF_TEST_WB(-1, v[1]); NPF_TEST_WB(-1, v[2]); NPF_TEST_WB(-1, v[3]); }
#endif

#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
    /* writeback long long */
    { long long wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "12345678%lln", &wb);
      NPF_TEST_WB(8, wb); }
    /* writeback intmax_t */
    { intmax_t wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "12345678%jn", &wb);
      NPF_TEST_WB(8, wb); }
    /* writeback size_t (via intmax_t) */
    { intmax_t wb = 100000;
      npf_pprintf(npf_test_null_putc, 0, "12345678%zn", &wb);
      NPF_TEST_WB(8, wb); }
    /* writeback ptrdiff_t */
    { ptrdiff_t wb = -1;
      npf_pprintf(npf_test_null_putc, 0, "12345678%tn", &wb);
      NPF_TEST_WB(8, wb); }
#endif
#endif /* NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS */

    /* ===== fixed-width length modifiers ===== */
#if NANOPRINTF_USE_FIXED_WIDTH_FORMAT_SPECIFIERS == 1
    /* 'wN' selects int_leastN_t / uint_leastN_t, which is the same type as
       intN_t / uintN_t wherever the exact-width type exists. Those are exactly N
       bits wide, so on the CHAR_BIT == 8 targets this file already assumes for
       'hh' and 'h', the promoted argument truncates to a written-out value. */
    NPF_TEST("0", "%w8d", 0);
    NPF_TEST("127", "%w8d", 127);
    NPF_TEST("-128", "%w8d", 128);
    NPF_TEST("-1", "%w8d", 255);
    NPF_TEST("0", "%w8d", 256);
    NPF_TEST("44", "%w8i", 300);
    NPF_TEST("-1", "%w8i", -1);
    NPF_TEST("-1", "%w8i", INT_MAX);
    NPF_TEST("0", "%w8i", INT_MIN);
    NPF_TEST("255", "%w8u", 255u);
    NPF_TEST("0", "%w8u", 256u);
    NPF_TEST("255", "%w8u", UINT_MAX);
    NPF_TEST("ff", "%w8x", UINT_MAX);
    NPF_TEST("FF", "%w8X", UINT_MAX);
    NPF_TEST("377", "%w8o", UINT_MAX);

    NPF_TEST("0", "%w16d", 0);
    NPF_TEST("32767", "%w16d", 32767);
    NPF_TEST("-32768", "%w16d", 32768);
    NPF_TEST("-1", "%w16d", 65535);
    NPF_TEST("0", "%w16d", 65536);
    NPF_TEST("-1", "%w16i", INT_MAX);
    NPF_TEST("65535", "%w16u", 65535u);
    NPF_TEST("0", "%w16u", 65536u);
    NPF_TEST("65535", "%w16u", UINT_MAX);
    NPF_TEST("ffff", "%w16x", UINT_MAX);
    NPF_TEST("177777", "%w16o", UINT_MAX);

    NPF_TEST("0", "%w32d", (int32_t)0);
    NPF_TEST("-1", "%w32d", (int32_t)-1);
    NPF_TEST("2147483647", "%w32d", (int32_t)INT32_MAX);
    NPF_TEST("-2147483648", "%w32d", (int32_t)INT32_MIN);
    NPF_TEST("4294967295", "%w32u", (uint32_t)UINT32_MAX);
    NPF_TEST("ffffffff", "%w32x", (uint32_t)UINT32_MAX);
    NPF_TEST("37777777777", "%w32o", (uint32_t)UINT32_MAX);

#if NPF_W_BITS_MAX == 64
    NPF_TEST("-1", "%w64d", (int64_t)-1);
    NPF_TEST("9223372036854775807", "%w64d", (int64_t)INT64_MAX);
    NPF_TEST("-9223372036854775808", "%w64d", (int64_t)INT64_MIN);
    NPF_TEST("18446744073709551615", "%w64u", (uint64_t)UINT64_MAX);
    NPF_TEST("ffffffffffffffff", "%w64x", (uint64_t)UINT64_MAX);
#endif

#if NANOPRINTF_USE_BINARY_FORMAT_SPECIFIERS == 1
    NPF_TEST("11111111", "%w8b", UINT_MAX);
    NPF_TEST("1111111111111111", "%w16b", UINT_MAX);
    NPF_TEST("11111111111111111111111111111111", "%w32b", (uint32_t)UINT32_MAX);
    NPF_TEST("11111111", "%w8B", UINT_MAX);
    NPF_TEST("101", "%wf8b", (uint_fast8_t)5);
#endif

    /* the return value counts the converted length, not the specifier's */
    NPF_TEST_RET(2, "%w8d", 42);
    NPF_TEST_RET(3, "%w8d", 200);   /* (int8_t)200 == -56 */
    NPF_TEST_RET(3, "%w16u", 65535u + 1u + 999u);

    /* The minimum-width and fastest-minimum-width types are only guaranteed to
       be at least N bits, so these expectations are built from the value. Every
       one goes through the widest value the type can hold, which is what catches
       a length modifier that reads the wrong number of bytes back out. */
#define NPF_TEST_WS(fmt, type, val) do { \
      type npf_ws_v = (type)(val); \
      char npf_ws_exp[32]; \
      snprintf(npf_ws_exp, sizeof(npf_ws_exp), "%lld", (long long)npf_ws_v); \
      NPF_TEST_DYN(npf_ws_exp, fmt, npf_ws_v); \
    } while (0)

#define NPF_TEST_WU(fmt, sys_fmt, type, val) do { \
      type npf_wu_v = (type)(val); \
      char npf_wu_exp[32]; \
      snprintf(npf_wu_exp, sizeof(npf_wu_exp), sys_fmt, (unsigned long long)npf_wu_v); \
      NPF_TEST_DYN(npf_wu_exp, fmt, npf_wu_v); \
    } while (0)

    NPF_TEST_WS("%w8d", int_least8_t, INT_LEAST8_MAX);
    NPF_TEST_WS("%w8d", int_least8_t, INT_LEAST8_MIN);
    NPF_TEST_WS("%w8i", int_least8_t, -1);
    NPF_TEST_WU("%w8u", "%llu", uint_least8_t, UINT_LEAST8_MAX);
    NPF_TEST_WU("%w8x", "%llx", uint_least8_t, UINT_LEAST8_MAX);
    NPF_TEST_WS("%w16d", int_least16_t, INT_LEAST16_MAX);
    NPF_TEST_WS("%w16d", int_least16_t, INT_LEAST16_MIN);
    NPF_TEST_WU("%w16u", "%llu", uint_least16_t, UINT_LEAST16_MAX);
    NPF_TEST_WS("%w32d", int_least32_t, INT_LEAST32_MAX);
    NPF_TEST_WS("%w32d", int_least32_t, INT_LEAST32_MIN);
    NPF_TEST_WU("%w32u", "%llu", uint_least32_t, UINT_LEAST32_MAX);
    NPF_TEST_WU("%w32X", "%llX", uint_least32_t, UINT_LEAST32_MAX);

    NPF_TEST_WS("%wf8d", int_fast8_t, 0);
    NPF_TEST_WS("%wf8d", int_fast8_t, -1);
    NPF_TEST_WS("%wf8d", int_fast8_t, INT_FAST8_MAX);
    NPF_TEST_WS("%wf8d", int_fast8_t, INT_FAST8_MIN);
    NPF_TEST_WU("%wf8u", "%llu", uint_fast8_t, UINT_FAST8_MAX);
    NPF_TEST_WU("%wf8x", "%llx", uint_fast8_t, UINT_FAST8_MAX);
    NPF_TEST_WU("%wf8o", "%llo", uint_fast8_t, UINT_FAST8_MAX);
    NPF_TEST_WS("%wf16d", int_fast16_t, -1);
    NPF_TEST_WS("%wf16d", int_fast16_t, INT_FAST16_MAX);
    NPF_TEST_WS("%wf16d", int_fast16_t, INT_FAST16_MIN);
    NPF_TEST_WU("%wf16u", "%llu", uint_fast16_t, UINT_FAST16_MAX);
    NPF_TEST_WU("%wf16X", "%llX", uint_fast16_t, UINT_FAST16_MAX);
    NPF_TEST_WS("%wf32d", int_fast32_t, -1);
    NPF_TEST_WS("%wf32d", int_fast32_t, INT_FAST32_MAX);
    NPF_TEST_WS("%wf32d", int_fast32_t, INT_FAST32_MIN);
    NPF_TEST_WU("%wf32u", "%llu", uint_fast32_t, UINT_FAST32_MAX);
    NPF_TEST_WU("%wf32o", "%llo", uint_fast32_t, UINT_FAST32_MAX);
#if NPF_W_BITS_MAX == 64
    NPF_TEST_WS("%w64d", int_least64_t, INT_LEAST64_MAX);
    NPF_TEST_WS("%w64d", int_least64_t, INT_LEAST64_MIN);
    NPF_TEST_WU("%w64u", "%llu", uint_least64_t, UINT_LEAST64_MAX);
    NPF_TEST_WS("%wf64d", int_fast64_t, -1);
    NPF_TEST_WS("%wf64d", int_fast64_t, INT_FAST64_MAX);
    NPF_TEST_WS("%wf64d", int_fast64_t, INT_FAST64_MIN);
    NPF_TEST_WU("%wf64u", "%llu", uint_fast64_t, UINT_FAST64_MAX);
    NPF_TEST_WU("%wf64x", "%llx", uint_fast64_t, UINT_FAST64_MAX);
#endif
#undef NPF_TEST_WS
#undef NPF_TEST_WU

    /* A modifier that resolved to the wrong width would read the wrong number of
       bytes and leave the rest of the argument list misaligned, so every width is
       also run with a second conversion behind it. */
    NPF_TEST("42|7", "%w8d|%d", 42, 7);
    NPF_TEST("42|7", "%w16d|%d", 42, 7);
    NPF_TEST("42|7", "%w32d|%d", (int32_t)42, 7);
    NPF_TEST("42|7", "%wf8d|%d", (int_fast8_t)42, 7);
    NPF_TEST("42|7", "%wf16d|%d", (int_fast16_t)42, 7);
    NPF_TEST("42|7", "%wf32d|%d", (int_fast32_t)42, 7);
#if NPF_W_BITS_MAX == 64
    NPF_TEST("42|7", "%w64d|%d", (int64_t)42, 7);
    NPF_TEST("42|7", "%wf64d|%d", (int_fast64_t)42, 7);
    NPF_TEST("1|2|3|4|5", "%w8d|%w16d|%w32d|%w64d|%d",
             1, 2, (int32_t)3, (int64_t)4, 5);
#else
    NPF_TEST("1|2|3|4", "%w8d|%w16d|%w32d|%d", 1, 2, (int32_t)3, 4);
#endif
    /* mixed with the classic modifiers, which share the same extraction paths */
    NPF_TEST("1|2|3|4", "%w8d|%hhd|%w16d|%hd", 1, 2, 3, 4);

    /* Truncation of the promoted argument. The expectation comes from the type,
       so these hold on a target where int_leastN_t is wider than N bits (any
       CHAR_BIT other than 8) as well. Skipped where the type is wider than int,
       since then the argument would not be an int in the first place.

       The preprocessor draws that line, from the type's maximum rather than its
       sizeof: a signed type is no wider than int exactly when its maximum fits in
       INT_MAX. An `if` over the sizeof would say the same thing, but a condition
       the compiler can fold is what MSVC's C4127 objects to, and C has no
       `if constexpr` to say "yes, on purpose" with. */
#define NPF_TEST_WPROMO(fmt, type, raw) do { \
      char npf_wp_exp[32]; \
      snprintf(npf_wp_exp, sizeof(npf_wp_exp), "%lld", (long long)(type)(raw)); \
      NPF_TEST_DYN(npf_wp_exp, fmt, (int)(raw)); \
    } while (0)

#if INT_LEAST8_MAX <= INT_MAX
    NPF_TEST_WPROMO("%w8d", int_least8_t, 0);
    NPF_TEST_WPROMO("%w8d", int_least8_t, 127);
    NPF_TEST_WPROMO("%w8d", int_least8_t, 128);
    NPF_TEST_WPROMO("%w8d", int_least8_t, 255);
    NPF_TEST_WPROMO("%w8d", int_least8_t, 256);
    NPF_TEST_WPROMO("%w8d", int_least8_t, 300);
    NPF_TEST_WPROMO("%w8d", int_least8_t, -1);
    NPF_TEST_WPROMO("%w8i", int_least8_t, INT_MAX);
    NPF_TEST_WPROMO("%w8i", int_least8_t, INT_MIN);
#endif
#if INT_LEAST16_MAX <= INT_MAX
    NPF_TEST_WPROMO("%w16d", int_least16_t, 32767);
    NPF_TEST_WPROMO("%w16d", int_least16_t, 32768);
    NPF_TEST_WPROMO("%w16d", int_least16_t, 65535);
    NPF_TEST_WPROMO("%w16d", int_least16_t, 65536);
    NPF_TEST_WPROMO("%w16i", int_least16_t, INT_MAX);
#endif
#if INT_FAST8_MAX <= INT_MAX
    NPF_TEST_WPROMO("%wf8d", int_fast8_t, 300);
    NPF_TEST_WPROMO("%wf8d", int_fast8_t, -1);
#endif
#if INT_FAST16_MAX <= INT_MAX
    NPF_TEST_WPROMO("%wf16d", int_fast16_t, 70000);
    NPF_TEST_WPROMO("%wf16d", int_fast16_t, -1);
#endif
#undef NPF_TEST_WPROMO

    /* The design claim, asserted directly: at a width whose stdint type is the
       same type a classic modifier names, the two specifiers agree exactly.

       Which widths those are is again a question for the preprocessor, and again
       answered through the maxima: two integer types of one signedness hold the
       same values exactly when their maxima match, which is the property these
       cases actually rest on. */
#define NPF_TEST_WSAME(wfmt, cfmt, ...) do { \
      char npf_wq_a[64], npf_wq_b[64]; \
      npf_snprintf(npf_wq_a, sizeof(npf_wq_a), wfmt, __VA_ARGS__); \
      npf_snprintf(npf_wq_b, sizeof(npf_wq_b), cfmt, __VA_ARGS__); \
      if (strcmp(npf_wq_a, npf_wq_b) != 0) { \
        fprintf(stderr, "FAIL [%s:%d]: \"%s\"=\"%s\" \"%s\"=\"%s\"\n", \
                __FILE__, __LINE__, wfmt, npf_wq_a, cfmt, npf_wq_b); \
        ++npf_test_fail_count; \
      } else { ++npf_test_pass_count; } \
    } while (0)

#if INT_LEAST8_MAX == SCHAR_MAX
    NPF_TEST_WSAME("%w8d", "%hhd", 300);
    NPF_TEST_WSAME("%w8i", "%hhi", -1);
#endif
#if UINT_LEAST8_MAX == UCHAR_MAX
    NPF_TEST_WSAME("%w8u", "%hhu", 511u);
    NPF_TEST_WSAME("%w8x", "%hhx", UINT_MAX);
    NPF_TEST_WSAME("%w8o", "%hho", UINT_MAX);
#endif
#if INT_LEAST16_MAX == SHRT_MAX
    NPF_TEST_WSAME("%w16d", "%hd", 70000);
#endif
#if UINT_LEAST16_MAX == USHRT_MAX
    NPF_TEST_WSAME("%w16u", "%hu", UINT_MAX);
#endif
#if INT_LEAST32_MAX == INT_MAX
    NPF_TEST_WSAME("%w32d", "%d", (int32_t)-12345);
#endif
#if INT_FAST8_MAX == SCHAR_MAX
    NPF_TEST_WSAME("%wf8d", "%hhd", 300);
#endif
#if INT_FAST8_MAX == INT_MAX
    NPF_TEST_WSAME("%wf8d", "%d", 300);
#endif
#if INT_FAST16_MAX == INT_MAX
    NPF_TEST_WSAME("%wf16d", "%d", 70000);
#endif
#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
#if INT_LEAST64_MAX == LLONG_MAX
    NPF_TEST_WSAME("%w64d", "%lld", (long long)INT64_MIN);
#endif
#if UINT_LEAST64_MAX == ULLONG_MAX
    NPF_TEST_WSAME("%w64x", "%llx", (unsigned long long)UINT64_MAX);
#endif
#endif
#if INT_LEAST64_MAX == LONG_MAX
    NPF_TEST_WSAME("%w64d", "%ld", (long)-12345);
#endif
#undef NPF_TEST_WSAME

    /* Flags, field width and precision all apply as usual. */
    NPF_TEST("+127", "%+w8d", 127);
    NPF_TEST(" 127", "% w8d", 127);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("  -1", "%4w8d", 255);
    NPF_TEST("-1  ", "%-4w8d", 255);
    NPF_TEST("-001", "%04w8d", 255);
    NPF_TEST("  -1", "%*w8d", 4, 255);
#endif
#if (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1)
    NPF_TEST("  -01", "%*.*w8d", 5, 2, 255);
#endif
#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("-001", "%.3w8d", 255);
    NPF_TEST("", "%.0w8d", 256);
    NPF_TEST("0ff", "%.3w8x", UINT_MAX);
#endif
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0xff", "%#w8x", UINT_MAX);
    NPF_TEST("0377", "%#w8o", UINT_MAX);
#endif

    /* N must be one of the widths stdint.h is required to define; anything else
       fails to parse and the specifier is emitted verbatim. */
    NPF_TEST("%wd", "%wd", 5);
    NPF_TEST("%w", "%w");
    NPF_TEST("%wf", "%wf");
    NPF_TEST("%w1", "%w1");
    NPF_TEST("%wfd", "%wfd", 5);
    NPF_TEST("%w0d", "%w0d", 5);
    NPF_TEST("%w1d", "%w1d", 5);
    NPF_TEST("%w08d", "%w08d", 5);
    NPF_TEST("%wf08d", "%wf08d", 5);
    NPF_TEST("%w7d", "%w7d", 5);
    NPF_TEST("%w9d", "%w9d", 5);
    NPF_TEST("%w24d", "%w24d", 5);
    NPF_TEST("%w33d", "%w33d", 5);
    NPF_TEST("%w48d", "%w48d", 5);
    NPF_TEST("%w65d", "%w65d", 5);
    NPF_TEST("%w99d", "%w99d", 5);
    NPF_TEST("%w128d", "%w128d", 5);
    NPF_TEST("%w160d", "%w160d", 5);
    NPF_TEST("%w644d", "%w644d", 5);
    NPF_TEST("%w4294967296d", "%w4294967296d", 5);
    NPF_TEST("%w3", "%w3");
    NPF_TEST("%w6", "%w6");
    NPF_TEST("%w8", "%w8");
    NPF_TEST("%wf16", "%wf16");
    NPF_TEST("a%w7db", "a%w7db", 5);
    NPF_TEST("[%wd]", "[%wd]", 5);
    NPF_TEST("x%wy", "x%wy");
    NPF_TEST("ok 5", "ok %w8d", 5);
    NPF_TEST("%wf7d", "%wf7d", 5);
    NPF_TEST("%wf24d", "%wf24d", 5);
    NPF_TEST("%wf128d", "%wf128d", 5);
    NPF_TEST("%ww8d", "%ww8d", 5);
    NPF_TEST("%wff8d", "%wff8d", 5);
#if NPF_W_BITS_MAX < 64
    /* Nothing in this build carries a 64-bit type. */
    NPF_TEST("%w64d", "%w64d", 5);
    NPF_TEST("%wf64d", "%wf64d", 5);
#endif

    /* A format string that ends inside a 'w' specifier must stop at the
       terminator. Run from an exactly-sized heap buffer so that reading one
       byte past it is a real overrun for a sanitizer to catch. */
    { static char const *const npf_w_cut[] = {
        "%w", "%wf", "%w1", "%w3", "%w6", "%w8", "%w16", "%wf1", "%wf3", "%wf6"
      };
      size_t npf_w_i;
      for (npf_w_i = 0; npf_w_i < sizeof(npf_w_cut) / sizeof(npf_w_cut[0]); ++npf_w_i) {
        size_t const npf_w_n = strlen(npf_w_cut[npf_w_i]) + 1;
        char *npf_w_f = (char *)malloc(npf_w_n);
        memcpy(npf_w_f, npf_w_cut[npf_w_i], npf_w_n);
        npf_snprintf(npf_test_buf, sizeof(npf_test_buf), npf_w_f);
        NPF_TEST_WB(0, strcmp(npf_test_buf, npf_w_cut[npf_w_i]));
        free(npf_w_f);
      }
    }

#if NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS == 1
    /* 'n' writes back through a pointer to the fixed-width type, so a modifier
       that resolved to the wrong width would store past the object. */
#define NPF_TEST_WN(fmt, type) do { \
      union { type v; unsigned char b[sizeof(type) + 8]; } npf_wn; \
      int npf_wn_clean = 1; size_t npf_wn_i; \
      memset(&npf_wn, 0x5A, sizeof(npf_wn)); \
      npf_pprintf(npf_test_null_putc, 0, "abc" fmt, &npf_wn.v); \
      NPF_TEST_WB(3, npf_wn.v); \
      for (npf_wn_i = sizeof(type); npf_wn_i < sizeof(npf_wn.b); ++npf_wn_i) { \
        if (npf_wn.b[npf_wn_i] != 0x5A) { npf_wn_clean = 0; } \
      } \
      NPF_TEST_WB(1, npf_wn_clean); \
    } while (0)

    NPF_TEST_WN("%w8n", int_least8_t);
    NPF_TEST_WN("%w16n", int_least16_t);
    NPF_TEST_WN("%w32n", int_least32_t);
    NPF_TEST_WN("%wf8n", int_fast8_t);
    NPF_TEST_WN("%wf16n", int_fast16_t);
    NPF_TEST_WN("%wf32n", int_fast32_t);
#if NPF_W_BITS_MAX == 64
    NPF_TEST_WN("%w64n", int_least64_t);
    NPF_TEST_WN("%wf64n", int_fast64_t);
#endif
#undef NPF_TEST_WN

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    /* the count truncates to the fixed-width type, like the value conversions */
    { int_least8_t wb = 0;
      npf_pprintf(npf_test_null_putc, 0, "%200d%w8n", 0, &wb);
      NPF_TEST_WB(-56, wb); }
#endif
#endif /* NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS */
#endif /* NANOPRINTF_USE_FIXED_WIDTH_FORMAT_SPECIFIERS */

    /* ===== star args ===== */
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("         Z", "%*c", 10, 'Z');
    NPF_TEST("5     ", "%*u", -6, 5);
    NPF_TEST("hi x", "%*sx", -3, "hi");
    NPF_TEST("               Hello", "%*s", 20, "Hello");
    NPF_TEST("                   x", "%*c", 20, 'x');
    /* negative star width = left-justify with abs(width) */
    NPF_TEST("42        ", "%*d", -10, 42);
    NPF_TEST("-42       ", "%*d", -10, -42);
    NPF_TEST("x         ", "%*c", -10, 'x');
    NPF_TEST("hello     ", "%*s", -10, "hello");
    /* A field width past the edge of int saturates at NPF_FMT_NUM_MAX. INT_MIN
       has no positive counterpart, so negating it to left-justify would be UB;
       a literal that far out would wrap negative and drop the padding. */
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%*d", INT_MIN, 7);
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%*d", INT_MAX, 7);
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%2147483647d", 7);
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%2147483648d", 7);
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%99999999999d", 7);
#endif

#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("01", "%.*i", 2, 1);
    NPF_TEST("h", "%.*s", 1, "hello world");
    NPF_TEST("1", "%.*u", -123, 1);
    /* negative star precision = precision omitted (use default) */
    NPF_TEST("42", "%.*d", -1, 42);
    NPF_TEST("0", "%.*d", -1, 0);
    NPF_TEST("hello", "%.*s", -1, "hello");
    NPF_TEST("hello world", "%.*s", -1, "hello world");
    /* negative literal precision = precision omitted, digits must not leak */
    NPF_TEST("42", "%.-5d", 42);
    NPF_TEST("2b", "%.-5x", 0x2bu);
    NPF_TEST("hello world", "%.-5s", "hello world");
    /* A precision past the edge of int saturates the same way a field width
       does. Left to wrap, it goes negative and the '0'-padding count with it. */
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%.*d", INT_MAX, 7);
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%.2147483647d", 7);
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%.2147483648d", 7);
    NPF_TEST_RET(NPF_FMT_NUM_MAX, "%.99999999999d", 7);
    NPF_TEST("hello world", "%.99999999999s", "hello world");
#if NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS == 1
    NPF_TEST("1.500000", "%.-3f", 1.5);
    NPF_TEST("1.500000", "%.*f", -3, 1.5);
#endif
#endif

#if (NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    NPF_TEST("        07", "%*.*i", 10, 2, 7);
    /* an ignored precision must not cancel the '0' flag either */
    NPF_TEST("0000000002", "%010.*i", -1, 2);
    NPF_TEST("-000000002", "%010.*d", -1, -2);
    NPF_TEST("0000000002", "%010.*u", -1, 2u);
    NPF_TEST("000000002b", "%010.*x", -1, 0x2bu);
    NPF_TEST("0000000042", "%010.-5d", 42);
#if NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS == 1
    NPF_TEST("001.234000", "%010.*f", -5, 1.234);
    NPF_TEST("001.500000", "%010.-5f", 1.5);
#endif
#endif

    /* ===== float ===== */
#if (NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1)
    /* nan */
    {
        char nan_buf[32];
        npf_snprintf(nan_buf, sizeof(nan_buf), "%f", (double)NAN);
        /* nan sign is implementation-defined */
        if (strcmp(nan_buf, "nan") != 0 && strcmp(nan_buf, "-nan") != 0) {
            fprintf(stderr, "FAIL [%s:%d]: %%f NAN expected nan or -nan, got \"%s\"\n",
                    __FILE__, __LINE__, nan_buf);
            ++npf_test_fail_count;
        } else { ++npf_test_pass_count; }
    }
    {
        char nan_buf[32];
        npf_snprintf(nan_buf, sizeof(nan_buf), "%F", (double)NAN);
        if (strcmp(nan_buf, "NAN") != 0 && strcmp(nan_buf, "-NAN") != 0) {
            fprintf(stderr, "FAIL [%s:%d]: %%F NAN expected NAN or -NAN, got \"%s\"\n",
                    __FILE__, __LINE__, nan_buf);
            ++npf_test_fail_count;
        } else { ++npf_test_pass_count; }
    }

    /* inf */
    NPF_TEST("inf", "%f", (double)INFINITY);
    NPF_TEST("-inf", "%f", -(double)INFINITY);
    NPF_TEST("inf", "%.100f", (double)INFINITY);
    NPF_TEST("inf", "%.10f", (double)INFINITY);
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("inf", "%.10e", (double)INFINITY);
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("inf", "%.10g", (double)INFINITY);
#endif
#if NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER == 1
    NPF_TEST("inf", "%.10a", (double)INFINITY);
#endif
    NPF_TEST("INF", "%F", (double)INFINITY);
    NPF_TEST("+inf", "%+f", (double)INFINITY);
    NPF_TEST("-inf", "%+f", -(double)INFINITY);
    NPF_TEST(" inf", "% f", (double)INFINITY);
    NPF_TEST("-inf", "% f", -(double)INFINITY);
    NPF_TEST(" 0.000000", "% f", 0.0);
    NPF_TEST("-0.000000", "% f", -0.0);
    NPF_TEST(" 1.500000", "% f", 1.5);
    NPF_TEST("-1.500000", "% f", -1.5);

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST(" inf", "%4f", (double)INFINITY);
    NPF_TEST("     nan", "%8f", (double)NAN);
    NPF_TEST("     inf", "%8f", (double)INFINITY);
    NPF_TEST("-inf    ", "%-8f", (double)-INFINITY);
#endif

    /* basic float */
    NPF_TEST("0.000000", "%f", 0.0);
    NPF_TEST("-0.000000", "%f", -0.0);
    NPF_TEST("0.000000", "%f", 1e-20);
    NPF_TEST("-0.000000", "%f", -1e-20);
    NPF_TEST("0.00", "%.2f", 0.0);
    NPF_TEST("1.0", "%.1f", 1.0);
    NPF_TEST("1", "%.0f", 1.0);
    NPF_TEST("1.00000000000", "%.11f", 1.0);
    NPF_TEST("1.5", "%.1f", 1.5);
    NPF_TEST("+1.5", "%+.1f", 1.5);
    NPF_TEST("-1.5", "%.1f", -1.5);
    NPF_TEST(" 1.5", "% .1f", 1.5);
    NPF_TEST("1.50000000000000000", "%.17f", 1.5);
    NPF_TEST("0.003906", "%f", 0.00390625);
    NPF_TEST("0.0039", "%.4f", 0.00390625);
    NPF_TEST("0.00390625", "%.8f", 0.00390625);
    NPF_TEST("-0.00390625", "%.8f", -0.00390625);
#if NANOPRINTF_USE_FLOAT_SINGLE_PRECISION != 1
    NPF_TEST("0.00390625", "%.8Lf", (long double)0.00390625);
    NPF_TEST("-0.00390625", "%.8Lf", (long double)-0.00390625);
#endif
    NPF_TEST("42.500000", "%f", 42.5);
    NPF_TEST("42.5", "%.1f", 42.5);
    NPF_TEST("42167.000000", "%f", 42167.0);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0.", "%#.0f", 0.0);
    NPF_TEST("1.", "%#.0f", 1.0);
    NPF_TEST("42.", "%#.0f", 42.0);
    NPF_TEST("-1.", "%#.0f", -1.0);
#endif

    /* paland float tests */
    NPF_TEST("3.1415", "%.4f", 3.1415354);
    NPF_TEST("34", "%.0f", 34.1415354);
    NPF_TEST("1", "%.0f", 1.3);
    NPF_TEST("2", "%.0f", 1.55);
    NPF_TEST("1.6", "%.1f", 1.64);
    NPF_TEST("42.90", "%.2f", 42.8952);
    NPF_TEST("4.0", "%.1f", 3.999);
    NPF_TEST("4", "%.0f", 3.5);
    NPF_TEST("4", "%.0f", 4.5);
    NPF_TEST("3", "%.0f", 3.49);
    NPF_TEST("3.5", "%.1f", 3.49);
#if NANOPRINTF_USE_FLOAT_SINGLE_PRECISION != 1
    NPF_TEST("30343.142", "%.3f", 30343.1415354);
    NPF_TEST("42.895199999", "%.9f", 42.8952);
    NPF_TEST("42.8952229992", "%.10f", 42.895223);
    NPF_TEST("42.895223123208", "%.12f", 42.89522312345678);
    NPF_TEST("42.895223876461", "%.12f", 42.89522387654321);
    NPF_TEST("-12345.987654321", "%.9f", -12345.987654321);
#endif

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST(" 1.0", "%4.1f", 1.0);
    NPF_TEST(" 1.500", "%6.3f", 1.5);
    NPF_TEST("0001.500", "%08.3f", 1.5);
    NPF_TEST("+001.500", "%+08.3f", 1.5);
    NPF_TEST("-001.500", "%+08.3f", -1.5);

    /* paland field width float */
    NPF_TEST("42477.371093750000000", "%020.15f", 42477.37109375);
    NPF_TEST(" 42.90", "%6.2f", 42.8952);
    NPF_TEST("+42.90", "%+6.2f", 42.8952);
    NPF_TEST("+42.9", "%+5.1f", 42.9252);
    NPF_TEST("a0.5  ", "a%-5.1f", 0.5);
    NPF_TEST("a0.5  end", "a%-5.1fend", 0.5);
    NPF_TEST("1024.1234           ", "%-20.4f", 1024.1234);

    /* space flag float */
    NPF_TEST("        -42.987", "% 15.3f", -42.987);
    NPF_TEST("         42.987", "% 15.3f", 42.987);

    /* 0 flag float */
    NPF_TEST("000000000042.12", "%015.2f", 42.1234);
    NPF_TEST("00000000042.988", "%015.3f", 42.9876);
    NPF_TEST("-00000042.98760", "%015.5f", -42.9876);

    /* float padding neg numbers */
    NPF_TEST("-5.0", "% 3.1f", -5.);
    NPF_TEST("-5.0", "% 4.1f", -5.);
    NPF_TEST(" -5.0", "% 5.1f", -5.);
    NPF_TEST("-5.0", "%03.1f", -5.);
    NPF_TEST("-5.0", "%04.1f", -5.);
    NPF_TEST("-05.0", "%05.1f", -5.);
    NPF_TEST("-5", "%01.0f", -5.);
    NPF_TEST("-5", "%02.0f", -5.);
    NPF_TEST("-05", "%03.0f", -5.);
#endif /* NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS */

    /* misc float */
    NPF_TEST("-67224.54687500000000000", "%.17f", -67224.546875);
    NPF_TEST("0.33", "%.*f", 2, 0.33333333);

    /* ===== hex float (%a / %A) ===== */
    /* hex float tests use double-precision expected values; skip in SP mode. */
#if NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER == 1 && \
    NANOPRINTF_USE_FLOAT_SINGLE_PRECISION != 1
    /* basic zero */
    NPF_TEST("0x0p+0", "%.0a", 0.0);
    NPF_TEST("-0x0p+0", "%.0a", -0.0);
    NPF_TEST("0x0.0p+0", "%.1a", 0.0);
    NPF_TEST("0x0.00p+0", "%.2a", 0.0);

    /* case: %A vs %a */
    NPF_TEST("0X0P+0", "%.0A", 0.0);
    NPF_TEST("0X1P+0", "%.0A", 1.0);
    NPF_TEST("0x1p+0", "%.0a", 1.0);
    NPF_TEST("0X1.8P+0", "%.1A", 1.5);

    /* special values: inf */
    NPF_TEST("inf", "%a", (double)INFINITY);
    NPF_TEST("-inf", "%a", -(double)INFINITY);
    NPF_TEST("INF", "%A", (double)INFINITY);
    NPF_TEST("-INF", "%A", -(double)INFINITY);
    NPF_TEST("+inf", "%+a", (double)INFINITY);
    NPF_TEST(" inf", "% a", (double)INFINITY);

    /* special values: nan */
    NPF_TEST("nan", "%a", (double)NAN);
    NPF_TEST("-nan", "%a", -(double)NAN);
    NPF_TEST("NAN", "%A", (double)NAN);
    NPF_TEST("+nan", "%+a", (double)NAN);
    NPF_TEST(" nan", "% a", (double)NAN);

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("       nan", "%10a", (double)NAN);
    NPF_TEST("nan       ", "%-10a", (double)NAN);
    NPF_TEST("       inf", "%10a", (double)INFINITY);
    NPF_TEST("      -inf", "%10a", -(double)INFINITY);
#endif

    /* basic normals */
    NPF_TEST("0x1p+0", "%.0a", 1.0);
    NPF_TEST("0x1.8p+0", "%.1a", 1.5);
    NPF_TEST("0x1.0p+1", "%.1a", 2.0);
    NPF_TEST("0x1.4p+1", "%.1a", 2.5);
    NPF_TEST("0x1.8p+1", "%.1a", 3.0);
    NPF_TEST("0x1.0p+2", "%.1a", 4.0);
    NPF_TEST("-0x1.8p+0", "%.1a", -1.5);

    /* powers of 2 */
    NPF_TEST("0x1.0p-1", "%.1a", 0.5);
    NPF_TEST("0x1.0p-2", "%.1a", 0.25);
    NPF_TEST("0x1.0p-3", "%.1a", 0.125);
    NPF_TEST("0x1.0p+10", "%.1a", 1024.0);

    /* negative zero with flags */
    NPF_TEST("-0x0.0000000000000p+0", "%a", -0.0);
    NPF_TEST("-0x0p+0", "%.0a", -0.0);
    NPF_TEST("+0x0p+0", "%+.0a", 0.0);
    NPF_TEST("-0x0p+0", "%+.0a", -0.0);

    /* default precision: 13 hex digits for float64 */
    NPF_TEST("0x0.0000000000000p+0", "%a", 0.0);
    NPF_TEST("0x1.0000000000000p+0", "%a", 1.0);
    NPF_TEST("0x1.8000000000000p+0", "%a", 1.5);
    NPF_TEST("-0x1.999999999999ap-4", "%a", -0.1);

    /* explicit precision */
    NPF_TEST("0x1.921fb54442d18p+2", "%a", 6.283185307179586);
    NPF_TEST("0x1.9p+2", "%.1a", 6.283185307179586);
    NPF_TEST("0x1.92p+2", "%.2a", 6.283185307179586);
    NPF_TEST("0x1.922p+2", "%.3a", 6.283185307179586);

    /* rounding */
    NPF_TEST("0x1p+0", "%.0a", 1.0);
    NPF_TEST("0x1.cp+0", "%.1a", 1.75);
    NPF_TEST("0x1.0000000000000p+0", "%.13a", 1.0);

    /* rounding carry propagation: 0x1.ff8 -> %.1a rounds up nibble f */
    NPF_TEST("0x2.0p+0", "%.1a", 1.99609375);    /* 0x1.ffp+0 -> carry ripples */
    NPF_TEST("0x2p+0", "%.0a", 1.99609375);      /* 0x1.ffp+0 -> carry to lead */
    NPF_TEST("0x1.f0p+0", "%.2a", 1.9375);       /* 0x1.f0p+0 -> no round needed */
    NPF_TEST("0x1.fp+0", "%.1a", 1.9375);        /* 0x1.f0p+0 -> truncate zeros */

    /* sign flags */
    NPF_TEST("+0x1p+0", "%+.0a", 1.0);
    NPF_TEST("-0x1p+0", "%+.0a", -1.0);
    NPF_TEST(" 0x1p+0", "% .0a", 1.0);
    NPF_TEST("-0x1p+0", "% .0a", -1.0);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    /* # flag: always show decimal point */
    NPF_TEST("0x1.p+0", "%#.0a", 1.0);
    NPF_TEST("0x0.p+0", "%#.0a", 0.0);
    NPF_TEST("-0x0.p+0", "%#.0a", -0.0);
#endif

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    /* field width, right-justified */
    NPF_TEST("    0x1p+0", "%10.0a", 1.0);
    NPF_TEST("   -0x1p+0", "%10.0a", -1.0);

    /* field width, left-justified */
    NPF_TEST("0x1p+0    ", "%-10.0a", 1.0);
    NPF_TEST("-0x1p+0   ", "%-10.0a", -1.0);

    /* zero-padded: sign -> 0x -> zeros -> digits */
    NPF_TEST("0x001p+0", "%08.0a", 1.0);
    NPF_TEST("-0x01p+0", "%08.0a", -1.0);
    NPF_TEST("+0x01p+0", "%+08.0a", 1.0);
    NPF_TEST(" 0x01p+0", "% 08.0a", 1.0);

    /* space flag with width */
    NPF_TEST(" 0x1p+0   ", "% -10.0a", 1.0);
    NPF_TEST("-0x1p+0   ", "% -10.0a", -1.0);

    /* width + precision combos */
    NPF_TEST("  0x1.80p+0", "%11.2a", 1.5);
    NPF_TEST("0x1.80p+0  ", "%-11.2a", 1.5);
    NPF_TEST("0x001.80p+0", "%011.2a", 1.5);
#endif

    /* long double */
    NPF_TEST("0x1.8000000000000p+0", "%La", (long double)1.5);
    NPF_TEST("-0x1.0000000000000p+0", "%La", (long double)-1.0);

    /* return value */
    NPF_TEST_RET(6, "%.0a", 1.0);                  /* "0x1p+0" = 6 */
    NPF_TEST_RET(7, "%.0a", -1.0);                 /* "-0x1p+0" = 7 */
    NPF_TEST_RET(20, "%a", 1.0);                   /* "0x1.0000000000000p+0" = 20 */
    NPF_TEST_RET(3, "%a", (double)NAN);             /* "nan" = 3 */
    NPF_TEST_RET(3, "%a", (double)INFINITY);        /* "inf" = 3 */

    /* large exponent */
    NPF_TEST("0x1.fffffffffffffp+1023", "%a", 1.7976931348623157e+308);

    /* smallest normal (DBL_MIN) */
    NPF_TEST("0x1.0000000000000p-1022", "%a", 2.2250738585072014e-308);
    NPF_TEST("0x1p-1022", "%.0a", 2.2250738585072014e-308);

    /* subnormals */
    NPF_TEST("0x0.0000000000001p-1022", "%a", 5e-324);
    NPF_TEST("0x0p-1022", "%.0a", 5e-324);
    NPF_TEST("0x0.8000000000000p-1022", "%a", 1.1125369292536007e-308);
    NPF_TEST("0x0.8p-1022", "%.1a", 1.1125369292536007e-308);

    /* multi-conversion in one format string */
    NPF_TEST("0x1p+0 0x1.8p+0", "%.0a %.1a", 1.0, 1.5);
    NPF_TEST("0x1p+0 42", "%.0a %d", 1.0, 42);

    /* precision via * argument */
    NPF_TEST("0x1p+0", "%.*a", 0, 1.0);
    NPF_TEST("0x1.800p+0", "%.*a", 3, 1.5);
    NPF_TEST("0x1.0000000000000p+0", "%.*a", 13, 1.0);

    /* multi-digit exponents */
    NPF_TEST("0x1p+100", "%.0a", 1267650600228229401496703205376.0);
    NPF_TEST("0x1p-100", "%.0a", 7.888609052210118e-31);
    NPF_TEST("0x1p-133", "%.0a", 1e-40);

    /* rounding at precision 0: a normal value's leading 1 is odd, so ties go up */
    NPF_TEST("0x1p+0", "%.0a", 1.25);      /* 0x1.4 -> round down */
    NPF_TEST("0x2p+0", "%.0a", 1.5);       /* 0x1.8 -> tie, round up to even */
    NPF_TEST("0x2p+0", "%.0a", 1.75);      /* 0x1.c -> round up */
    NPF_TEST("0x2p-1", "%.0a", 0.75);      /* 0x1.8p-1 -> round up */
    NPF_TEST("0x2p+0", "%.0a", 1.9375);    /* 0x1.f -> round up */

    /* C11 7.21.6.1p11: correctly rounded, so a tie goes to the even digit */
    NPF_TEST("0x1.0p+0", "%.1a", 1.03125);            /* 0x1.08 -> tie, 0 is even */
    NPF_TEST("0x1.2p+0", "%.1a", 1.09375);            /* 0x1.18 -> tie, 1 is odd */
    NPF_TEST("0x1.1p+0", "%.1a", 1.0312500000000002); /* 0x1.0800000000001: above */
    NPF_TEST("0x1.0p+0", "%.1a", 1.0312499999999998); /* 0x1.07fffffffffff: below */
    NPF_TEST("0x1.000000000000p+0", "%.12a", 1.0000000000000018); /* 0x1.0000000000008 */
    NPF_TEST("0x1.000000000002p+0", "%.12a", 1.0000000000000053); /* 0x1.0000000000018 */

    /* rounding carry through max mantissa (DBL_MAX) */
    NPF_TEST("0x2p+1023", "%.0a", 1.7976931348623157e+308);
    NPF_TEST("0x2.0p+1023", "%.1a", 1.7976931348623157e+308);
    NPF_TEST("0x2.00p+1023", "%.2a", 1.7976931348623157e+308);

    /* subnormal rounding: a tie stays at the even 0, anything above carries to 1 */
    NPF_TEST("0x0p-1022", "%.0a", 1.1125369292536007e-308); /* 0x0.8p-1022, tie */
    NPF_TEST("0x1p-1022", "%.0a", 1.1125369292536010e-308); /* 0x0.8000000000001p-1022 */
    NPF_TEST("0x0.8p-1022", "%.1a", 1.1125369292536007e-308);

    /* C11 7.21.6.1p8: as many digits as the precision asks for, so past the
       mantissa's 13 the rest are zeros */
    NPF_TEST("0x1.00000000000000000000p+0", "%.20a", 1.0);
    NPF_TEST("0x1.8000000000000000p+0", "%.16a", 1.5);
    NPF_TEST("0x0.00000000000010p-1022", "%.14a", 5e-324);
    NPF_TEST("0X1.FFFFFFFFFFFFF000P+1023", "%.16A", 1.7976931348623157e+308);

    /* return values for multi-digit exponents */
    NPF_TEST_RET(8, "%.0a", 1267650600228229401496703205376.0); /* "0x1p+100" = 8 */
    NPF_TEST_RET(9, "%.0a", 1.7976931348623157e+308);          /* "0x2p+1023" = 9 */

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    /* width narrower than output (no effect) */
    NPF_TEST("0x1p+0", "%1.0a", 1.0);
    NPF_TEST("-0x1p+0", "%1.0a", -1.0);

    /* zero with zero-pad + explicit precision 0: the "no digits, so no '0' pad"
       rule is integers only, so this pads with '0' like the system does */
    NPF_TEST("0x00000p+0", "%010.0a", 0.0);
    NPF_TEST("-0x0000p+0", "%010.0a", -0.0);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    /* alt form + zero-pad + width */
    NPF_TEST("0x000001.p+0", "%#012.0a", 1.0);
    NPF_TEST("0x1.p+0     ", "%-#12.0a", 1.0);
    NPF_TEST("-0x00001.p+0", "%#012.0a", -1.0);
#endif
#endif

#endif /* hex float tests (double-precision expected values) */

    /* hex float in single-precision mode: float promoted to double for %a */
#if NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER == 1 && \
    NANOPRINTF_USE_FLOAT_SINGLE_PRECISION == 1
    NPF_TEST("0x0p+0", "%.0a", 0.0f);
    NPF_TEST("-0x0p+0", "%.0a", -0.0f);
    NPF_TEST("0x1p+0", "%.0a", 1.0f);
    NPF_TEST("0x1.8p+0", "%.1a", 1.5f);
    NPF_TEST("-0x1.8p+0", "%.1a", -1.5f);
    NPF_TEST("0x1.0p+1", "%.1a", 2.0f);
    NPF_TEST("0x1.0p-1", "%.1a", 0.5f);
    NPF_TEST("0x1.0p+10", "%.1a", 1024.0f);
    NPF_TEST("inf", "%a", (double)(float)INFINITY);
    NPF_TEST("-inf", "%a", -(double)(float)INFINITY);
    /* float 0.1f = 0x1.99999a0000000p-4 when promoted to double */
    NPF_TEST("0x1.99999a0000000p-4", "%a", 0.1f);
    NPF_TEST("0x1.99999a00000000p-4", "%.14a", 0.1f);
    NPF_TEST("0x1.ap-4", "%.1a", 0.1f);
    /* default precision (13 hex digits for double mantissa) */
    NPF_TEST("0x1.0000000000000p+0", "%a", 1.0f);
    NPF_TEST("0x0.0000000000000p+0", "%a", 0.0f);

    /* FLT_MAX promoted to double */
    NPF_TEST("0x1.fffffe0000000p+127", "%a", (float)3.4028235e+38f);
    NPF_TEST("0x1.fffffep+127", "%.6a", (float)3.4028235e+38f);
    NPF_TEST("0x2p+127", "%.0a", (float)3.4028235e+38f);

    /* FLT_MIN */
    NPF_TEST("0x1.0000000000000p-126", "%a", (float)1.175494351e-38f);
    NPF_TEST("0x1p-126", "%.0a", (float)1.175494351e-38f);

    /* smallest float subnormal promoted to double (becomes normal double) */
    NPF_TEST("0x1.0000000000000p-149", "%a", 1.4e-45f);
    NPF_TEST("0x1p-149", "%.0a", 1.4e-45f);

    /* rounding */
    NPF_TEST("0x2p+0", "%.0a", 1.5f);
    NPF_TEST("0x2p+0", "%.0a", 1.75f);
    NPF_TEST("0x1.cp+0", "%.1a", 1.75f);

    /* sign flags */
    NPF_TEST("+0x1p+0", "%+.0a", 1.0f);
    NPF_TEST(" 0x1p+0", "% .0a", 1.0f);
    NPF_TEST("-0x1p+0", "%+.0a", -1.0f);

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    /* alt form */
    NPF_TEST("0x1.p+0", "%#.0a", 1.0f);
#endif

    /* uppercase */
    NPF_TEST("0X1P+0", "%.0A", 1.0f);

#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("    0x1p+0", "%10.0a", 1.0f);
    NPF_TEST("0x001p+0", "%08.0a", 1.0f);
    NPF_TEST("-0x01p+0", "%08.0a", -1.0f);
    NPF_TEST("0x1p+0    ", "%-10.0a", 1.0f);
#endif
#endif /* hex float + single-precision */

#if NANOPRINTF_USE_FLOAT_SINGLE_PRECISION == 1
    /* single-precision: wrapping with mixed arg types */
    NPF_TEST("42 1.5", "%d %.1f", 42, 1.5f);
    NPF_TEST("hello 3.14", "%s %.2f", "hello", 3.14f);
    NPF_TEST("1.5 2.5 3.5", "%.1f %.1f %.1f", 1.5f, 2.5f, 3.5f);
    NPF_TEST("hello 42 3.14 !", "%s %d %.2f %c", "hello", 42, 3.14f, '!');

    {
      struct { unsigned u : 3; signed s : 4; unsigned w : 20; } const bf =
        { .u = 5u, .s = -3, .w = 100000u };
      NPF_TEST("5", "%u", bf.u);
      NPF_TEST("-3", "%d", bf.s);
      NPF_TEST("100000", "%u", bf.w);
      NPF_TEST("5 -3 1.5", "%u %d %.1f", bf.u, bf.s, 1.5f);
    }

    /* single-precision: double literals auto-narrowed via NPF_MAP_ARGS */
    NPF_TEST("3.14", "%.2f", 3.14);
    NPF_TEST("42.500000", "%f", 42.5);
    NPF_TEST("0.100000001", "%.9f", 0.1);

    /* single-precision: float precision visible at >= 7 significant digits */
    NPF_TEST("0.100000001", "%.9f", 0.1f);
    NPF_TEST("0.200000003", "%.9f", 0.2f);
    NPF_TEST("0.300000012", "%.9f", 0.3f);
    NPF_TEST("0.699999988", "%.9f", 0.7f);
    NPF_TEST("3.140000105", "%.9f", 3.14f);
    NPF_TEST("42.895198822", "%.9f", 42.8952f);

    /* single-precision: default %f (6 places) differs from double */
    NPF_TEST("42.895199", "%f", 42.8952f);
    NPF_TEST("123.456787", "%f", 123.456789f);

    /* single-precision: rounding edge cases due to float representation */
    NPF_TEST("0.2", "%.1f", 0.15f);    /* 0.15f = 0.150000006... rounds UP */
    NPF_TEST("0.4", "%.1f", 0.45f);    /* 0.45f = 0.449999988... rounds DOWN */
    NPF_TEST("0.6", "%.1f", 0.55f);    /* 0.55f = 0.550000012... rounds UP */
    NPF_TEST("0.6", "%.1f", 0.65f);    /* 0.65f = 0.649999976... rounds DOWN */
    NPF_TEST("2.3", "%.1f", 2.35f);    /* 2.35f = 2.349999905... rounds DOWN */
    NPF_TEST("9.9", "%.1f", 9.85f);    /* 9.85f = 9.850000381... rounds UP */
    NPF_TEST("100.01", "%.2f", 100.015f); /* 100.015f = 100.015... rounds DOWN (double: UP) */

    /* single-precision: exact powers of 2 */
    NPF_TEST("0.500000", "%f", 0.5f);
    NPF_TEST("0.250000", "%f", 0.25f);
    NPF_TEST("0.125000", "%f", 0.125f);
    NPF_TEST("0.062500", "%f", 0.0625f);

    /* single-precision: integer precision limit (2^24 = largest exact float integer) */
    NPF_TEST("16777216", "%.0f", 16777216.0f);
    NPF_TEST("16777216", "%.0f", 16777217.0f); /* can't represent; rounds to 2^24 */

    /* single-precision: large values showing float precision artifacts */
    NPF_TEST("999999.875000", "%f", 999999.9f);
    NPF_TEST("99999.992188", "%f", 99999.99f);
    NPF_TEST("1234567.000000", "%f", 1234567.0f);

    /* single-precision: FLT_EPSILON neighborhood */
    NPF_TEST("0.000000", "%f", FLT_EPSILON);
    NPF_TEST("0.000000119", "%.9f", FLT_EPSILON);
    NPF_TEST("0.999999881", "%.9f", 1.0f - FLT_EPSILON);
    NPF_TEST("1.000000119", "%.9f", 1.0f + FLT_EPSILON);

    /* single-precision: negative values */
    NPF_TEST("-0.000000", "%f", -0.0f);
    NPF_TEST("-3.14", "%.2f", -3.14f);
    NPF_TEST("-0.100000001", "%.9f", -0.1f);

    /* single-precision: FLT_MAX */
    NPF_TEST("340282343200000000000000000000000000000", "%.0f", FLT_MAX);
    NPF_TEST("340282343200000000000000000000000000000.000000", "%f", FLT_MAX);
    NPF_TEST("-340282343200000000000000000000000000000", "%.0f", -FLT_MAX);

    /* single-precision: FLT_MIN and subnormals */
    NPF_TEST("0.000000", "%f", FLT_MIN);
    NPF_TEST("0.000000", "%f", FLT_MIN / 2.0f);
    NPF_TEST("0.000000000000000000000000000000000000011754943", "%.45f", FLT_MIN);
#endif

    /* ===== float scientific (%e/%E) and shortest (%g/%G) ===== */

    /* Specials share npf_ftoa_rev's packed strings; the '0' flag is dropped for
       them because the payload is text rather than a number. */
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("inf", "%e", (double)INFINITY);
    NPF_TEST("INF", "%E", (double)INFINITY);
    NPF_TEST("-inf", "%e", -(double)INFINITY);
    NPF_TEST("+inf", "%+e", (double)INFINITY);
    NPF_TEST("nan", "%e", (double)NAN);
    NPF_TEST("NAN", "%E", (double)NAN);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("         inf", "%12e", (double)INFINITY);
    NPF_TEST("         inf", "%012e", (double)INFINITY);
#endif
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("inf", "%g", (double)INFINITY);
    NPF_TEST("INF", "%G", (double)INFINITY);
    NPF_TEST("-inf", "%g", -(double)INFINITY);
    NPF_TEST(" inf", "% g", (double)INFINITY);
    NPF_TEST("nan", "%g", (double)NAN);
    NPF_TEST("NAN", "%G", (double)NAN);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("inf         ", "%-12g", (double)INFINITY);
#endif
#endif

    /* A precision the conversion buffer cannot hold reports err. The longest
       output is "d.<prec>e+ddd", so %e needs 7 bytes of slack and %g needs 6. */
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("err", "%.100e", 1.0);
    NPF_TEST("ERR", "%.100E", 1.0);
    NPF_TEST("err", "%.*e", NPF_CBUF - 7, 1.0);
    NPF_TEST_RET(NPF_CBUF - 2,
                 "%.*e", NPF_CBUF - 8, 1.0);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("         err", "%12.100e", 1.0);
    NPF_TEST("err         ", "%-12.100e", 1.0);
#endif
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("err", "%.100g", 1.0);
    NPF_TEST("ERR", "%.100G", 1.0);
    NPF_TEST("err", "%.*g", NPF_CBUF - 6, 1.0);
    NPF_TEST("1", "%.*g", NPF_CBUF - 7, 1.0);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("err         ", "%-12.100g", 1.0);
#endif
#endif
    /* %a's longest output is "h.<prec>p-dddd", so it needs 8 bytes of slack. */
#if NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER == 1
    NPF_TEST("err", "%.100a", 1.0);
    NPF_TEST("ERR", "%.100A", 1.0);
    NPF_TEST("-err", "%.100a", -1.0);
    NPF_TEST("err", "%.*a", NPF_CBUF - 7, 1.0);
    NPF_TEST_RET(NPF_CBUF - 1, "%.*a", NPF_CBUF - 8, 1.0); /* "0x1.<zeros>p+0" */
    NPF_TEST("inf", "%.100a", (double)INFINITY);
#if NANOPRINTF_USE_FLOAT_SINGLE_PRECISION != 1
    NPF_TEST_RET(NPF_CBUF + 2, "%.*a", NPF_CBUF - 8, 5e-324); /* "0x0.<digits>p-1022" */
#endif
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("         err", "%12.100a", 1.0);
    NPF_TEST("        +err", "%+012.100a", 1.0);
#endif
#endif

    /* A precision at or past the edge of int. Literals saturate rather than
       wrapping negative, and no arithmetic on the way to the conversion may
       overflow: either failure lets a negative precision reach the digit
       layout, which indexes below the conversion buffer. */
    NPF_TEST("err", "%.2147483647f", 1.0);
    NPF_TEST("err", "%.2147483648f", 1.0);
    NPF_TEST("err", "%.99999999999f", 1.0);
    NPF_TEST("err", "%.*f", INT_MAX, 1.0);
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("err", "%.2147483647e", 1.0);
    NPF_TEST("err", "%.2147483648e", 1.0);
    NPF_TEST("err", "%.99999999999e", 1.0);
    NPF_TEST("err", "%.*e", INT_MAX, 1.0);
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("err", "%.2147483647g", 1.0);
    NPF_TEST("err", "%.2147483648g", 1.0);
    NPF_TEST("err", "%.99999999999g", 1.0);
    NPF_TEST("err", "%.*g", INT_MAX, 1.0);
#endif

    /* Star-supplied field width and precision. A negative star precision is
       discarded, so the conversion falls back to its default of 6. */
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("1.500e+00", "%.*e", 3, 1.5);
    NPF_TEST("1.500000e+00", "%.*e", -1, 1.5);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("      1.50e+00", "%*.*e", 14, 2, 1.5);
    NPF_TEST("1.50e+00      ", "%-*.*e", 14, 2, 1.5);
    NPF_TEST("1.50e+00      ", "%*.*e", -14, 2, 1.5);
#endif
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("1.5", "%.*g", 3, 1.5);
    NPF_TEST("1.5", "%.*g", -1, 1.5);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("           1.5", "%*.*g", 14, 2, 1.5);
    NPF_TEST("1.5           ", "%-*.*g", 14, 2, 1.5);
#endif
#endif

    /* Regression: a precision of 0 skips the fraction scaling loop, so the
       mantissa keeps raw bits that can be all ones. Nudging it for rounding used
       to wrap to zero and lose the carry, rounding 0.9999999999 down to "0". */
    NPF_TEST("1", "%.0f", 0.9999999999);
    NPF_TEST("2", "%.0f", 1.9999999999);
    NPF_TEST("10", "%.0f", 9.9999999999);
    NPF_TEST("124", "%.0f", 123.9999999999);
    NPF_TEST("3", "%.0F", 2.9999999999);
    NPF_TEST("1", "%.0f", 0.99999999999999);
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("1e+00", "%.0e", 0.9999999999);
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("1", "%.1g", 0.9999999999);
#endif

    /* Regression: "precision 0 with a zero value produces no digits, so the '0'
       flag is meaningless" is an integer rule. "%.0f" of 0 still prints "0". */
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("00000000000000000000", "%020.0f", 0.0);
    NPF_TEST("00000000", "%08.0f", 0.0);
    NPF_TEST("-0000000", "%08.0f", -0.0);
    NPF_TEST("        ", "%08.0d", 0); /* integers keep the old behavior */
    NPF_TEST("        ", "%08.0u", 0u);
    NPF_TEST("        ", "%08.0x", 0u);
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("0000000000000000e+00", "%020.0e", 0.0);
    NPF_TEST("0000e+00", "%08.0e", 0.0);
    NPF_TEST("-000e+00", "%08.0e", -0.0);
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("00000000000000000000", "%020.0g", 0.0);
    NPF_TEST("00000000", "%08.0g", 0.0);
#endif
#endif

    /* Verified against the system printf by tests/gen_eg_tests.py. */
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("0.000000e+00", "%e", 0.0); /* basic */
    NPF_TEST("0.000000E+00", "%E", 0.0); /* basic */
    NPF_TEST("-0.000000e+00", "%e", -0.0); /* basic */
    NPF_TEST("-0.000000E+00", "%E", -0.0); /* basic */
    NPF_TEST("1.500000e+00", "%e", 1.5); /* basic */
    NPF_TEST("1.500000E+00", "%E", 1.5); /* basic */
    NPF_TEST("-1.500000e+00", "%e", -1.5); /* basic */
    NPF_TEST("-1.500000E+00", "%E", -1.5); /* basic */
    NPF_TEST("1.000000e-05", "%e", 1e-5); /* basic */
    NPF_TEST("1.000000E-05", "%E", 1e-5); /* basic */
    NPF_TEST("+1.500000e+00", "%+e", 1.5); /* basic */
    NPF_TEST("-1.500000e+00", "%+e", -1.5); /* basic */
    NPF_TEST(" 1.500000e+00", "% e", 1.5); /* basic */
    NPF_TEST("-1.500000e+00", "% e", -1.5); /* basic */
    NPF_TEST("2e+00", "%.0e", 1.5); /* basic */
    NPF_TEST("-2e+00", "%.0e", -1.5); /* basic */
    NPF_TEST("1.500e+00", "%.3e", 1.5); /* basic */
    NPF_TEST("-1.500e+00", "%.3e", -1.5); /* basic */
    NPF_TEST("1.00e+00", "%.2e", 1.0); /* exponent */
    NPF_TEST("1.00E+00", "%.2E", 1.0); /* exponent */
    NPF_TEST("1.00e+09", "%.2e", 1e9); /* exponent */
    NPF_TEST("1.00E+09", "%.2E", 1e9); /* exponent */
    NPF_TEST("1.00e-09", "%.2e", 1e-9); /* exponent */
    NPF_TEST("1.00E-09", "%.2E", 1e-9); /* exponent */
#endif

#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("0", "%g", 0.0); /* basic */
    NPF_TEST("0", "%G", 0.0); /* basic */
    NPF_TEST("-0", "%g", -0.0); /* basic */
    NPF_TEST("-0", "%G", -0.0); /* basic */
    NPF_TEST("1.5", "%g", 1.5); /* basic */
    NPF_TEST("1.5", "%G", 1.5); /* basic */
    NPF_TEST("-1.5", "%g", -1.5); /* basic */
    NPF_TEST("-1.5", "%G", -1.5); /* basic */
    NPF_TEST("1e-05", "%g", 1e-5); /* basic */
    NPF_TEST("1E-05", "%G", 1e-5); /* basic */
    NPF_TEST("+1.5", "%+g", 1.5); /* basic */
    NPF_TEST("-1.5", "%+g", -1.5); /* basic */
    NPF_TEST(" 1.5", "% g", 1.5); /* basic */
    NPF_TEST("-1.5", "% g", -1.5); /* basic */
    NPF_TEST("2", "%.0g", 1.5); /* basic */
    NPF_TEST("-2", "%.0g", -1.5); /* basic */
    NPF_TEST("1.5", "%.3g", 1.5); /* basic */
    NPF_TEST("-1.5", "%.3g", -1.5); /* basic */
    NPF_TEST("1e-05", "%.1g", 1e-5); /* g-style */
    NPF_TEST("0.0001", "%.1g", 1e-4); /* g-style */
    NPF_TEST("0.1", "%.1g", 0.1); /* g-style */
    NPF_TEST("1", "%.1g", 1.0); /* g-style */
    NPF_TEST("1e+01", "%.1g", 10.0); /* g-style */
    NPF_TEST("1e-05", "%.6g", 1e-5); /* g-style */
    NPF_TEST("0.0001", "%.6g", 0.0001); /* g-style */
    NPF_TEST("100000", "%.6g", 100000.0); /* g-style */
    NPF_TEST("1e+06", "%.6g", 1000000.0); /* g-style */
    NPF_TEST("1e+02", "%.2g", 100.0); /* g-style */
    NPF_TEST("1e+06", "%.4g", 999999.0); /* g-style */
    NPF_TEST("1e+07", "%.4g", 1e7); /* g-style */
#endif

#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0.000000e+00", "%#e", 0.0); /* alt-form */
    NPF_TEST("0.000000E+00", "%#E", 0.0); /* alt-form */
    NPF_TEST("1.000000e+00", "%#e", 1.0); /* alt-form */
    NPF_TEST("1.000000E+00", "%#E", 1.0); /* alt-form */
    NPF_TEST("1.000000e+02", "%#e", 100.0); /* alt-form */
    NPF_TEST("1.000000E+02", "%#E", 100.0); /* alt-form */
    NPF_TEST("1.000000e-05", "%#e", 1e-5); /* alt-form */
    NPF_TEST("1.000000E-05", "%#E", 1e-5); /* alt-form */
    NPF_TEST("1.e+00", "%#.0e", 1.0); /* alt-form */
    NPF_TEST("1.0000e+00", "%#.4e", 1.0); /* alt-form */
#endif
#endif

#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("        0.000000e+00", "%20e", 0.0); /* width */
    NPF_TEST("0.000000e+00        ", "%-20e", 0.0); /* width */
    NPF_TEST("000000000.000000e+00", "%020e", 0.0); /* width */
    NPF_TEST("0000000000000000e+00", "%020.0e", 0.0); /* width */
    NPF_TEST("0000e+00", "%08.0e", 0.0); /* width */
    NPF_TEST("          +0.000e+00", "%+20.3e", 0.0); /* width */
    NPF_TEST("       -0.000000e+00", "%20e", -0.0); /* width */
    NPF_TEST("-0.000000e+00       ", "%-20e", -0.0); /* width */
    NPF_TEST("-00000000.000000e+00", "%020e", -0.0); /* width */
    NPF_TEST("-000000000000000e+00", "%020.0e", -0.0); /* width */
    NPF_TEST("-000e+00", "%08.0e", -0.0); /* width */
    NPF_TEST("          -0.000e+00", "%+20.3e", -0.0); /* width */
    NPF_TEST("        1.500000e+00", "%20e", 1.5); /* width */
    NPF_TEST("1.500000e+00        ", "%-20e", 1.5); /* width */
    NPF_TEST("000000001.500000e+00", "%020e", 1.5); /* width */
    NPF_TEST("0000000000000002e+00", "%020.0e", 1.5); /* width */
    NPF_TEST("0002e+00", "%08.0e", 1.5); /* width */
    NPF_TEST("          +1.500e+00", "%+20.3e", 1.5); /* width */
    NPF_TEST("       -1.500000e+00", "%20e", -1.5); /* width */
    NPF_TEST("-1.500000e+00       ", "%-20e", -1.5); /* width */
    NPF_TEST("-00000001.500000e+00", "%020e", -1.5); /* width */
    NPF_TEST("-000000000000002e+00", "%020.0e", -1.5); /* width */
    NPF_TEST("-002e+00", "%08.0e", -1.5); /* width */
    NPF_TEST("          -1.500e+00", "%+20.3e", -1.5); /* width */
#endif
#endif

#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
#if NANOPRINTF_USE_FLOAT_SINGLE_PRECISION != 1
    NPF_TEST("1.000000e+100", "%e", 1e100); /* basic */
    NPF_TEST("1.000000E+100", "%E", 1e100); /* basic */
    NPF_TEST("1.00e+100", "%.2e", 1e100); /* exponent */
    NPF_TEST("1.00E+100", "%.2E", 1e100); /* exponent */
    NPF_TEST("1.00e-100", "%.2e", 1e-100); /* exponent */
    NPF_TEST("1.00E-100", "%.2E", 1e-100); /* exponent */
#endif
#endif

    /* An integer in [2^23, 2^24) reaches digit generation with the mantissa
       already in place: no base-10 scaling of the integer part, and no fraction
       bits at all. The digits are the whole expansion, so a dropped '5' with
       nothing under it is an exact tie and rounds to even. */
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
#if NANOPRINTF_USE_FLOAT_SINGLE_PRECISION == 1
    NPF_TEST("1.234560e+07", "%.6e", 12345605.0f);
    NPF_TEST("1.23456e+07", "%.5e", 12345650.0f);
    NPF_TEST("1.234562e+07", "%.6e", 12345615.0f); /* odd kept digit rounds up */
    NPF_TEST("8.38860e+06", "%.5e", 8388605.0f);   /* below 2^23: fraction path */
#endif
#endif

#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("0.00000", "%#g", 0.0); /* alt-form */
    NPF_TEST("0.00000", "%#G", 0.0); /* alt-form */
    NPF_TEST("1.00000", "%#g", 1.0); /* alt-form */
    NPF_TEST("1.00000", "%#G", 1.0); /* alt-form */
    NPF_TEST("100.000", "%#g", 100.0); /* alt-form */
    NPF_TEST("100.000", "%#G", 100.0); /* alt-form */
    NPF_TEST("1.00000e-05", "%#g", 1e-5); /* alt-form */
    NPF_TEST("1.00000E-05", "%#G", 1e-5); /* alt-form */
    NPF_TEST("1.", "%#.0g", 1.0); /* alt-form */
    NPF_TEST("1.000", "%#.4g", 1.0); /* alt-form */
#endif
#endif

#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("                   0", "%20g", 0.0); /* width */
    NPF_TEST("0                   ", "%-20g", 0.0); /* width */
    NPF_TEST("00000000000000000000", "%020g", 0.0); /* width */
    NPF_TEST("00000000000000000000", "%020.0g", 0.0); /* width */
    NPF_TEST("00000000", "%08.0g", 0.0); /* width */
    NPF_TEST("00000000000000000000", "%020.3g", 0.0); /* width */
    NPF_TEST("                  -0", "%20g", -0.0); /* width */
    NPF_TEST("-0                  ", "%-20g", -0.0); /* width */
    NPF_TEST("-0000000000000000000", "%020g", -0.0); /* width */
    NPF_TEST("-0000000000000000000", "%020.0g", -0.0); /* width */
    NPF_TEST("-0000000", "%08.0g", -0.0); /* width */
    NPF_TEST("-0000000000000000000", "%020.3g", -0.0); /* width */
    NPF_TEST("                 1.5", "%20g", 1.5); /* width */
    NPF_TEST("1.5                 ", "%-20g", 1.5); /* width */
    NPF_TEST("000000000000000001.5", "%020g", 1.5); /* width */
    NPF_TEST("00000000000000000002", "%020.0g", 1.5); /* width */
    NPF_TEST("00000002", "%08.0g", 1.5); /* width */
    NPF_TEST("000000000000000001.5", "%020.3g", 1.5); /* width */
    NPF_TEST("                -1.5", "%20g", -1.5); /* width */
    NPF_TEST("-1.5                ", "%-20g", -1.5); /* width */
    NPF_TEST("-00000000000000001.5", "%020g", -1.5); /* width */
    NPF_TEST("-0000000000000000002", "%020.0g", -1.5); /* width */
    NPF_TEST("-0000002", "%08.0g", -1.5); /* width */
    NPF_TEST("-00000000000000001.5", "%020.3g", -1.5); /* width */
#endif
#endif

#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
#if NANOPRINTF_USE_FLOAT_SINGLE_PRECISION != 1
    NPF_TEST("1e+100", "%g", 1e100); /* basic */
    NPF_TEST("1E+100", "%G", 1e100); /* basic */
#endif
#endif

#endif /* NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS && PRECISION_FORMAT_SPECIFIERS */

    /* ===== float with precision compiled out =====

       Every conversion runs at the default precision it would have picked anyway,
       so these are the same strings the precision-enabled build produces for a
       format with no '.' in it. Values are exact in both float and double so the
       single-precision build agrees. */
#if (NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS == 1) && \
    (NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 0)
    NPF_TEST("0.000000", "%f", 0.0);
    NPF_TEST("1.500000", "%f", 1.5);
    NPF_TEST("-1.500000", "%f", -1.5);
    NPF_TEST("0.003906", "%f", 0.00390625);
    NPF_TEST("123456.000000", "%f", 123456.0);
    NPF_TEST("1.500000", "%F", 1.5);
    NPF_TEST("+1.500000", "%+f", 1.5);
    NPF_TEST(" 1.500000", "% f", 1.5);
    NPF_TEST("inf", "%f", (double)INFINITY);
    NPF_TEST("-INF", "%F", (double)-INFINITY);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("1.500000", "%#f", 1.5);
#endif
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("    1.500000", "%12f", 1.5);
    NPF_TEST("1.500000    ", "%-12f", 1.5);
    NPF_TEST("00001.500000", "%012f", 1.5);
    NPF_TEST("-0001.500000", "%012f", -1.5);
#endif

#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("0.000000e+00", "%e", 0.0);
    NPF_TEST("1.500000e+00", "%e", 1.5);
    NPF_TEST("3.906250e-03", "%e", 0.00390625);
    NPF_TEST("1.234560e+05", "%e", 123456.0);
    NPF_TEST("1.500000E+00", "%E", 1.5);
    NPF_TEST("+1.500000e+00", "%+e", 1.5);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("1.500000e+00", "%#e", 1.5);
#endif
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("  1.500000e+00", "%14e", 1.5);
    NPF_TEST("1.500000e+00  ", "%-14e", 1.5);
    NPF_TEST("-01.500000e+00", "%014e", -1.5);
#endif
#endif

#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("0", "%g", 0.0);
    NPF_TEST("1.5", "%g", 1.5);
    NPF_TEST("0.00390625", "%g", 0.00390625);
    NPF_TEST("123456", "%g", 123456.0);
    NPF_TEST("1.5", "%G", 1.5);
    NPF_TEST("+1.5", "%+g", 1.5);
#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    NPF_TEST("1.50000", "%#g", 1.5);
#endif
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("         1.5", "%12g", 1.5);
    NPF_TEST("1.5         ", "%-12g", 1.5);
    NPF_TEST("-000000001.5", "%012g", -1.5);
#endif
#endif

    /* %a's default precision is the full mantissa, which is what the
       precision-enabled build already emits when no '.' is present. */
#if NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER == 1
    NPF_TEST("0x0.0000000000000p+0", "%a", 0.0);
    NPF_TEST("0x1.8000000000000p+0", "%a", 1.5);
    NPF_TEST("-0x1.8000000000000p+0", "%a", -1.5);
    NPF_TEST("0x1.0000000000000p-8", "%a", 0.00390625);
    NPF_TEST("0x1.e240000000000p+16", "%a", 123456.0);
    NPF_TEST("0X1.8000000000000P+0", "%A", 1.5);
    NPF_TEST("+0x1.8000000000000p+0", "%+a", 1.5);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("      0x1.8000000000000p+0", "%26a", 1.5);
    NPF_TEST("0x1.8000000000000p+0      ", "%-26a", 1.5);
    NPF_TEST("-0x000001.8000000000000p+0", "%026a", -1.5);
#endif
#endif
#endif

    /* ===== a conversion whose feature is compiled out is emitted verbatim =====

       This is nanoprintf's signal that the build is misconfigured: you get either
       the right string or an obviously broken one, never a plausible wrong one.
       Note that a failed parse never runs va_arg, so the argument stays on the
       list and shifts every later conversion in the same format string. */
#if NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS == 0
    NPF_TEST("%f", "%f", 1.5);
    NPF_TEST("%F", "%F", 1.5);
    NPF_TEST("%e", "%e", 1.5);
    NPF_TEST("%g", "%g", 1.5);
    NPF_TEST("%.3f", "%.3f", 1.5);
    NPF_TEST("%Lf", "%Lf", (long double)1.5);
    NPF_TEST("[%f]", "[%f]", 1.5);
#else
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 0
    NPF_TEST("%e", "%e", 1.5);
    NPF_TEST("%E", "%E", 1.5);
    NPF_TEST("%.3e", "%.3e", 1.5);
    NPF_TEST("%+12.3E", "%+12.3E", 1.5);
    NPF_TEST("[%e]", "[%e]", 1.5);
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 0
    NPF_TEST("%g", "%g", 1.5);
    NPF_TEST("%G", "%G", 1.5);
    NPF_TEST("%.3g", "%.3g", 1.5);
    NPF_TEST("%-12.3G", "%-12.3G", 1.5);
    NPF_TEST("[%g]", "[%g]", 1.5);
#endif
#if NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER == 0
    NPF_TEST("%a", "%a", 1.5);
    NPF_TEST("%.3A", "%.3A", 1.5);
#endif
#endif
#if NANOPRINTF_USE_BINARY_FORMAT_SPECIFIERS == 0
    NPF_TEST("%b", "%b", 5u);
    NPF_TEST("%B", "%B", 5u);
    NPF_TEST("%.3b", "%.3b", 5u);
#endif
#if NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS == 0
    { int npf_wb_unused = 0; NPF_TEST("ab%n", "ab%n", &npf_wb_unused); }
#endif
#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 0
    NPF_TEST("%lld", "%lld", 5LL);
    NPF_TEST("%jd", "%jd", (long long)5);
    NPF_TEST("%zd", "%zd", (long long)5);
    NPF_TEST("%td", "%td", (long long)5);
#endif
#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 0
    NPF_TEST("%hd", "%hd", 5);
    NPF_TEST("%hhd", "%hhd", 5);
#endif
#if NANOPRINTF_USE_FIXED_WIDTH_FORMAT_SPECIFIERS == 0
    NPF_TEST("%w8d", "%w8d", 5);
    NPF_TEST("%w16u", "%w16u", 5u);
    NPF_TEST("%w32x", "%w32x", 5u);
    NPF_TEST("%wf8d", "%wf8d", 5);
    NPF_TEST("%wf64d", "%wf64d", 5);
#endif
#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 0
    NPF_TEST("%.3d", "%.3d", 5);
    NPF_TEST("%.*d", "%.*d", 3, 5);
    NPF_TEST("%.3s", "%.3s", "hello");
#if NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS == 1
    NPF_TEST("%.2f", "%.2f", 1.5);
    NPF_TEST("%.0F", "%.0F", 1.5);
    NPF_TEST("%.*f", "%.*f", 2, 1.5);
    NPF_TEST("%8.2f", "%8.2f", 1.5);
    NPF_TEST("[%.2f]", "[%.2f]", 1.5);
#if NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER == 1
    NPF_TEST("%.3e", "%.3e", 1.5);
#endif
#if NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER == 1
    NPF_TEST("%.3g", "%.3g", 1.5);
#endif
#if NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER == 1
    NPF_TEST("%.3a", "%.3a", 1.5);
#endif
#endif
#endif
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 0
    NPF_TEST("%5d", "%5d", 5);
    NPF_TEST("%-5d", "%-5d", 5);
    NPF_TEST("%05d", "%05d", 5);
#endif
#if NANOPRINTF_USE_ALT_FORM_FLAG == 0
    NPF_TEST("%#x", "%#x", 5u);
    NPF_TEST("%#o", "%#o", 5u);
#endif

    /* ===== non-standard specifiers ===== */

    /* space/plus flag non-standard on string/char */
    NPF_TEST("Hello testing", "% s", "Hello testing");
    NPF_TEST("Hello testing", "%+s", "Hello testing");
    NPF_TEST("x", "% c", 'x');
    NPF_TEST("x", "%+c", 'x');

    /* unknown flag (non-standard) */
    NPF_TEST("%kmarco", "%kmarco");

#if NANOPRINTF_USE_WIDE_FORMAT_SPECIFIERS == 0
    /* %lc and %ls need wcrtomb, so they fail to parse and print verbatim
       rather than printing the wide argument's bytes as narrow characters.
       They consume no argument, so the %d after each reads the only one. */
    NPF_TEST("%lc 7", "%lc %d", 7);
    NPF_TEST("%ls 7", "%ls %d", 7);
    NPF_TEST("%lC 7", "%lC %d", 7);
    NPF_TEST("%lS 7", "%lS %d", 7);
    NPF_TEST("[%ls] 7", "[%ls] %d", 7);
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("%-5ls 7", "%-5ls %d", 7);
#endif
#else
    /* %lc and %ls pass each wchar_t through unconverted, and npf_snprintf
       narrows it to char, so these stay ASCII; unit_vpprintf.cc covers the
       values past 0xFF. */
    NPF_TEST("wide", "%ls", L"wide");
    NPF_TEST("wide 7", "%ls %d", L"wide", 7);
    NPF_TEST("[wide]", "[%ls]", L"wide");
    NPF_TEST("", "%ls", L"");
    NPF_TEST("wi", "%lc%lc", L'w', L'i');
    NPF_TEST("wi%", "%S%C%%", L"w", L'i');
    { wchar_t const *npf_wcp = L"wide"; NPF_TEST("wide", "%ls", npf_wcp); }
#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 1
    NPF_TEST("wi", "%.2ls", L"wide");
    NPF_TEST("", "%.0ls", L"wide");
    NPF_TEST("wide", "%.9ls", L"wide");
#endif
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("  wide", "%6ls", L"wide");
    NPF_TEST("wide  ", "%-6ls", L"wide");
    NPF_TEST("  A", "%3lc", L'A');
    NPF_TEST("A  |", "%-3lc|", L'A');
#endif
#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
    NPF_TEST("12345 wide", "%lld %ls", 12345LL, L"wide");
#endif
#endif
    NPF_TEST("7 lc", "%ld lc", 7L);
    NPF_TEST("c", "%c", 'c');
    NPF_TEST("s", "%s", "s");

    /* ===== field width never truncates ===== */
#if NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS == 1
    NPF_TEST("12345", "%3d", 12345);
    NPF_TEST("-12345", "%3d", -12345);
    NPF_TEST("12345", "%3u", 12345);
    NPF_TEST("hello world", "%5s", "hello world");
    NPF_TEST("ffffffff", "%4x", UINT_MAX);
    NPF_TEST("FFFFFFFF", "%4X", UINT_MAX);
    NPF_TEST("37777777777", "%4o", UINT_MAX);
#if NANOPRINTF_USE_BINARY_FORMAT_SPECIFIERS == 1
    NPF_TEST("11111111", "%4b", 255);
#endif
#endif

    /* ===== misc ===== */
    NPF_TEST("", "");
    NPF_TEST("53000atest-20 bit", "%u%u%ctest%d %s", 5, 3000, 'a', -20, "bit");
    NPF_TEST("v", "%c", 'v');
    NPF_TEST("wv", "%cv", 'w');
    NPF_TEST("100%", "%d%%", 100);
    NPF_TEST("%42%", "%%%d%%", 42);
    NPF_TEST("abc", "a%sc", "b");
    NPF_TEST("hello 42 world", "hello %d world", 42);

#if NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS == 1
    NPF_TEST("Test100 65535", "%s%hhi %hu", "Test", (char)100, (unsigned short)0xFFFF);
#endif

    /* ===== types ===== */
#if NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS == 1
    NPF_TEST("30", "%lli", 30LL);
    NPF_TEST("-9223372036854775807", "%lli", -9223372036854775807LL);
    NPF_TEST("9223372036854775807", "%lli", 9223372036854775807LL);
    NPF_TEST("281474976710656", "%llu", 281474976710656LLU);
    NPF_TEST("18446744073709551615", "%llu", 18446744073709551615LLU);
    NPF_TEST("-2147483647", "%ji", (intmax_t)-2147483647L);
    NPF_TEST("1234567891234567", "%llx", 0x1234567891234567LLU);
#endif

    NPF_TEST_PASS_COUNT = npf_test_pass_count;
    return npf_test_fail_count;
}

#ifdef __cplusplus
}
#endif
