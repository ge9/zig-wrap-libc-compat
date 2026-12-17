/* zigwrap:replace  FreeBSD の <malloc.h> は #error なので、本物を include_next せずに置き換える */
#include <stdlib.h>
#include <malloc_np.h>
