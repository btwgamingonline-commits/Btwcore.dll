/* Run the production handlers against the two TES3MP packet channels.
 * The fake store deliberately uses a different pointer after an ESP
 * record is overridden, just like the ClassicGrid spell store. */
#define __stdcall
#define __cdecl
#include "../source/skills/win_min.h"
extern void *mmap(void *,size_t,int,int,int,long);
extern void abort(void);
extern int puts(const char *);
extern int strcasecmp(const char *,const char *);
int _stricmp(const char *a,const char *b){ return strcasecmp(a,b); }

#define CHECK(condition) do { if(!(condition)) { puts(#condition); abort(); } } while(0)
typedef struct { union { char small[16]; char *heap; } data; size_t size,capacity; } NativeString;
typedef struct { void *mRef,*cell,*container; } SfPtr;
static unsigned char *host;
static unsigned char world[0x800],client[0x17cc],stats[0x60];
static void *keysVtable[0x270/8],**window=keysVtable;
static NativeString borrowed(const char *id)
{
    NativeString key={0};
    key.size=strlen(id);
    key.capacity=key.size<16 ? 15 : key.size;
    if(key.size<16) memcpy(key.data.small,id,key.size+1);
    else key.data.heap=(char *)id;
    return key;
}
static int readable(const void *ptr,size_t size){ return ptr!=0||size==0; }
static const char *sf_native_string_data(const NativeString *s)
{
    return s->capacity<16 ? s->data.small : s->data.heap;
}
static const char *sign_prefix136(const char *id,const char *prefix)
{
    while(*prefix){
        const int ch=(*id>='A'&&*id<='Z') ? *id+32 : *id;
        if(ch!=*prefix)
            return 0;
        ++id;++prefix;
    }
    return id;
}
static void *current_world(void){ return world; }
static void *sf_local_player(void){ return client; }
static void *manager(void){ return &window; }
static int sf_world_player_ptr(SfPtr *out){ out->mRef=client;return 1; }
static void *cb_spell_stats(const SfPtr *ptr){ return ptr->mRef==client ? stats : 0; }
static int cb_spell_abi(void){ return 1; }
static int sig_at(unsigned rva,const unsigned char *sig,size_t n){ (void)rva;(void)sig;(void)n;return 0; }
static void *sf_make_trampoline(void *entry,size_t n){ (void)entry;(void)n;return 0; }
static int sf_patch_jump(void *entry,size_t n,void *to){ (void)entry;(void)n;(void)to;return 0; }
static BOOL VirtualFree(void *p,SIZE_T size,DWORD flags){ (void)p;(void)size;(void)flags;return 1; }
BOOL VirtualProtect(void *p,SIZE_T n,DWORD mode,DWORD *old){ (void)p;(void)n;(void)mode;(void)old;return 0; }
static int cb_spell_window_selection(void *wm,const NativeString *key){ (void)wm;(void)key;return 1; }

#include "../source/skills/spellbook_runtime.h"

typedef struct { unsigned char fields[SF_BOOK_ID]; NativeString id; unsigned char more[0x38]; } Spell;
_Static_assert(sizeof(Spell)==SF_BOOK_RECORD_SIZE,"Spell stride");
_Static_assert(sizeof(SfBookQuickKey)==0x28,"quick key stride");
static Spell espTrap, runtimeTrap, heater, lateGladiator, cancelledRank, oldSessionRank, unrelated;
static const Spell *definitions[8],*learned[8];
static unsigned replacements,added,removed,engraved,normalPackets;
static void *spell_container(void *ptr){ CHECK(ptr==stats);return stats; }
static const void *definition(void *store,const NativeString *key)
{
    CHECK(store==world+SF_BOOK_STORE);
    for(unsigned i=0;i<sizeof(definitions)/sizeof(definitions[0]);++i)
        if(definitions[i]&&!_stricmp(sf_native_string_data(&definitions[i]->id),sf_native_string_data(key)))
            return definitions[i];
    return 0;
}
static unsigned char have(void *spells,const NativeString *key)
{
    CHECK(spells==stats);
    const void *expected=definition(world+SF_BOOK_STORE,key);
    for(unsigned i=0;i<sizeof(learned)/sizeof(learned[0]);++i)
        if(expected&&learned[i]==expected)
            return 1;
    return 0;
}
static void add_record(void *spells,const void *record)
{
    CHECK(spells==stats&&record);
    unsigned freeSlot=sizeof(learned)/sizeof(learned[0]);
    for(unsigned i=0;i<sizeof(learned)/sizeof(learned[0]);++i){
        if(learned[i]==record) return;
        if(!learned[i]&&i<freeSlot) freeSlot=i;
    }
    CHECK(freeSlot<sizeof(learned)/sizeof(learned[0]));
    learned[freeSlot]=record;
    ++added;
}
static void remove_record(void *spells,const void *record)
{
    CHECK(spells==stats&&record);
    for(unsigned i=0;i<sizeof(learned)/sizeof(learned[0]);++i)
        if(learned[i]==record){ learned[i]=0;++removed;return; }
}
static void add_id(void *spells,const NativeString *key)
{ add_record(spells,definition(world+SF_BOOK_STORE,key)); }
static void remove_id(void *spells,const NativeString *key)
{ remove_record(spells,definition(world+SF_BOOK_STORE,key)); }
static void choose_key(void *wm,int slot,int kind,const SfPtr *item,const NativeString *id)
{
    CHECK(wm==&window&&slot==4&&kind==1&&!item->mRef&&have(stats,id));
    CHECK(client[SF_BOOK_RECEIVING_KEYS]==1);
    ++engraved;
}
static void select_id(void *wm,NativeString *dst){ CHECK(wm==&window);*dst=borrowed(""); }
static void destroy_id(NativeString *str){ (void)str; }

static void override(const void *value)
{
    const Spell *spell=value;
    for(unsigned i=0;i<sizeof(definitions)/sizeof(definitions[0]);++i){
        if(!definitions[i]||!_stricmp(sf_native_string_data(&definitions[i]->id),sf_native_string_data(&spell->id))){
            definitions[i]=spell;++replacements;return;
        }
    }
    abort();
}

static void process(void *processor,void *packet,void *base)
{
    (void)processor;(void)packet;
    CHECK(base==client+8);
    ++normalPackets;
    const SfBookRange *range=(const SfBookRange *)(client+SF_BOOK_CHANGES);
    const Spell *items=(const Spell *)range->begin;
    const int action=*(const int *)(client+SF_BOOK_ACTION);
    for(unsigned i=0;i<sf_book_count(range,sizeof(*items),100);++i){
        if(action==2)
            remove_id(stats,&items[i].id);
        else if(definition(world+SF_BOOK_STORE,&items[i].id))
            add_id(stats,&items[i].id);
    }
}

static void jump(unsigned rva,void *fn)
{
    const unsigned char code[]={0xff,0x25,0,0,0,0};
    memcpy(host+rva,code,sizeof(code));memcpy(host+rva+sizeof(code),&fn,sizeof(fn));
}

static void notify(int action,const Spell *spells,unsigned n)
{
    SfBookRange *range=(SfBookRange *)(client+SF_BOOK_CHANGES);
    range->begin=(const unsigned char *)spells;
    range->end=range->begin+n*sizeof(*spells);
    *(int *)(client+SF_BOOK_ACTION)=action;
    sf_book_process(0,0,client+8);
}

int main(void)
{
    host=mmap(0,0xa00000,7,0x22,-1,0);
    CHECK(host!=(void *)-1&&!sf_install_spellbook_runtime());
    sfBookProcessOriginal=process;sfBookOverrideOriginal=override;
    jump(0x2f55b0,definition);jump(0xe0450,spell_container);jump(0x36d1c0,have);
    jump(SF_BOOK_ADD_POINTER,add_record);jump(SF_BOOK_REMOVE_POINTER,remove_record);
    jump(SF_BOOK_ADD_ID,add_id);jump(SF_BOOK_REMOVE_ID,remove_id);jump(0x3d670,destroy_id);
    keysVtable[0x228/8]=choose_key;keysVtable[0x230/8]=select_id;
    espTrap.id=runtimeTrap.id=borrowed("btw_cast_8_8_III");
    heater.id=borrowed("fire_bite");
    lateGladiator.id=borrowed("btw_cast_4_28_I");
    cancelledRank.id=borrowed("btw_cast_4_28_II");
    oldSessionRank.id=borrowed("btw_cast_4_28_III");
    unrelated.id=borrowed("irrelevant_record");
    definitions[0]=&espTrap;definitions[1]=&heater;
    notify(0,&espTrap,1);
    CHECK(have(stats,&espTrap.id)&&learned[0]==&espTrap);
    override(&runtimeTrap);
    CHECK(!have(stats,&espTrap.id)); /* Original quick menu fails on the new pointer. */
    override(&espTrap);
    sf_book_override(&runtimeTrap);
    CHECK(have(stats,&runtimeTrap.id)&&learned[0]==&runtimeTrap&&added==2&&removed==1);
    sf_book_override(&runtimeTrap);
    CHECK(have(stats,&runtimeTrap.id)&&added==2&&removed==1);

    const SfBookQuickKey savedKey={lateGladiator.id,4,1};
    SfBookRange *quick=(SfBookRange *)(client+SF_BOOK_QUICKKEYS);
    quick->begin=(const unsigned char *)&savedKey;quick->end=quick->begin+sizeof(savedKey);
    notify(1,&lateGladiator,1);
    CHECK(!have(stats,&lateGladiator.id)&&sfBookPending.count==1);
    sf_book_override(&unrelated);
    CHECK(sfBookPending.count==1);
    sf_book_override(&lateGladiator);
    CHECK(have(stats,&lateGladiator.id)&&engraved==1&&sfBookPending.count==0&&!client[SF_BOOK_RECEIVING_KEYS]);
    sf_book_override(&lateGladiator);
    CHECK(engraved==1);

    notify(1,&heater,1);
    const Spell removedList[]={cancelledRank,heater};
    notify(1,&cancelledRank,1);
    CHECK(sfBookPending.count==1);
    notify(2,removedList,2);
    CHECK(sfBookPending.count==0&&!have(stats,&heater.id));
    sf_book_override(&cancelledRank);
    CHECK(!have(stats,&cancelledRank.id)&&engraved==1);
    notify(1,&oldSessionRank,1);
    CHECK(sfBookPending.count==1);
    *(uint64_t *)(client+8)=2;
    sf_book_override(&oldSessionRank);
    CHECK(sfBookPending.count==0&&!have(stats,&oldSessionRank.id)&&engraved==1);
    CHECK(normalPackets==5);
    puts("PASS quick-key membership after ESP override, delayed grant, saved slot, cancelled grant and relog isolation");
    return 0;
}
