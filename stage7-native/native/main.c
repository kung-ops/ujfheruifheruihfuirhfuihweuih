#include "guest.h"
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
int main(int argc,char **argv){
 if(argc!=2){fprintf(stderr,"usage: guest FILE.macho\n");return 2;}
 FILE *f=fopen(argv[1],"rb");if(!f){perror("open");return 1;}
 unsigned char *buf=malloc(GUEST_FILE_MAX+1u);if(!buf){fclose(f);return 1;}
 size_t n=fread(buf,1,GUEST_FILE_MAX+1u,f);if(ferror(f)){fclose(f);free(buf);return 1;}fclose(f);
 GuestResult r;int ok=guest_run(buf,n,10000,&r);free(buf);
 if(!ok){fprintf(stderr,"ERROR: %s\n",r.error);return 1;}
 printf("Guest output: '");for(size_t i=0;i<r.output_len;i++){unsigned c=r.output[i];if(c>=32&&c<=126&&c!='\\'&&c!='\'')putchar((int)c);else if(c==10)printf("\\n");else printf("\\x%02x",c);}puts("'");
 printf("Native result x0=%" PRIu64 "; instructions=%u; services=%u; exit=%d\n",r.x0,r.steps,r.calls,r.exit_code);return 0;
}
