/* Source-level compatibility helper for authorized applications.
 * Implements aligned allocation using the older POSIX API.
 * Not a replacement for Apple's Swift frameworks. */
#define _POSIX_C_SOURCE 200112L
#include <stdlib.h>
#include <stddef.h>
#include <errno.h>

void *ipa12_aligned_alloc(size_t alignment, size_t size) {
    if (alignment == 0 || (alignment & (alignment - 1)) || size % alignment) {
        errno = EINVAL;
        return NULL;
    }
    if (alignment < sizeof(void *)) alignment = sizeof(void *);
    void *result = NULL;
    int err = posix_memalign(&result, alignment, size ? size : alignment);
    if (err) {
        errno = err;
        return NULL;
    }
    return result;
}
