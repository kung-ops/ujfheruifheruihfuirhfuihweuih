#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
void *ipa12_aligned_alloc(size_t, size_t);
int main(void) {
    for (size_t a = 1; a <= 4096; a *= 2) {
        void *p = ipa12_aligned_alloc(a, a * 2);
        assert(p && (uintptr_t)p % a == 0);
        memset(p, 0xA5, a * 2);
        assert(((unsigned char *)p)[a * 2 - 1] == 0xA5);
        free(p);
    }
    errno = 0;
    assert(!ipa12_aligned_alloc(3, 12) && errno == EINVAL);
    errno = 0;
    assert(!ipa12_aligned_alloc(16, 17) && errno == EINVAL);
    errno = 0;
    assert(!ipa12_aligned_alloc(0, 0) && errno == EINVAL);
    free(ipa12_aligned_alloc(16, 0));
    puts("PASS: alignment, memory writes and invalid arguments");
    return 0;
}
