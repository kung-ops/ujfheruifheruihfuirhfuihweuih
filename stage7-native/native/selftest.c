#include "selftest.h"
#include <string.h>
int lab_check(const unsigned char *data,size_t length,unsigned fixture,GuestResult *r) {
    if (!r) return 0;
    if (!guest_run(data,length,10000,r)) return 0;
    if (fixture==0) return r->x0==42 && r->steps==6 && r->calls==0 && r->exit_code==-1 && r->output_len==0;
    if (fixture==1) {
        static const char expected[]="Hello from ARM64!\n";
        return r->x0==0 && r->steps==7 && r->calls==2 && r->exit_code==0 && r->output_len==sizeof(expected)-1 && !memcmp(r->output,expected,sizeof(expected)-1);
    }
    return 0;
}
