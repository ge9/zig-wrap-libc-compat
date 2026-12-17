/* zigwrap:prelude zigwrap:auto  古い FreeBSD の <sys/umtx.h> は atomic_cmpset_*_long を使うのに <machine/atomic.h> を include しない。本物より前に入れる（新しい版でも無害） */
#include <sys/types.h>
#include <sys/cdefs.h>
#include <machine/atomic.h>
