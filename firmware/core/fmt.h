/* fmt.h -- tiny printf replacement (no float, ~1 KB of code instead of the
 * 10+ KB of the C library printf). Supports: %d %u %ld %lu %x %lx %s %c %%,
 * width and '0' / '-' flags, e.g. "%5d" "%-8s" "%04x".
 * Fixed-point helper: fmt_fixed(buf, 12345, 3) -> "12.345". */
#ifndef FMT_H
#define FMT_H
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

int  fmt_vsnprintf(char *buf, size_t size, const char *f, va_list ap);
int  fmt_snprintf(char *buf, size_t size, const char *f, ...);
/* value / 10^dec with dec decimals; returns buf. buf >= 14 bytes. */
char *fmt_fixed(char *buf, int32_t value, int dec);

#endif
