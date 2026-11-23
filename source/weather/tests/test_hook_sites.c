#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint32_t DWORD;
#define MEM_RELEASE 0x8000u
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define PAGE_READWRITE 4u
#define PAGE_EXECUTE_READ 0x20u
#define PAGE_EXECUTE_READWRITE 0x40u
static unsigned char host[8192],page[4096];
static unsigned char *gHost=host;
static unsigned allocations,frees,protects,flushes,failProtect;
static int readable(const void *p,size_t n) {return (uintptr_t)p>=(uintptr_t)host&&(uintptr_t)p+n<=(uintptr_t)host+sizeof(host);}
static void *VirtualAlloc(void *hint,size_t n,unsigned type,unsigned prot) {
    (void)hint;if(n!=4096||type!=(MEM_COMMIT|MEM_RESERVE)||prot!=PAGE_READWRITE)abort();++allocations;return page;
}
static int VirtualFree(void *p,size_t n,unsigned type) {if(p!=page||n||type!=MEM_RELEASE)abort();++frees;return 1;}
static int VirtualProtect(void *p,size_t n,DWORD desired,DWORD *old) {
    (void)p;(void)n;(void)desired;++protects;if(protects==failProtect)return 0;*old=PAGE_EXECUTE_READ;return 1;
}
static void *GetCurrentProcess(void){return (void *)1;}
static int FlushInstructionCache(void *p,const void *a,size_t n){(void)p;(void)a;(void)n;++flushes;return 1;}
#include "../hook_sites.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void replacement(void){}
static void prepare(void) {
    memset(host,0,sizeof(host));memset(gSites,0,sizeof(gSites));
    protects=0;failProtect=0;gSiteCount=2;
    site_prepare(gSites,64,512,0xe8,(void *)replacement);
    site_prepare(gSites+1,128,1024,0xe9,(void *)replacement);
    for(unsigned i=0;i<gSiteCount;++i)memcpy(host+gSites[i].rva,gSites[i].original,5);
}
int main(void) {
    int displacement;
    CHECK(site_disp(0x1000,0x2000,&displacement)&&displacement==0xffb);
    CHECK(!site_disp(0x1000,0x100000000ull,&displacement));
    prepare();CHECK(sites_build());CHECK(allocations==1);
    for(unsigned i=0;i<2;++i) {
        CHECK(!memcmp(host+gSites[i].rva,gSites[i].original,5)); /* preparation cannot patch the EXE */
        CHECK(gSites[i].relay[0]==0xff&&gSites[i].relay[1]==0x25);
        uintptr_t destination=0;memcpy(&destination,gSites[i].relay+6,8);CHECK(destination==(uintptr_t)replacement);
    }
    CHECK(sites_install()&&sites_owned());CHECK(!memcmp(host+64,gSites[0].patched,5));
    host[64]=0xcc;CHECK(!sites_owned());CHECK(!sites_restore());CHECK(host[64]==0xcc);
    CHECK(!memcmp(host+128,gSites[1].original,5)); /* preserve a later owner's patch */
    memcpy(host+64,gSites[0].patched,5);CHECK(sites_restore());sites_release();CHECK(frees==1);
    prepare();CHECK(sites_build());protects=0;failProtect=3;
    CHECK(!sites_install());CHECK(!memcmp(host+64,gSites[0].original,5));
    CHECK(!memcmp(host+128,gSites[1].original,5));CHECK(!gSites[0].installed&&!gSites[1].installed);
    sites_release();
    prepare();CHECK(sites_build());host[128]=0xcc;protects=0;
    CHECK(!sites_install());CHECK(!protects);CHECK(!memcmp(host+64,gSites[0].original,5));sites_release();
    prepare();failProtect=1;unsigned before=frees;CHECK(!sites_build());CHECK(!gRelayPage&&frees==before+1);
    printf("PASS relays: preparation writes no EXE bytes; E8/E9 encoding; exact destination; range guards; transactional rollback; changed-owner preservation; protection failure cleanup.\n");
}
