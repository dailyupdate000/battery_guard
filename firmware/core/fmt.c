/* fmt.c -- see fmt.h */
#include "fmt.h"

typedef struct { char *p; size_t left; int n; } sink_t;

static void put(sink_t *s, char ch)
{
    if (s->left > 1) { *s->p++ = ch; s->left--; }
    s->n++;
}

static void put_str(sink_t *s, const char *str, int width, int left_align)
{
    int len = 0;
    while (str[len]) len++;
    if (!left_align) for (int i = len; i < width; i++) put(s, ' ');
    for (int i = 0; i < len; i++) put(s, str[i]);
    if (left_align) for (int i = len; i < width; i++) put(s, ' ');
}

static void put_num(sink_t *s, unsigned long v, int neg, unsigned base, int width, char pad, int left_align)
{
    char tmp[24];
    int n = 0;
    do { unsigned d = (unsigned)(v % base); tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= base; } while (v);
    int len = n + (neg ? 1 : 0);
    if (!left_align && pad == ' ') for (int i = len; i < width; i++) put(s, ' ');
    if (neg) put(s, '-');
    if (!left_align && pad == '0') for (int i = len; i < width; i++) put(s, '0');
    while (n) put(s, tmp[--n]);
    if (left_align) for (int i = len; i < width; i++) put(s, ' ');
}

int fmt_vsnprintf(char *buf, size_t size, const char *f, va_list ap)
{
    sink_t s = { buf, size, 0 };
    for (; *f; f++) {
        if (*f != '%') { put(&s, *f); continue; }
        f++;
        int left = 0; char pad = ' '; int width = 0; int lng = 0;
        if (*f == '-') { left = 1; f++; }
        if (*f == '0') { pad = '0'; f++; }
        while (*f >= '0' && *f <= '9') width = width * 10 + (*f++ - '0');
        if (*f == 'l') { lng = 1; f++; }
        switch (*f) {
        case 'd': {
            long v = lng ? va_arg(ap, long) : va_arg(ap, int);
            unsigned long u = v < 0 ? (unsigned long)(-(v + 1)) + 1u : (unsigned long)v;
            put_num(&s, u, v < 0, 10, width, pad, left);
            break; }
        case 'u': put_num(&s, lng ? va_arg(ap, unsigned long) : va_arg(ap, unsigned), 0, 10, width, pad, left); break;
        case 'x': put_num(&s, lng ? va_arg(ap, unsigned long) : va_arg(ap, unsigned), 0, 16, width, pad, left); break;
        case 's': { const char *str = va_arg(ap, const char *); put_str(&s, str ? str : "(null)", width, left); break; }
        case 'c': put(&s, (char)va_arg(ap, int)); break;
        case '%': put(&s, '%'); break;
        case 0: f--; break;
        default: put(&s, '%'); put(&s, *f); break;
        }
    }
    if (size) *s.p = 0;
    return s.n;
}

int fmt_snprintf(char *buf, size_t size, const char *f, ...)
{
    va_list ap;
    va_start(ap, f);
    int n = fmt_vsnprintf(buf, size, f, ap);
    va_end(ap);
    return n;
}

char *fmt_fixed(char *buf, int32_t value, int dec)
{
    int32_t div = 1;
    for (int i = 0; i < dec; i++) div *= 10;
    int neg = value < 0;
    uint32_t u = neg ? (uint32_t)(-(value + 1)) + 1u : (uint32_t)value;
    if (dec == 0) fmt_snprintf(buf, 14, "%s%lu", neg ? "-" : "", (unsigned long)u);
    else {
        char f[12];
        fmt_snprintf(f, sizeof f, "%%s%%lu.%%0%dlu", dec);
        fmt_snprintf(buf, 14, f, neg ? "-" : "", (unsigned long)(u / (uint32_t)div), (unsigned long)(u % (uint32_t)div));
    }
    return buf;
}
