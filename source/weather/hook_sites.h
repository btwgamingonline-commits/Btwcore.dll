#ifndef BTW_WEATHER_HOOK_SITES_H
#define BTW_WEATHER_HOOK_SITES_H
/* Exact-build, main-thread E8/E9 redirects. A relay is only an absolute jump:
 * it preserves Win64 registers, stack arguments, return address and XMM args.
 * No executable cave, third-party entry hook or copied relative instruction. */
#define WEATHER_SITE_MAX 32u
typedef struct {
    unsigned rva,targetRva;
    unsigned char opcode;
    void *replacement;
    unsigned char original[5],patched[5];
    unsigned char *relay;
    int installed;
} WeatherSite;
static WeatherSite gSites[WEATHER_SITE_MAX];
static unsigned gSiteCount;
static unsigned char *gRelayPage;
static int site_disp(uintptr_t from,uintptr_t to,int *out) {
    int64_t d=(int64_t)to-(int64_t)(from+5u);
    if(d<-2147483647ll-1ll||d>2147483647ll)return 0;
    *out=(int)d;return 1;
}
static void site_prepare(WeatherSite *s,unsigned rva,unsigned target,unsigned char op,void *replacement) {
    memset(s,0,sizeof(*s));s->rva=rva;s->targetRva=target;s->opcode=op;s->replacement=replacement;
    s->original[0]=op;int d=(int)((int64_t)target-(int64_t)rva-5);
    memcpy(s->original+1,&d,4);
}
static int site_validate(const WeatherSite *s) {
    return (s->opcode==0xe8||s->opcode==0xe9)&&s->replacement&&
        readable(gHost+s->rva,5)&&!memcmp(gHost+s->rva,s->original,5);
}
static unsigned sites_bad_rva55(void){
    for(unsigned i=0;i<gSiteCount;++i)if(!site_validate(gSites+i))return gSites[i].rva;
    return 0;
}
/* A prepared legacy branch may become unsafe before main-thread activation.
 * Removing it must not rebuild/free relays used by unrelated visual sites. */
static int sites_discard_uninstalled55(unsigned rva){
    for(unsigned i=0;i<gSiteCount;++i){
        if(gSites[i].rva!=rva)continue;
        if(gSites[i].installed)return 0;
        for(unsigned j=i+1;j<gSiteCount;++j)gSites[j-1]=gSites[j];
        memset(gSites+--gSiteCount,0,sizeof(*gSites));return 1;
    }
    return 1;
}
static int sites_build(void) {
    if(!gSiteCount)return 1;
    if(gSiteCount>WEATHER_SITE_MAX)return 0;
    for(unsigned i=0;i<gSiteCount;++i)if(!site_validate(gSites+i))return 0;
    /* The supplied PE's SizeOfImage is verified before use; ASLR base is used.
     * Search a bounded near range, on the initialization worker, never a frame. */
    for(uintptr_t delta=0x1000000u;delta<=0x40000000u;delta+=0x10000u) {
        uintptr_t hint=(uintptr_t)gHost+delta;
        if(hint<(uintptr_t)gHost)break;
        gRelayPage=VirtualAlloc((void *)hint,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if(gRelayPage)break;
    }
    if(!gRelayPage)return 0;
    for(unsigned i=0;i<gSiteCount;++i) {
        WeatherSite *s=gSites+i;s->relay=gRelayPage+i*16;
        s->relay[0]=0xff;s->relay[1]=0x25;memset(s->relay+2,0,4);
        uintptr_t dest=(uintptr_t)s->replacement;memcpy(s->relay+6,&dest,8);
        int d=0;if(!site_disp((uintptr_t)(gHost+s->rva),(uintptr_t)s->relay,&d))goto fail;
        s->patched[0]=s->opcode;memcpy(s->patched+1,&d,4);
    }
    DWORD old=0;
    if(!VirtualProtect(gRelayPage,4096,PAGE_EXECUTE_READ,&old))goto fail;
    FlushInstructionCache(GetCurrentProcess(),gRelayPage,4096);return 1;
fail:
    VirtualFree(gRelayPage,0,MEM_RELEASE);gRelayPage=0;return 0;
}
static int site_write(unsigned char *where,const unsigned char *bytes) {
    DWORD old=0,unused=0;
    if(!VirtualProtect(where,5,PAGE_EXECUTE_READWRITE,&old))return 0;
    memcpy(where,bytes,5);
    int ok=VirtualProtect(where,5,old,&unused)!=0;
    FlushInstructionCache(GetCurrentProcess(),where,5);return ok;
}
static int site_restore(WeatherSite *s) {
    if(!s->installed)return 1;
    if(memcmp(gHost+s->rva,s->patched,5))return 0;
    if(!site_write(gHost+s->rva,s->original))return 0;
    s->installed=0;return 1;
}
static int sites_restore(void) {
    int ok=1;
    for(unsigned i=gSiteCount;i;--i)if(!site_restore(gSites+i-1))ok=0;
    return ok;
}
static int sites_install(void) {
    for(unsigned i=0;i<gSiteCount;++i)if(!site_validate(gSites+i))return 0;
    for(unsigned i=0;i<gSiteCount;++i) {
        WeatherSite *s=gSites+i;
        /* Mark ownership before a write so protection-restoration failures
         * also enter the rollback path. Native bytes are checked afterwards. */
        s->installed=1;
        if(!site_write(gHost+s->rva,s->patched)) {
            if(!memcmp(gHost+s->rva,s->original,5))s->installed=0;
            sites_restore();return 0;
        }
    }
    return 1;
}
static int sites_owned(void) {
    for(unsigned i=0;i<gSiteCount;++i)
        if(gSites[i].installed&&memcmp(gHost+gSites[i].rva,gSites[i].patched,5))return 0;
    return 1;
}
static void sites_release(void) {
    if(gRelayPage)VirtualFree(gRelayPage,0,MEM_RELEASE);
    gRelayPage=0;gSiteCount=0;memset(gSites,0,sizeof(gSites));
}
#endif
