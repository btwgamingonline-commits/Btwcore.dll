#ifndef BTW_SPELLBOOK_RUNTIME_H
#define BTW_SPELLBOOK_RUNTIME_H

/* ClassicGrid/TES3MP 0.8.1. The spell store resolves an ID to a record
 * pointer. Spells keeps the learned pointer, while the quick menu resolves
 * the ID again. Rebind the existing ownership if a server record replaces
 * a plugin record. Spell records and spellbook packets use different
 * channels, so remember a managed grant until its definition is available. */
enum {
    SF_BOOK_OVERRIDE=0x41a7e0, SF_BOOK_PROCESSOR=0x429800, SF_BOOK_SLOT=0x7c8570,
    SF_BOOK_REQUEST=0x98a540, SF_BOOK_STORE=0x768, SF_BOOK_CHANGES=0x128,
    SF_BOOK_ACTION=0x140, SF_BOOK_QUICKKEYS=0x180, SF_BOOK_RECEIVING_KEYS=0x17cb,
    SF_BOOK_ID=0x10, SF_BOOK_RECORD_SIZE=0x68,
    SF_BOOK_ADD_POINTER=0x36cb80, SF_BOOK_REMOVE_POINTER=0x36ee60,
    SF_BOOK_ADD_ID=0x36c9a0, SF_BOOK_REMOVE_ID=0x36eaa0,
    SF_BOOK_MAX_IDS=256, SF_BOOK_MAX_ID=64
};

typedef struct { const unsigned char *begin,*end; } SfBookRange;
typedef struct { NativeString id; unsigned short slot; unsigned int type; } SfBookQuickKey;
typedef void (*SfBookProcessor)(void *,void *,void *);
typedef void (*SfBookOverride)(const void *);
typedef void (*SfBookById)(void *,const NativeString *);
typedef void (*SfBookByRecord)(void *,const void *);
static SfBookProcessor sfBookProcessOriginal;
static SfBookOverride sfBookOverrideOriginal;
static struct {
    void *client,*world;
    uint64_t guid;
    unsigned count;
    char ids[SF_BOOK_MAX_IDS][SF_BOOK_MAX_ID];
} sfBookPending;

static const char *sf_book_owned_family(const NativeString *key)
{
    const char *id=sf_native_string_data(key);
    if(!id||!key->size||key->size>=SF_BOOK_MAX_ID||id[key->size]||strlen(id)!=key->size)
        return 0;
    static const char *prefixes[]={
        "btw_skill_","btw_cast_","summon_necr_","o_s_summon_","trade_tier_",
        "btw_sphere_drop116_","btw_scroll_drop116_","btw_evasion77_",
        "btw_alchemy_adept120_","btw_best_attack82_"
    };
    for(unsigned i=0;i<sizeof(prefixes)/sizeof(prefixes[0]);++i){
        const char *suffix=sign_prefix136(id,prefixes[i]);
        if(suffix&&*suffix)
            return id;
    }
    return 0;
}

static void sf_book_set_session(void *client,void *world)
{
    uint64_t guid=0;
    if(client)
        memcpy(&guid,(const unsigned char *)client+8,sizeof(guid));
    if(sfBookPending.client==client&&sfBookPending.world==world&&sfBookPending.guid==guid)
        return;
    sfBookPending.client=client;
    sfBookPending.world=world;
    sfBookPending.guid=guid;
    sfBookPending.count=0;
}

static unsigned sf_book_pending_index(const char *id)
{
    unsigned i=0;
    for(;i<sfBookPending.count;++i)
        if(!_stricmp(sfBookPending.ids[i],id))
            break;
    return i;
}

static void sf_book_pending_forget(unsigned index)
{
    if(index<sfBookPending.count){
        --sfBookPending.count;
        if(index<sfBookPending.count)
            memcpy(sfBookPending.ids[index],sfBookPending.ids[sfBookPending.count],SF_BOOK_MAX_ID);
    }
}

static const void *sf_book_definition(void *world,const NativeString *key)
{
    return ((const void *(*)(void *,const NativeString *))(host+0x2f55b0))(
        (unsigned char *)world+SF_BOOK_STORE,key);
}

static void *sf_book_player_spells(void)
{
    SfPtr actor={0};
    if(!sf_world_player_ptr(&actor))
        return 0;
    void *stats=cb_spell_stats(&actor);
    void *spells=stats ? ((void *(*)(void *))(host+0xe0450))(stats) : 0;
    return readable(spells,0x51) ? spells : 0;
}

static unsigned sf_book_count(const SfBookRange *range,size_t stride,unsigned limit)
{
    const uintptr_t begin=(uintptr_t)range->begin,end=(uintptr_t)range->end;
    if(end<=begin)
        return 0;
    const size_t bytes=end-begin;
    return bytes%stride==0&&bytes/stride<=limit&&readable(range->begin,bytes) ?
        (unsigned)(bytes/stride) : 0;
}

static void sf_book_restore_key(void *client,const NativeString *key,const char *id)
{
    void *wm=manager();
    if(!wm)
        return;
    void **vt=*(void ***)wm;
    if(!readable(vt,0x230))
        return;
    const SfBookRange *range=(const SfBookRange *)((unsigned char *)client+SF_BOOK_QUICKKEYS);
    const unsigned count=sf_book_count(range,sizeof(SfBookQuickKey),10);
    const SfBookQuickKey *keys=(const SfBookQuickKey *)range->begin;
    const SfPtr empty={0};
    unsigned char *receiving=(unsigned char *)client+SF_BOOK_RECEIVING_KEYS;
    if(!readable(receiving,1))
        return;
    const unsigned char previous=*receiving;
    *receiving=1;
    for(unsigned i=0;i<count;++i){
        if(keys[i].type!=1||keys[i].slot<1||keys[i].slot>9)
            continue;
        const char *assigned=sf_native_string_data(&keys[i].id);
        if(assigned&&keys[i].id.size==key->size&&!_stricmp(assigned,id))
            ((void (*)(void *,int,int,const SfPtr *,const NativeString *))vt[0x228/8])(
                wm,keys[i].slot,1,&empty,key);
    }
    *receiving=previous;
}

static void sf_book_override(const void *record)
{
    const NativeString *key=(const NativeString *)((const unsigned char *)record+SF_BOOK_ID);
    const char *id=sf_book_owned_family(key);
    if(!id){
        sfBookOverrideOriginal(record);
        return;
    }
    void *world=current_world();
    void *client=world ? sf_local_player() : 0;
    sf_book_set_session(client,world);
    const void *before=client ? sf_book_definition(world,key) : 0;
    const unsigned queued=client ? sf_book_pending_index(id) : sfBookPending.count;
    void *spells=(before||queued<sfBookPending.count) ? sf_book_player_spells() : 0;
    const int learned=before&&spells&&
        ((unsigned char (*)(void *,const NativeString *))(host+0x36d1c0))(spells,key);

    sfBookOverrideOriginal(record);

    if(!spells||(!learned&&queued>=sfBookPending.count))
        return;
    const void *after=sf_book_definition(world,key);
    if(!after)
        return;
    if(learned&&before!=after){
        ((SfBookByRecord)(host+SF_BOOK_REMOVE_POINTER))(spells,before);
        ((SfBookByRecord)(host+SF_BOOK_ADD_POINTER))(spells,after);
    }
    if(queued<sfBookPending.count){
        sf_book_pending_forget(queued);
        if(!learned)
            ((SfBookById)(host+SF_BOOK_ADD_ID))(spells,key);
        sf_book_restore_key(client,key,id);
    }
}

static void sf_book_remove_available(void *spells,void *world,const SfBookRange *range,unsigned count)
{
    void *wm=manager();
    NativeString selected=borrowed("");
    if(wm&&readable(*(void **)wm,0x238))
        ((void (*)(void *,NativeString *))(*(void ***)wm)[0x230/8])(wm,&selected);
    const char *selectedId=sf_native_string_data(&selected);
    int clearSelected=0;
    for(unsigned i=0;i<count;++i){
        const NativeString *key=(const NativeString *)(range->begin+i*SF_BOOK_RECORD_SIZE+SF_BOOK_ID);
        const char *id=sf_native_string_data(key);
        if(!id||!key->size||!sf_book_definition(world,key))
            continue;
        ((SfBookById)(host+SF_BOOK_REMOVE_ID))(spells,key);
        if(selectedId&&selected.size==key->size&&!_stricmp(selectedId,id))
            clearSelected=1;
    }
    if(clearSelected){
        NativeString empty=borrowed("");
        cb_spell_window_selection(wm,&empty);
    }
    ((void (*)(NativeString *))(host+0x3d670))(&selected);
}

static void sf_book_process(void *processor,void *packet,void *basePlayer)
{
    void *client=sf_local_player(),*world=current_world();
    if(!client||!world||basePlayer!=(unsigned char *)client+8||host[SF_BOOK_REQUEST]){
        sfBookProcessOriginal(processor,packet,basePlayer);
        return;
    }
    sf_book_set_session(client,world);
    const int action=*(const int *)((unsigned char *)client+SF_BOOK_ACTION);
    if(action==0)
        sfBookPending.count=0;
    const SfBookRange *range=(const SfBookRange *)((unsigned char *)client+SF_BOOK_CHANGES);
    const unsigned count=sf_book_count(range,SF_BOOK_RECORD_SIZE,4096);
    int absentRemoval=0;
    for(unsigned i=0;i<count;++i){
        const NativeString *key=(const NativeString *)(range->begin+i*SF_BOOK_RECORD_SIZE+SF_BOOK_ID);
        const char *id=sf_book_owned_family(key);
        if(!id)
            continue;
        const unsigned pending=sf_book_pending_index(id);
        const int defined=sf_book_definition(world,key)!=0;
        if(action==2){
            sf_book_pending_forget(pending);
            if(!defined)
                absentRemoval=1;
        }else if(defined){
            sf_book_pending_forget(pending);
        }else if(pending==sfBookPending.count&&pending<SF_BOOK_MAX_IDS){
            memcpy(sfBookPending.ids[pending],id,key->size+1);
            ++sfBookPending.count;
        }
    }
    void *spells=absentRemoval ? sf_book_player_spells() : 0;
    if(spells)
        sf_book_remove_available(spells,world,range,count);
    else
        sfBookProcessOriginal(processor,packet,basePlayer);
}

static int sf_install_spellbook_runtime(void)
{
    static const unsigned char record[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,
        0x48,0x89,0x7c,0x24,0x20,0x41,0x56};
    static const unsigned char worldDispatch[]={0x48,0x8b,0xcf,0xe8,0x05,0xed,0x01,0x00,0x48,0x81,0xc7,0xc0};
    static const unsigned char processor[]={0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8d,0x15,0x63,0x0d,0x56,0x00};
    static const unsigned char request[]={0x40,0x38,0x3d,0xe5,0x0c,0x56,0x00,0x48,0x8d,0x4b,0xf8};
    static const unsigned char vector[]={0x48,0x8b,0xb7,0x30,0x01,0,0,0x48,0x8b,0xe8,0x48,0x8b,0xbf,0x28,0x01,0,0};
    static const unsigned char quick[]={0x48,0x8b,0xb3,0x80,1,0,0,0x4c,0x8b,0xab,0x88,1,0,0};
    static const unsigned char replay[]={0xc6,0x83,0xcb,0x17,0,0,1};
    static const unsigned char add[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18};
    static const unsigned char remove[]={0x40,0x53,0x48,0x83,0xec,0x20,0x4c,0x8b,0x49,0x10};
    static const unsigned char addId[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9};
    static const unsigned char removeId[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57};
    SfBookProcessor *slot=(SfBookProcessor *)(host+SF_BOOK_SLOT);
    if(!cb_spell_abi()||!sig_at(SF_BOOK_OVERRIDE,record,sizeof(record))||
        !sig_at(0x3fbad3,worldDispatch,sizeof(worldDispatch))||
        !sig_at(SF_BOOK_PROCESSOR,processor,sizeof(processor))||
        !sig_at(0x429854,request,sizeof(request))||!sig_at(0x3d01b3,vector,sizeof(vector))||
        !sig_at(0x3d6b77,quick,sizeof(quick))||!sig_at(0x4294fc,replay,sizeof(replay))||
        !sig_at(SF_BOOK_ADD_POINTER,add,sizeof(add))||!sig_at(SF_BOOK_REMOVE_POINTER,remove,sizeof(remove))||
        !sig_at(SF_BOOK_ADD_ID,addId,sizeof(addId))||!sig_at(SF_BOOK_REMOVE_ID,removeId,sizeof(removeId))||
        !readable(slot,sizeof(*slot))||*slot!=(SfBookProcessor)(host+SF_BOOK_PROCESSOR))
        return 0;
    void *trampoline=sf_make_trampoline(host+SF_BOOK_OVERRIDE,sizeof(record));
    if(!trampoline)
        return 0;
    DWORD old,ignored;
    if(!VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&old)){
        VirtualFree(trampoline,0,0x8000u);
        return 0;
    }
    sfBookProcessOriginal=*slot;
    memcpy(&sfBookOverrideOriginal,&trampoline,sizeof(trampoline));
    if(!sf_patch_jump(host+SF_BOOK_OVERRIDE,sizeof(record),(void *)sf_book_override)){
        sfBookOverrideOriginal=0;
        VirtualProtect(slot,sizeof(*slot),old,&ignored);
        VirtualFree(trampoline,0,0x8000u);
        return 0;
    }
    __atomic_store_n(slot,sf_book_process,__ATOMIC_RELEASE);
    VirtualProtect(slot,sizeof(*slot),old,&ignored);
    return 1;
}

#endif
