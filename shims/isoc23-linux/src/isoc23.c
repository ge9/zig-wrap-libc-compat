// The C23 variants only add the "0b" prefix handling; the old functions are used as they are.
// The real names are pinned with asm labels: the headers may redirect them.
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

long zw_strtol(const char *, char **, int) __asm__("strtol");
unsigned long zw_strtoul(const char *, char **, int) __asm__("strtoul");
long long zw_strtoll(const char *, char **, int) __asm__("strtoll");
unsigned long long zw_strtoull(const char *, char **, int) __asm__("strtoull");
intmax_t zw_strtoimax(const char *, char **, int) __asm__("strtoimax");
uintmax_t zw_strtoumax(const char *, char **, int) __asm__("strtoumax");
int zw_vsscanf(const char *, const char *, va_list) __asm__("vsscanf");
int zw_vfscanf(FILE *, const char *, va_list) __asm__("vfscanf");

long __isoc23_strtol(const char *s, char **e, int b) { return zw_strtol(s, e, b); }
unsigned long __isoc23_strtoul(const char *s, char **e, int b) { return zw_strtoul(s, e, b); }
long long __isoc23_strtoll(const char *s, char **e, int b) { return zw_strtoll(s, e, b); }
unsigned long long __isoc23_strtoull(const char *s, char **e, int b) { return zw_strtoull(s, e, b); }
intmax_t __isoc23_strtoimax(const char *s, char **e, int b) { return zw_strtoimax(s, e, b); }
uintmax_t __isoc23_strtoumax(const char *s, char **e, int b) { return zw_strtoumax(s, e, b); }

int __isoc23_vsscanf(const char *s, const char *f, va_list ap) { return zw_vsscanf(s, f, ap); }
int __isoc23_vfscanf(FILE *fp, const char *f, va_list ap) { return zw_vfscanf(fp, f, ap); }
int __isoc23_vscanf(const char *f, va_list ap) { return zw_vfscanf(stdin, f, ap); }

int __isoc23_sscanf(const char *s, const char *f, ...)
{
    va_list ap; int r;
    va_start(ap, f); r = zw_vsscanf(s, f, ap); va_end(ap);
    return r;
}
int __isoc23_fscanf(FILE *fp, const char *f, ...)
{
    va_list ap; int r;
    va_start(ap, f); r = zw_vfscanf(fp, f, ap); va_end(ap);
    return r;
}
int __isoc23_scanf(const char *f, ...)
{
    va_list ap; int r;
    va_start(ap, f); r = zw_vfscanf(stdin, f, ap); va_end(ap);
    return r;
}
