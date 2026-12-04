#include "selftest.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv) {
    if(argc!=3) {fputs("Usage: selftest standalone.macho hello.macho\n",stderr);return 2;}
    int pass=1;
    for(unsigned i=0;i<2;i++) {
        FILE *f=fopen(argv[i+1],"rb");
        if(!f) {perror(argv[i+1]);return 2;}
        unsigned char *buf=malloc(GUEST_FILE_MAX+1u);
        if(!buf){fclose(f);return 2;}
        size_t n=fread(buf,1,GUEST_FILE_MAX+1u,f);
        if(ferror(f)){free(buf);fclose(f);return 2;}
        fclose(f);
        GuestResult r; int ok=lab_check(buf,n,i,&r); free(buf);
        printf("%s: %s\n",i?"Runtime demo":"Memory demo",ok?"PASS":"FAIL");
        if(!ok)pass=0;
    }
    return pass?0:1;
}
