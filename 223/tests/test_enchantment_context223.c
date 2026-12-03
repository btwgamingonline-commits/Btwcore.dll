/* The Windows build uses SEH finally for restoration. This fixture measures
 * the ordinary scope and nested return using the same callback code. */
#define __declspec(x)
#define __stdcall
#define __cdecl
#define __try
#define __finally
#include "../source/enchantmentfix/BTWEnchantmentFix.c"

extern void abort(void);
extern int puts(const char *);
#define CHECK(x) do { if(!(x)){puts(#x);abort();} }while(0)

static void *scoped;
static unsigned queries,hits;
static char first,second,weapon;
LPVOID WINAPI TlsGetValue(DWORD index){CHECK(index==0);return scoped;}
BOOL WINAPI TlsSetValue(DWORD index,LPVOID value){CHECK(index==0);scoped=value;return 1;}
static void *native_attack(const void *actor){CHECK(actor);++queries;return &weapon;}
static OnHit table[17];

static void native_hit(void *self,const void *target,float damage,unsigned char health,
                       const void *item,const void *caster,const float *pos,unsigned char success)
{
    (void)target;(void)damage;(void)health;(void)item;(void)pos;(void)success;
    ++hits;
    CHECK(!attackForPhysicalPacket(caster));
    if(caster==&first){
        CHECK(attackForPhysicalPacket(&second)==&weapon);
        notifyMagicHit(self,0,0,1,0,&second,0,1);
        CHECK(!attackForPhysicalPacket(&first));
    }
}
int main(void)
{
    magicCasterSlot=0;
    getAttack=native_attack;
    table[0x80/sizeof(void *)]=native_hit;
    OnHit *instance=table;
    CHECK(attackForPhysicalPacket(&first)==&weapon);
    notifyMagicHit(&instance,0,0,1,0,&first,0,1);
    CHECK(!scoped&&attackForPhysicalPacket(&first)==&weapon);
    CHECK(hits==2&&queries==3);
    puts("PASS isolated magic notifications, nested context and unchanged physical lookups");
}
