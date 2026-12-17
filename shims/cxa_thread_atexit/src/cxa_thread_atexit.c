// fix for
// ld.lld: undefined symbol: __cxa_thread_atexit
#include <pthread.h>
#include <stdlib.h>

struct tl_dtor {
    void (*fn)(void *);
    void *obj;
    struct tl_dtor *next;
};

static pthread_key_t tl_key;
static pthread_once_t tl_once = PTHREAD_ONCE_INIT;

static void tl_run(void *p) {
    struct tl_dtor *d = p;
    while (d) {
        struct tl_dtor *n = d->next;
        d->fn(d->obj);
        free(d);
        d = n;
    }
}

static void tl_init(void) {
    pthread_key_create(&tl_key, tl_run);
}

__attribute__((weak))
int __cxa_thread_atexit(void (*fn)(void *), void *obj, void *dso_handle) {
    (void)dso_handle;
    pthread_once(&tl_once, tl_init);
    struct tl_dtor *d = malloc(sizeof *d);
    if (!d) return -1;
    d->fn = fn;
    d->obj = obj;
    d->next = pthread_getspecific(tl_key);
    pthread_setspecific(tl_key, d);
    return 0;
}