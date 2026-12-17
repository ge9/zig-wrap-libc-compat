/*
 * malloc-h.c - includes <malloc.h>, which FreeBSD's own header rejects with #error ("replaced by <stdlib.h>").
 * Programs written for Linux (Node.js, ...) include it anyway. The opt-in shim malloc_h-freebsd provides a
 * <malloc.h> that includes <stdlib.h> and <malloc_np.h>.
 *
 * Build (fails without the shim):
 *   ZIGWRAP_SHIMS=malloc_h-freebsd zigwrap cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 malloc-h.c -o malloc-h
 * Expected output when run: "malloc.h ok"
 */
#include <malloc.h>
#include <stdio.h>

int main(void)
{
    void *p = malloc(8);
    if (!p) return 1;
    if (malloc_usable_size(p) < 8) return 1;    /* declared in <malloc_np.h> on FreeBSD */
    free(p);
    puts("malloc.h ok");
    return 0;
}
