// The real names are pinned with asm labels: the headers may redirect vsscanf to __isoc99_vsscanf.
#include <stdarg.h>
#include <stdio.h>

int zw_vsscanf(const char *, const char *, va_list) __asm__("vsscanf");
int zw_vfscanf(FILE *, const char *, va_list) __asm__("vfscanf");

int __isoc99_vsscanf(const char *s, const char *f, va_list ap) { return zw_vsscanf(s, f, ap); }
int __isoc99_vfscanf(FILE *fp, const char *f, va_list ap) { return zw_vfscanf(fp, f, ap); }
int __isoc99_vscanf(const char *f, va_list ap) { return zw_vfscanf(stdin, f, ap); }

int __isoc99_sscanf(const char *s, const char *f, ...)
{
    va_list ap; int r;
    va_start(ap, f); r = zw_vsscanf(s, f, ap); va_end(ap);
    return r;
}
int __isoc99_fscanf(FILE *fp, const char *f, ...)
{
    va_list ap; int r;
    va_start(ap, f); r = zw_vfscanf(fp, f, ap); va_end(ap);
    return r;
}
int __isoc99_scanf(const char *f, ...)
{
    va_list ap; int r;
    va_start(ap, f); r = zw_vfscanf(stdin, f, ap); va_end(ap);
    return r;
}
