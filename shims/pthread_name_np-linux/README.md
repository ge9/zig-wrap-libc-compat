pthread_setname_np/pthread_getname_np（prctl で代用。呼び出したスレッド自身だけ。他のスレッドは ENOSYS。glibc 2.12 未満）
