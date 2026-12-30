/* Freestanding C11 math & minimal libc for M-VAVE FM-1 (JieLi pi32v2) */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

size_t strlen(const char *s)
{
    size_t n = 0u;
    if (!s) return 0u;
    while (s[n]) n++;
    return n;
}

void *memmove(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d == s || n == 0u) return dst;
    if (d < s) {
        for (size_t i = 0u; i < n; ++i) d[i] = s[i];
    } else {
        for (size_t i = n; i > 0u; --i) d[i - 1u] = s[i - 1u];
    }
    return dst;
}

static void put_ch(char *buf, size_t size, size_t *pos, char c)
{
    if (*pos + 1u < size) buf[*pos] = c;
    (*pos)++;
}

static void put_str_fmt(char *buf, size_t size, size_t *pos, const char *s, int width, int prec, int left)
{
    if (!s) s = "(null)";
    int len = (int)strlen(s);
    if (prec >= 0 && len > prec) len = prec;
    if (!left) {
        for (int p = len; p < width; ++p) put_ch(buf, size, pos, ' ');
    }
    for (int i = 0; i < len; ++i) put_ch(buf, size, pos, s[i]);
    if (left) {
        for (int p = len; p < width; ++p) put_ch(buf, size, pos, ' ');
    }
}

static void put_uint_fmt(char *buf, size_t size, size_t *pos, uint32_t u, char sign_ch, int width, int left, int zero_pad)
{
    char tmp[16];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + (u % 10u));
        u /= 10u;
    } while (u && n < 15);
    int total = n + (sign_ch ? 1 : 0);
    char pad = (zero_pad && !left) ? '0' : ' ';
    if (!left && pad == ' ') {
        for (int p = total; p < width; ++p) put_ch(buf, size, pos, ' ');
    }
    if (sign_ch) put_ch(buf, size, pos, sign_ch);
    if (!left && pad == '0') {
        for (int p = total; p < width; ++p) put_ch(buf, size, pos, '0');
    }
    while (n > 0) put_ch(buf, size, pos, tmp[--n]);
    if (left) {
        for (int p = total; p < width; ++p) put_ch(buf, size, pos, ' ');
    }
}

int snprintf(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    size_t pos = 0u;
    while (*fmt) {
        if (*fmt != '%') {
            put_ch(buf, size, &pos, *fmt++);
            continue;
        }
        fmt++;
        int left = 0, plus = 0, zero_pad = 0;
        while (*fmt == '-' || *fmt == '+' || *fmt == '0') {
            if (*fmt == '-') left = 1;
            else if (*fmt == '+') plus = 1;
            else if (*fmt == '0') zero_pad = 1;
            fmt++;
        }
        int width = 0;
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }
        int prec = -1;
        if (*fmt == '.') {
            fmt++;
            prec = 0;
            while (*fmt >= '0' && *fmt <= '9') {
                prec = prec * 10 + (*fmt - '0');
                fmt++;
            }
        }
        int is_long = 0;
        if (*fmt == 'l') { is_long = 1; fmt++; }

        if (*fmt == '%') {
            put_ch(buf, size, &pos, '%');
            fmt++;
        } else if (*fmt == 'c') {
            put_ch(buf, size, &pos, (char)va_arg(ap, int));
            fmt++;
        } else if (*fmt == 's') {
            put_str_fmt(buf, size, &pos, va_arg(ap, const char *), width, prec, left);
            fmt++;
        } else if (*fmt == 'd' || *fmt == 'i') {
            int32_t v = is_long ? (int32_t)va_arg(ap, long) : (int32_t)va_arg(ap, int);
            char sign = 0;
            uint32_t u;
            if (v < 0) { sign = '-'; u = (uint32_t)(-(v + 1)) + 1u; }
            else       { if (plus) sign = '+'; u = (uint32_t)v; }
            put_uint_fmt(buf, size, &pos, u, sign, width, left, zero_pad);
            fmt++;
        } else if (*fmt == 'u') {
            uint32_t u = is_long ? (uint32_t)va_arg(ap, unsigned long) : (uint32_t)va_arg(ap, unsigned int);
            put_uint_fmt(buf, size, &pos, u, 0, width, left, zero_pad);
            fmt++;
        } else if (*fmt) {
            put_ch(buf, size, &pos, *fmt++);
        }
    }
    if (size > 0u) {
        buf[(pos < size) ? pos : (size - 1u)] = '\0';
    }
    va_end(ap);
    return (int)pos;
}

float fabsf(float x) { return (x < 0.0f) ? -x : x; }
float fmaxf(float a, float b) { return (a > b) ? a : b; }

float floorf(float x)
{
    int32_t i = (int32_t)x;
    return (x < (float)i) ? (float)(i - 1) : (float)i;
}

float sqrtf(float x)
{
    if (x <= 0.0f) return 0.0f;
    union { float f; uint32_t u; } v = { x };
    v.u = 0x1FBD1DF5u + (v.u >> 1);
    float y = v.f;
    y = 0.5f * (y + x / y);
    y = 0.5f * (y + x / y);
    y = 0.5f * (y + x / y);
    return y;
}

float sinf(float x)
{
    const float two_pi = 6.28318530718f;
    const float pi     = 3.14159265359f;
    x -= two_pi * floorf((x + pi) / two_pi);
    float x2 = x * x;
    return x * (1.0f - x2 * (0.16666667f - x2 * (0.008333331f - x2 * (0.000198409f - x2 * 2.7526e-6f))));
}

float cosf(float x)
{
    return sinf(x + 1.57079632679f);
}

float tanf(float x)
{
    float c = cosf(x);
    if (fabsf(c) < 1e-5f) c = (c >= 0.0f) ? 1e-5f : -1e-5f;
    return sinf(x) / c;
}

float expf(float x)
{
    if (x < -80.0f) return 0.0f;
    if (x > 80.0f)  x = 80.0f;
    float z = x * 1.44269504089f;
    int32_t k = (int32_t)floorf(z);
    float f = z - (float)k;
    float p = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * 0.00961813f)));
    union { float fl; uint32_t u; } scale;
    int32_t e = k + 127;
    if (e <= 0) return 0.0f;
    if (e >= 255) e = 254;
    scale.u = (uint32_t)e << 23;
    return p * scale.fl;
}

float logf(float x)
{
    if (x <= 1e-30f) return -69.0f;
    union { float f; uint32_t u; } v = { x };
    int32_t exp2_i = (int32_t)((v.u >> 23) & 0xFFu) - 127;
    v.u = (v.u & 0x007FFFFFu) | 0x3F800000u;
    float m = v.f;
    float y = (m - 1.0f) / (m + 1.0f);
    float y2 = y * y;
    float ln_m = 2.0f * y * (1.0f + y2 * (0.33333333f + y2 * (0.2f + y2 * 0.14285714f)));
    return ln_m + (float)exp2_i * 0.69314718056f;
}

float powf(float base, float exponent)
{
    if (base <= 0.0f) return 0.0f;
    return expf(exponent * logf(base));
}
