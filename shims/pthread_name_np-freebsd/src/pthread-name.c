// pthread_setname_np / pthread_getname_np (古い FreeBSD の libthr には無い)
// -fno-sanitize=undefined 付きでビルドされる（zigwrap-env が付ける）
#include <pthread.h>
#include <pthread_np.h>
#include <string.h>

__attribute__((weak))
int pthread_setname_np(pthread_t tid, const char *name) {
    pthread_set_name_np(tid, name);
    return 0;
}

// pthread_get_name_np は FreeBSD 12 以降にしか無い。弱参照にして、あれば使い、無ければ空文字列を返す
extern void pthread_get_name_np(pthread_t, char *, size_t) __attribute__((weak));

__attribute__((weak))
int pthread_getname_np(pthread_t tid, char *name, size_t len) {
    if (len == 0) return 0;
    if (pthread_get_name_np) {
        pthread_get_name_np(tid, name, len);
        name[len - 1] = '\0';
    } else {
        name[0] = '\0';
    }
    return 0;
}
