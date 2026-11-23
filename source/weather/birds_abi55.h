#ifndef BTW_WEATHER_BIRDS_ABI55_H
#define BTW_WEATHER_BIRDS_ABI55_H
/* The exact EXE remains mandatory. NetSync owns RenderMove's ENTRY while
 * BirdsYoink owns one E8 caller. Accept only that known internal owner and
 * its complete production relay/trampoline; a generic jump is not an ABI. */
typedef int (*BirdsMoveOwnerQuery55)(void **,void **);
static int gBirdsBridgeReady55;
static unsigned gBirdsBridgeReason55;
static int birds_code55(const unsigned char *p,const unsigned char *bytes,size_t n){
    return readable(p,n)&&!memcmp(p,bytes,n);
}
static int birds_move_owner55(BirdsMoveOwnerQuery55 query){
    static const unsigned char native[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xca,0x49,0x8b,0xd8,0xe8,0x2f,0xe2,0x26,0x00};
    unsigned char *entry=gHost+0x3f250u;
    if(birds_code55(entry,native,sizeof(native)))return 1;
    void *hook=0,*original=0;
    if(!query||!query(&hook,&original)||!hook||!original||!readable(entry,sizeof(native)))return 0;
    if(entry[0]!=0xe9||entry[5]!=0x90||memcmp(entry+6,native+6,sizeof(native)-6))return 0;
    int displacement=0;memcpy(&displacement,entry+1,4);
    unsigned char *relay=entry+5+(intptr_t)displacement;
    static const unsigned char absolute[]={0xff,0x25,0,0,0,0};
    if(!readable(relay,83u)||memcmp(relay,absolute,sizeof(absolute)))return 0;
    void *destination=0;memcpy(&destination,relay+6,8);
    if(destination!=hook||original!=(void *)(relay+64)||memcmp(relay+64,native,6))return 0;
    if(relay[70]!=0x49||relay[71]!=0xbb||relay[80]!=0x41||relay[81]!=0xff||relay[82]!=0xe3)return 0;
    memcpy(&destination,relay+72,8);
    return destination==(void *)(entry+6);
}
static int birds_bridge_prepare55(BirdsMoveOwnerQuery55 query){
    gBirdsBridgeReady55=0;gBirdsBridgeReason55=0;
    if(!gBirdsConfig.enabled)return 1;
    static const unsigned char ray[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x20,0x57,0x48,0x81,0xec,0x10,0x01,0x00,0x00};
    static const unsigned char ref[]={0x48,0x8b,0x01,0x48,0x05,0x88,0x01,0x00,0x00,0xc3};
    static const unsigned char env[]={0x48,0x8b,0x05,0x49,0x18,0x5c,0x00,0xc3};
    static const unsigned char world[]={0x48,0x8b,0x01,0xc3};
    static const unsigned char call[]={0xe8,0x2e,0xe9,0xdb,0xff};
    if(!birds_code55(gHost+0x269030u,ray,sizeof(ray))||
       !birds_code55(gHost+0x2ad490u,ref,sizeof(ref))||
       !birds_code55(gHost+0x3c87c0u,env,sizeof(env))||
       !birds_code55(gHost+0x8bf70u,world,sizeof(world))||
       !readable(gHost+0x7b77a8u,8u)||
       *(uintptr_t *)(gHost+0x7b77a8u)!=(uintptr_t)(gHost+0x269030u)){
        gBirdsBridgeReason55=1;return 0;
    }
    if(!birds_code55(gHost+0x28091du,call,sizeof(call))){gBirdsBridgeReason55=2;return 0;}
    if(!birds_move_owner55(query)){gBirdsBridgeReason55=3;return 0;}
    gBirdsBridgeReady55=1;return 1;
}
static const char *birds_bridge_message55(void){
    if(!gBirdsConfig.enabled)return "BIRDS 1.2.1/RC12.55: legacy altitude bridge disabled by configuration.";
    if(gBirdsBridgeReady55)return "BIRDS 1.2.1/RC12.55: exact native/BTWNetSync renderer owner accepted; local flock is independent.";
    if(gBirdsBridgeReason55==2)return "BIRDS 1.2.1/RC12.55: legacy altitude bridge skipped: E8 caller changed; cloud/local flock initialization continues.";
    if(gBirdsBridgeReason55==3)return "BIRDS 1.2.1/RC12.55: legacy altitude bridge skipped: unknown RenderMove entry owner; cloud/local flock initialization continues.";
    return "BIRDS 1.2.1/RC12.55: legacy altitude bridge skipped: ray/RefData/environment ABI changed; cloud/local flock initialization continues.";
}
#endif
