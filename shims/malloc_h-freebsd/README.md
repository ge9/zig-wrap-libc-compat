<malloc.h>（header のみ。FreeBSD の本物は #error なので置き換える。ZIGWRAP_SHIMS で名指し。configure が HAVE_MALLOC_H を誤検出するので自動にはしない）

# 典型的なエラーメッセージ

/home/v8xbsd/B/fbsd/10.3/usr/include/malloc.h:3:2: error: "<malloc.h> has been replaced by <stdlib.h>"
    3 | #error "<malloc.h> has been replaced by <stdlib.h>"
      |  ^
In file included from ../../deps/v8/src/base/debug/stack_trace_posix.cc:41:
In file included from ../../deps/v8/src/base/free_deleter.h:15:
../../deps/v8/src/base/platform/memory.h:127:10: error: use of undeclared identifier 'malloc_usable_size'
  127 |   return malloc_usable_size(ptr);
      |          ^~~~~~~~~~~~~~~~~~
2 errors generated.