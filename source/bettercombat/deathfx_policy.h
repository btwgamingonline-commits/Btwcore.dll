#ifndef BTW_DEATHFX_POLICY_H
#define BTW_DEATHFX_POLICY_H
/* Portable policy. No actor, animation or scene pointer is dereferenced here.
   Native kill() owns death/loot; these records only bound visual work. */
#define BDFX_MAX_ACTIVE 16u
#define BDFX_MAX_RECORDS 128u
#define BDFX_KIND_ASH 0u
#define BDFX_KIND_FIRE 1u
#define BDFX_KIND_FROST 2u
#define BDFX_KIND_POISON 3u
#define BDFX_STRONG_FRACTION 0.20f
#define BDFX_ACCENT_GUARD_MS 350ull
#define BDFX_SOUND_GUARD_MS 350ull
#define BDFX_PHASE_COLLAPSE 0u
#define BDFX_PHASE_REFORM 1u
typedef struct { unsigned long long ref,cell,controller,refToken,actorToken; } BDFxKey;
typedef struct {
 BDFxKey key;
 float ageMs,durationMs,alphaStart;
 unsigned kind,tier,used,active,emitted,phase,player;
 unsigned long long sequence;
} BDFxRecord;
typedef struct {
 BDFxRecord records[BDFX_MAX_RECORDS];
 unsigned active,accepted,dropped,duplicates,reformed;
 unsigned long long sequence;
} BDFxPolicy;
static int bdfx_same_key(BDFxKey a,BDFxKey b){return a.ref==b.ref&&a.cell==b.cell&&a.controller==b.controller&&a.refToken==b.refToken&&a.actorToken==b.actorToken;}
/* A live callback may rebind the same generation after a cell/controller
   rebuild. Never dereference a stored key to find an actor. */
static int bdfx_same_actor(BDFxKey a,BDFxKey b){return a.ref==b.ref&&a.refToken==b.refToken&&a.actorToken==b.actorToken;}
static BDFxRecord *bdfx_find(BDFxPolicy *p,BDFxKey key){
 for(unsigned i=0;i<BDFX_MAX_RECORDS;i++)if(p->records[i].used&&bdfx_same_key(p->records[i].key,key))return &p->records[i];
 return 0;
}
static void bdfx_forget(BDFxPolicy *p,BDFxKey key){
 BDFxRecord *r=bdfx_find(p,key);if(!r)return;if(r->active&&p->active)p->active--;r->used=r->active=0;
}
static BDFxRecord *bdfx_start(BDFxPolicy *p,BDFxKey key,unsigned kind,unsigned tier,unsigned durationMs){
 if(!key.ref||!key.controller||!durationMs)return 0;
 if(bdfx_find(p,key)){p->duplicates++;return 0;}
 if(p->active>=BDFX_MAX_ACTIVE){p->dropped++;return 0;}
 BDFxRecord *slot=0,*old=0;
 for(unsigned i=0;i<BDFX_MAX_RECORDS;i++){
  BDFxRecord *r=&p->records[i];
  if(!r->used){slot=r;break;}
  if(!r->active&&(!old||r->sequence<old->sequence))old=r;
 }
 if(!slot)slot=old;
 if(!slot){p->dropped++;return 0;}
 slot->key=key;slot->ageMs=0;slot->durationMs=(float)durationMs;
 slot->kind=kind<=BDFX_KIND_POISON?kind:BDFX_KIND_ASH;slot->tier=tier<=3u?tier:0u;
 slot->used=slot->active=1;slot->emitted=slot->phase=slot->player=0;slot->alphaStart=0.f;slot->sequence=++p->sequence;
 p->active++;p->accepted++;return slot;
}
static int bdfx_reform(BDFxPolicy *p,BDFxRecord *r,unsigned durationMs,float alphaStart){
 if(!r||!r->used||!durationMs||r->phase==BDFX_PHASE_REFORM)return 0;
 if(!r->active&&p->active>=BDFX_MAX_ACTIVE){p->dropped++;return 0;}
 if(!(alphaStart>=0.f))alphaStart=1.f;if(alphaStart>1.f)alphaStart=1.f;
 if(!r->active)p->active++;
 r->phase=BDFX_PHASE_REFORM;r->active=1;r->emitted=0;
 r->ageMs=0.f;r->durationMs=(float)durationMs;r->alphaStart=alphaStart;
 r->sequence=++p->sequence;p->reformed++;return 1;
}
static void bdfx_advance(BDFxPolicy *p,float simulationMs){
 if(!(simulationMs>0.f)||simulationMs>10000.f)return;
 for(unsigned i=0;i<BDFX_MAX_RECORDS;i++){
  BDFxRecord *r=&p->records[i];if(!r->used||!r->active||!r->emitted)continue;
  r->ageMs+=simulationMs;
  if(r->ageMs>=r->durationMs){r->ageMs=r->durationMs;r->active=0;if(p->active)p->active--;}
 }
}
static float bdfx_collapse_alpha(float t,unsigned tier){
 /* RC21 strong tiers reach the small point at half of their finite clip.
    Tier zero retains the RC20 Dremora 16%-40% contract. */
 float end=tier?0.50f:0.40f;
 if(t<=0.16f)return 1.f;if(t>=end)return 0.f;
 float u=(t-0.16f)/(end-0.16f);return 1.f-u*u*(3.f-2.f*u);
}
static float bdfx_alpha(const BDFxRecord *r){
 if(!r||!r->used)return 1.f;
 float t=r->durationMs>0.f?r->ageMs/r->durationMs:1.f;
 if(r->phase==BDFX_PHASE_REFORM){
  float reverse=bdfx_collapse_alpha(1.f-t,r->tier);
  /* Early revival keeps opacity continuous; a completed collapse uses the
     exact reverse curve. The independent old finite NIF is not cancelled. */
  return r->alphaStart+(1.f-r->alphaStart)*reverse;
 }
 return bdfx_collapse_alpha(t,r->tier);
}
static unsigned bdfx_tier(const char *id){
 if(!id)return 0;
 const char prefix[5]={'t','i','e','r','_'};
 for(unsigned i=0;i<5;i++){char c=id[i];if(c>='A'&&c<='Z')c=(char)(c+32);if(c!=prefix[i])return 0;}
 char n=id[5];if(n<'1'||n>'3')return 0;
 char end=id[6];if(end&&end!='_'&&end!='-'&&end!=' ')return 0;
 return (unsigned)(n-'0');
}
static unsigned bdfx_kind_for_effect(int effectId){
 return effectId==14?BDFX_KIND_FIRE:effectId==16?BDFX_KIND_FROST:effectId==27?BDFX_KIND_POISON:BDFX_KIND_ASH;
}
static int bdfx_strong(float before,float after,float maximum){
 return maximum>1.f&&before>after&&after>0.f&&(before-after)/maximum>=BDFX_STRONG_FRACTION;
}
#endif
