#include "guest.h"
#include <stdlib.h>
#include <string.h>
#define HALT UINT64_C(0xfffffffffffffff0)
#define STACK UINT64_C(0x2000000)
#define MAX_REGIONS 64
#define CHECK(cond,msg) do { if (!(cond)) { r->error=msg; goto done; } } while(0)
typedef struct { uint64_t va, size, fo, fs; unsigned prot; unsigned char *buf; } Region;
static uint64_t le(const unsigned char *p,unsigned n) { uint64_t v=0; for(unsigned i=0;i<n;i++) v|=(uint64_t)p[i]<<(8*i); return v; }
static void store(unsigned char *p,uint64_t v,unsigned n) { for(unsigned i=0;i<n;i++) p[i]=(unsigned char)(v>>(8*i)); }
static uint64_t sx(uint64_t a,unsigned bits) { uint64_t s=UINT64_C(1)<<(bits-1); return (a^s)-s; }
static int fits(uint64_t off,uint64_t n,uint64_t size) { return off<=size && n<=size-off; }
static unsigned char *access_mem(Region *regions,unsigned count,uint64_t addr,uint64_t n,unsigned perm) {
 for(unsigned i=0;i<count;i++) { Region *a=&regions[i]; if ((a->prot&perm)==perm && addr>=a->va && fits(addr-a->va,n,a->size)) return a->buf+(size_t)(addr-a->va); } return NULL;
}
static uint64_t reg(uint64_t *x,unsigned i,uint64_t sp,int use_sp) { return i==31?(use_sp?sp:0):x[i]; }
static void put(uint64_t *x,unsigned i,uint64_t *sp,int use_sp,uint64_t value) { if(i<31)x[i]=value; else if(use_sp)*sp=value; }
int guest_run(const unsigned char *d,size_t len,unsigned limit,GuestResult *r) {
 if(!r)return 0;
 memset(r,0,sizeof(*r)); r->exit_code=-1;
 Region regions[MAX_REGIONS+1]={{0}}; unsigned count=0; int ok=0;
 uint64_t x[31]={0},sp=STACK+65536,pc=0,total=0,entryoff=0; int have_entry=0;
 x[30]=HALT;
 CHECK(d && len>=32 && len<=GUEST_FILE_MAX,"Invalid executable size");
 CHECK(limit && limit<=100000,"Invalid instruction limit");
 CHECK(le(d,4)==0xfeedfacf && le(d+4,4)==0x0100000c && !(le(d+8,4)&0xffffff) && le(d+12,4)==2,"Expected thin generic ARM64 MH_EXECUTE");
 CHECK(!(le(d+24,4)&4),"Dynamic executables unsupported");
 uint64_t ncmd=le(d+16,4),sz=le(d+20,4),off=32,end=32+sz;
 CHECK(end<=len && ncmd<=sz/8 && ncmd<=128,"Invalid command table");
 for(uint64_t i=0;i<ncmd;i++) {
  CHECK(fits(off,8,end),"Truncated command");
  uint64_t cmd=le(d+off,4),cl=le(d+off+4,4);
  CHECK(cl>=8 && !(cl%8) && fits(off,cl,end),"Invalid command size");
  if(cmd==0x19) {
   CHECK(cl==72 && !le(d+off+64,4),"Only section-free segments supported");
   uint64_t va=le(d+off+24,8),vs=le(d+off+32,8),fo=le(d+off+40,8),fs=le(d+off+48,8);
   unsigned maxp=(unsigned)le(d+off+56,4),p=(unsigned)le(d+off+60,4);
   CHECK(fs<=vs && fits(fo,fs,len) && !(p&~7u) && !(p&~maxp) && (p&6)!=6,"Invalid segment permissions or file range");
   if(!memcmp(d+off+8,"__PAGEZERO\0\0\0\0\0\0",16) && !fs && !p) { off+=cl; continue; }
   CHECK(count<MAX_REGIONS && vs && vs<=GUEST_FILE_MAX-total && va>=0x10000 && fits(va,vs,STACK),"Guest memory range invalid");
   for(unsigned j=0;j<count;j++) CHECK(va>=regions[j].va+regions[j].size || regions[j].va>=va+vs,"Overlapping segments");
   Region *a=&regions[count++]; *a=(Region){va,vs,fo,fs,p,NULL}; a->buf=calloc(1,(size_t)vs);
   CHECK(a->buf,"Allocation failed"); memcpy(a->buf,d+fo,(size_t)fs); total+=vs;
  } else if(cmd==0x80000028) {
   CHECK(cl==24 && !have_entry && le(d+off+16,8)<=65536,"Invalid LC_MAIN"); have_entry=1; entryoff=le(d+off+8,8);
  } else { CHECK(0,"Unsupported load command"); }
  off+=cl;
 }
 CHECK(off==end && have_entry && entryoff>=end,"Missing or invalid entry point");
 unsigned matches=0;
 for(unsigned i=0;i<count;i++){ Region *a=&regions[i]; if((a->prot&4) && entryoff>=a->fo && fits(entryoff-a->fo,4,a->fs)){pc=a->va+entryoff-a->fo; matches++;} }
 CHECK(matches==1 && !(pc%4),"Invalid entry point");
 regions[count++]=(Region){STACK,65536,0,0,3,calloc(1,65536)};
 CHECK(regions[count-1].buf,"Stack allocation failed");
 while(pc!=HALT){
  CHECK(r->steps<limit,"Instruction limit exceeded");
  unsigned char *p=access_mem(regions,count,pc,4,4);
  CHECK(!(pc%4) && p,"Invalid instruction address");
  uint32_t ins=(uint32_t)le(p,4); uint64_t old=pc; pc+=4; r->steps++;
  unsigned rd=ins&31,rn=(ins>>5)&31,rm=(ins>>16)&31;
  if(ins==0xd4000fe1){
   r->calls++;
   if(x[8]==1){ CHECK(x[1]<=GUEST_OUTPUT_MAX-r->output_len,"Guest output limit exceeded"); if(x[1]){p=access_mem(regions,count,x[0],x[1],1); CHECK(p,"Invalid guest output pointer"); memcpy(r->output+r->output_len,p,(size_t)x[1]);r->output_len+=(size_t)x[1];} x[0]=x[1]; }
   else if(x[8]==2){CHECK(x[0]<=255,"Invalid guest exit status");r->exit_code=(int)x[0];pc=HALT;}
   else if(x[8]==3){x[0]=1;} else {CHECK(0,"Unsupported guest service");}
  } else if((ins&0xff800000)==0xd2800000){put(x,rd,&sp,0,(uint64_t)((ins>>5)&0xffff)<<(16*((ins>>21)&3)));}
  else if((ins&0xbf800000)==0x91000000){uint64_t imm=(uint64_t)((ins>>10)&0xfff)<<((ins&(1u<<22))?12:0);put(x,rd,&sp,1,reg(x,rn,sp,1)+((ins&(1u<<30))?0-imm:imm));}
  else if((ins&0xbfe0fc00)==0x8b000000){uint64_t val=reg(x,rm,sp,0);put(x,rd,&sp,0,reg(x,rn,sp,0)+((ins&(1u<<30))?0-val:val));}
  else if((ins&0xfe000000)==0xb4000000){if((reg(x,rd,sp,0)!=0)==((ins&(1u<<24))!=0))pc=old+4*sx((ins>>5)&0x7ffff,19);}
  else if((ins&0x7c000000)==0x14000000){if(ins&(1u<<31))x[30]=pc;pc=old+4*sx(ins&0x3ffffff,26);}
  else if((ins&0xfffffc1f)==0xd65f0000){pc=reg(x,rn,sp,0);}
  else if((ins&0xffc00000)==0xf9000000 || (ins&0xffc00000)==0xf9400000){uint64_t addr=reg(x,rn,sp,1),delta=((ins>>10)&0xfff)*8;CHECK(addr<=UINT64_MAX-delta,"Guest address overflow");addr+=delta;int load=(ins&(1u<<22))!=0;p=access_mem(regions,count,addr,8,load?1:2);CHECK(p,"Guest memory access denied");if(load)put(x,rd,&sp,0,le(p,8));else store(p,reg(x,rd,sp,0),8);}
  else if((ins&0x9f000000)==0x10000000){put(x,rd,&sp,0,old+sx((((ins>>5)&0x7ffff)<<2)|((ins>>29)&3),21));}
  else {CHECK(ins==0xd503201f,"Unsupported ARM64 instruction");}
 }
 r->x0=x[0];ok=1;
 done: for(unsigned i=0;i<count;i++)free(regions[i].buf);return ok;
}
