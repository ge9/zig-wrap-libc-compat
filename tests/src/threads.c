/*
 * threads.c - pthreads, mutex, thread-specific data with a destructor.
 *
 * Build (Linux): zigwrap cc -target x86_64-linux-gnu.2.12 threads.c -o threads -lpthread
 * Build (FreeBSD 11): zigwrap cc -target x86_64-freebsd.11.0 --sysroot ... threads.c -o threads -lpthread
 * Expected output when run: "threads ok 4000 dtors=4"
 */
#include <pthread.h>
#include <stdio.h>

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_key_t key;
static long counter;
static int dtors;

static void dtor(void *p) { (void)p; pthread_mutex_lock(&mu); dtors++; pthread_mutex_unlock(&mu); }

static void *worker(void *arg)
{
    (void)arg;
    pthread_setspecific(key, &counter);
    for (int i = 0; i < 1000; i++) { pthread_mutex_lock(&mu); counter++; pthread_mutex_unlock(&mu); }
    return NULL;
}

int main(void)
{
    pthread_t t[4];
    pthread_key_create(&key, dtor);
    for (int i = 0; i < 4; i++) pthread_create(&t[i], NULL, worker, NULL);
    for (int i = 0; i < 4; i++) pthread_join(t[i], NULL);
    printf("threads ok %ld dtors=%d\n", counter, dtors);
    return counter == 4000 && dtors == 4 ? 0 : 1;
}
