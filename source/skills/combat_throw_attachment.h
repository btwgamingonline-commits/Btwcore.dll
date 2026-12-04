#ifndef BTW_COMBAT_THROW_ATTACHMENT_H
#define BTW_COMBAT_THROW_ATTACHMENT_H
#include <stdint.h>
#include "../integration/animation_cache187.h"
/* RC12.15. Include after NativeString/ns_make_sso/readable/gHost definitions.
 * Scene graph APIs verified against the shipped EXE and TES3MP 0.8.1 sources.
 * No projectile duplication or position offset: native releaseArrow computes
 * world position from the same Weapon Bone hierarchy and serializes it.
 * Call only on the engine gameplay thread with a currently live Animation.
 */
typedef unsigned (*CombatThrowNumParentsFn)(const void*);
typedef void *(*CombatThrowParentFn)(void*,unsigned);
typedef unsigned char (*CombatThrowChildFn)(void*,void*);
typedef void (*CombatThrowSetMatrixFn)(void*,const double*);
/* OSG precision is provider-specific. Both native getters return the stored
 * matrix by const reference (an address in the MSVC ABI). Prefer Matrixd when
 * present; the numeric Matrixf adapter widens exactly 16 floats for existing
 * immediate-copy consumers, without retaining the native matrix or node. */
typedef const float *(*CombatThrowGetMatrixfFn)(const void*);
typedef const double *(*CombatThrowGetMatrixFn)(const void*);
#ifndef COMBAT_THROW_NAME
#define COMBAT_THROW_NAME ns_make_sso
#endif
static CombatThrowNumParentsFn gThrowNumParents;
static CombatThrowParentFn gThrowParent;
static CombatThrowChildFn gThrowAddChild,gThrowRemoveChild;
static CombatThrowSetMatrixFn gThrowSetMatrix;
static CombatThrowGetMatrixfFn gThrowGetMatrixf;
static CombatThrowGetMatrixFn gThrowGetMatrix;
static int gThrowAttachmentReady;
static int gThrowMatrixReady;
static int gThrowMatrixReadReady;
/* RC12.16: retain a concrete refusal reason for a single caller-side log.
 * This is diagnostic state only; it never weakens the fail-closed guards. */
static const char *gThrowAttachmentReason="not initialized";
static const char *combat_throw_attachment_reason(void){return gThrowAttachmentReason;}

static const double *combat_throw_get_matrix_values(const void *node){
 /* Gameplay-thread only, just like every attachment API in this header.
    Callers copy the numeric result before another getter call; no returned
    OSG reference survives this call and no scene pointer is cached. */
 static double values[16];
 if(!node||!gThrowGetMatrixf)return 0;
 const float *native=gThrowGetMatrixf(node);
 if(!native||!readable(native,16u*sizeof(float)))return 0;
 for(unsigned i=0;i<16u;i++)values[i]=(double)native[i];
 return values;
}

static int combat_throw_attachment_init(void){
 static const unsigned char boneSig[]={0x48,0x89,0x5c,0x24,0x18,0x57,0x48,0x81,0xec,0x20,0x01,0x00,0x00};
 gThrowAttachmentReason="bone lookup EXE signature mismatch";
 if(!gHost||!readable(gHost+0x98f60u,sizeof(boneSig))||memcmp(gHost+0x98f60u,boneSig,sizeof(boneSig)))return 0;
 static const unsigned char showSig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 static const unsigned char resetSig[]={0x33,0xd2,0x48,0x8b,0xc8,0xe8,0x0b,0x41,0x23,0x00};
 gThrowAttachmentReason="weapon visibility EXE signature mismatch";
 if(!readable(gHost+0x6b640u,sizeof(showSig))||memcmp(gHost+0x6b640u,showSig,sizeof(showSig))||
    !readable(gHost+0x6b9dbu,sizeof(resetSig))||memcmp(gHost+0x6b9dbu,resetSig,sizeof(resetSig)))return 0;
 gThrowAttachmentReason="osg.dll not loaded";
 HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
 gThrowNumParents=(CombatThrowNumParentsFn)GetProcAddress(osg,"?getNumParents@Node@osg@@QEBAIXZ");
 gThrowParent=(CombatThrowParentFn)GetProcAddress(osg,"?getParent@Node@osg@@QEAAPEAVGroup@2@I@Z");
 gThrowAddChild=(CombatThrowChildFn)GetProcAddress(osg,"?addChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
 gThrowRemoveChild=(CombatThrowChildFn)GetProcAddress(osg,"?removeChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
 gThrowSetMatrix=(CombatThrowSetMatrixFn)GetProcAddress(osg,"?setMatrix@MatrixTransform@osg@@QEAAXAEBVMatrixd@2@@Z");
 gThrowGetMatrix=(CombatThrowGetMatrixFn)GetProcAddress(osg,"?getMatrix@MatrixTransform@osg@@QEBAAEBVMatrixd@2@XZ");
 gThrowGetMatrixf=0;
 if(!gThrowGetMatrix){
  gThrowGetMatrixf=(CombatThrowGetMatrixfFn)GetProcAddress(osg,"?getMatrix@MatrixTransform@osg@@QEBAAEBVMatrixf@2@XZ");
  if(gThrowGetMatrixf)gThrowGetMatrix=combat_throw_get_matrix_values;
 }
 gThrowAttachmentReady=gThrowNumParents&&gThrowParent&&gThrowAddChild&&gThrowRemoveChild;
 gThrowMatrixReady=gThrowSetMatrix!=0;
 gThrowMatrixReadReady=gThrowGetMatrix!=0;
 gThrowAttachmentReason=gThrowAttachmentReady?(gThrowMatrixReady?(gThrowMatrixReadReady?"ready":"OSG getMatrix export missing"):"OSG matrix export missing"):"OSG scene graph export missing";
 return gThrowAttachmentReady;
}
#ifndef COMBAT_THROW_BONE
static void *combat_throw_bone(void *anim,const char *name){
 NativeString s;COMBAT_THROW_NAME(&s,name);
 return ((void*(*)(void*,const NativeString*))(gHost+0x98f60u))(anim,&s);
}
#define COMBAT_THROW_BONE combat_throw_bone
#endif
/* The entire Weapon Bone, with its native held mesh, follows the chosen hand.
 * No node pointers survive this call. Both begin and restore find current live
 * nodes, including after first/third-person skeleton replacement. Skeletons
 * with an unexpected hierarchy fail closed instead of detaching unknown nodes.
 * Return 1 only when the requested hierarchy is present; caller must decline
 * left animation/launch if this returns 0. */
static int combat_live_creature81(void*anim){
#ifdef BTW_SUMMON_AI81
 return readable(anim,0x1c8u)&&*(void**)anim==(void*)(gHost+0x79a9b0u)&&*(void**)((char*)anim+0x1c0u)==(void*)(gHost+0x79ab08u);
#else
 (void)anim;return 0;
#endif
}
static int combat_throw_live_npc(void *anim){
 return readable(anim,0x1c8u)&&
    *(void**)anim==(void*)(gHost+0x799d30u)&&
    *(void**)((char*)anim+0x1c0u)==(void*)(gHost+0x799e88u);
}

/* Native Shield Bone state is captured as values, never as an object pointer.
 * NpcAnimation can replace its scene graph when switching first/third person
 * or recreating an actor.  `root`/`insert`/`view` are the live generation key;
 * a changed key invalidates the saved parent/matrix before any old pointer is
 * considered.  The cache stores only numeric parent identity for comparison;
 * restoration resolves a fresh node from the current Animation. */
typedef struct {
 uintptr_t anim,root,insert,parent,ref,cell;
 unsigned view,generation,parentIndex,valid;
 double matrix[16];
} CombatLeftNativeState;
#define COMBAT_LEFT_NATIVE_STATE_CAP BTW_ANIMATION_CACHE_CAP187
static CombatLeftNativeState gCombatLeftNativeState[COMBAT_LEFT_NATIVE_STATE_CAP];
static unsigned gCombatLeftNativeGeneration=1u;

static int combat_left_native_context(void *anim,uintptr_t *root,uintptr_t *insert,unsigned *view){
 int creature81=combat_live_creature81(anim);
 if(!anim||!readable(anim,creature81?0x220u:0x4ccu))return 0;
 if(root)*root=(uintptr_t)*(void**)((char*)anim+0x48u);
 if(insert)*insert=(uintptr_t)*(void**)((char*)anim+0x40u);
 if(view)*view=creature81?0u:*(unsigned*)((char*)anim+0x4c8u);
 /* A valid NpcAnimation always has both scene-graph anchors.  We only read
    their addresses here; no cached anchor is ever dereferenced. */
 return root&&insert&&*root&&*insert;
}
static CombatLeftNativeState *combat_left_native_state(void *anim,uintptr_t root,uintptr_t insert,unsigned view,int create){
 uintptr_t ref=*(uintptr_t*)((char*)anim+0xe0u),cell=*(uintptr_t*)((char*)anim+0xe8u);
 unsigned bucket=btw_animation_hash187(anim);
 CombatLeftNativeState *freeSlot=0,*oldest=0;
 for(unsigned i=0;i<BTW_ANIMATION_CACHE_PROBES187;i++){
  CombatLeftNativeState *s=&gCombatLeftNativeState[(bucket+i)&(COMBAT_LEFT_NATIVE_STATE_CAP-1u)];
  if(!s->valid){if(!freeSlot)freeSlot=s;continue;}
  if(s->anim==(uintptr_t)anim){
   if(s->root==root&&s->insert==insert&&s->view==view&&s->ref==ref&&s->cell==cell)return s;
   if(!create)return 0;
   freeSlot=s;break;
  }
  if(create&&(!oldest||(int32_t)(s->generation-oldest->generation)<0))oldest=s;
 }
 /* Restore clears an entry. Scan the entire bounded probe window so that
    a cleared snapshot cannot hide a colliding actor's native matrix. */
 if(!create)return 0;
 if(!freeSlot)freeSlot=oldest;
 if(!freeSlot)return 0;
 memset(freeSlot,0,sizeof(*freeSlot));freeSlot->anim=(uintptr_t)anim;
 freeSlot->root=root;freeSlot->insert=insert;freeSlot->view=view;
 freeSlot->ref=ref;freeSlot->cell=cell;
 freeSlot->generation=++gCombatLeftNativeGeneration;return freeSlot;
}

/* This is the exact native Shield Bone local matrix from xbase_anim_sh.nif
 * (4.0.0.2).  It is a checked-in fallback only when an older OSG build omits
 * getMatrix; it is not a 180-degree correction or a guessed hand transform. */
static const double gCombatLeftNativeShieldMatrix[16]={
 -0.9980577230, 0.0524536297,-0.0336062796,0.0,
  0.0335990265,-0.0010203607,-0.9994348884,0.0,
 -0.0524582751,-0.9986228347,-0.0007440186,0.0,
 -5.0602459908,0.3100849092,-1.2784422636,1.0};
static int combat_throw_reparent(void *bone,void *right,void *lh,int left){
 gThrowAttachmentReason="Weapon Bone or hand bone missing/aliased";
 if(!bone||!right||!lh||bone==right||bone==lh||right==lh)return 0;
 gThrowAttachmentReason="Weapon Bone does not have exactly one parent";
 if(gThrowNumParents(bone)!=1)return 0;
 void *parent=gThrowParent(bone,0),*target=left?lh:right;
 if(parent==target){gThrowAttachmentReason="ready";return 1;}
 gThrowAttachmentReason="Weapon Bone parent is neither right nor left hand";
 if(parent!=(left?right:lh))return 0;
 /* Add first so reference-counted node ownership never reaches zero. */
 gThrowAttachmentReason="OSG addChild refused";
 if(!gThrowAddChild(target,bone))return 0;
 gThrowAttachmentReason="OSG removeChild refused";
 if(!gThrowRemoveChild(parent,bone)){
  gThrowRemoveChild(target,bone);return 0;
 }
 int ok=gThrowNumParents(bone)==1&&gThrowParent(bone,0)==target;
 gThrowAttachmentReason=ok?"ready":"OSG reparent postcondition failed";
 return ok;
}
static int combat_throw_attachment_set(void *anim,int left){
 if(!gThrowAttachmentReady)return 0;
 gThrowAttachmentReason="live animation is not the verified NpcAnimation layout";
 if(!combat_throw_live_npc(anim))return 0;
 void *bone=COMBAT_THROW_BONE(anim,"Weapon Bone");
 void *right=COMBAT_THROW_BONE(anim,"Bip01 R Hand");
 void *lh=COMBAT_THROW_BONE(anim,"Bip01 L Hand");
 return combat_throw_reparent(bone,right,lh,left);
}
/* TES3MP 0.8.1 has no native Weapon Bone Left policy.  RC12.16 uses the
 * injected Shield Bone as a compatibility carrier for a CarriedLeft weapon
 * and attaches it to the live hand, eliminating the wrist fallback. */
/* Only these live left-arm/sheath nodes may participate in a carrier
 * transaction.  Keeping the table shared by capture and reparent prevents a
 * saved native parent from becoming an unverified arbitrary detach target. */
static const char *const gCombatLeftParentNames[]={
 "Bip01 L Hand","Bip01 L Wrist","Bip01 L Forearm","Bip01 L UpperArm","Bip01 L Clavicle",
 "Bip01 AxeOneHand","Bip01 BluntOneHand","Bip01 LongBladeOneHand","Bip01 MarksmanThrown","Bip01 ShortBladeOneHand",
 "Bip01 AxeTwoClose","Bip01 BluntTwoClose","Bip01 LongBladeTwoClose","Bip01 SpearTwoWide","Bip01 BluntTwoWide",
 "Bip01 MarksmanBow","Bip01 AttachShield"};
#define COMBAT_LEFT_PARENT_COUNT (sizeof(gCombatLeftParentNames)/sizeof(gCombatLeftParentNames[0]))
static int combat_left_parent_index(void *anim,void *parent){
 if(!anim||!parent)return -1;
 for(unsigned i=0;i<COMBAT_LEFT_PARENT_COUNT;i++){
  void *p=COMBAT_THROW_BONE(anim,gCombatLeftParentNames[i]);
  if(p&&p==parent)return (int)i;
 }
 return -1;
}
static int combat_left_parent_allowed(void *anim,void *parent){
 /* Some TES3MP skeletons load the left carrier below L Forearm while the
    attack KF temporarily moves it into L Hand. Accept only known nodes from
    the same left-arm chain; this fixes the idle wrist/forearm placement while
    refusing arbitrary scene-graph detaches. */
 return combat_left_parent_index(anim,parent)>=0;
}

/* Snapshot Shield Bone before the compatibility carrier moves to L Hand.
 * `bone` and its parent are live arguments from the current animation.  The
 * only retained values are a generation key, parent address for equality, and
 * the numeric Matrixd contents. */
static int combat_left_native_capture(void *anim,void *bone,void *hand){
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!combat_left_native_context(anim,&root,&insert,&view))return 0;
 if(!bone||!gThrowNumParents||gThrowNumParents(bone)!=1)return 0;
 void *parent=gThrowParent(bone,0);(void)hand;if(!parent)return 0;
 int parentIndex=combat_left_parent_index(anim,parent);if(parentIndex<0)return 0;
 CombatLeftNativeState *s=combat_left_native_state(anim,root,insert,view,1);if(!s)return 0;
 if(s->valid){s->generation=++gCombatLeftNativeGeneration;return 1;} /* Never overwrite the native snapshot with a sheath pose. */
 if(parentIndex>=5)return 0; /* A sheath is a temporary parent, not native shield state. */
 s->parent=(uintptr_t)parent;s->parentIndex=(unsigned)parentIndex;s->valid=0;
 if(gThrowGetMatrix){
  const double *live=gThrowGetMatrix(bone);
  if(live&&readable(live,sizeof(s->matrix))){memcpy(s->matrix,live,sizeof(s->matrix));s->valid=1;}
 }
 if(!s->valid){
  /* Keep the exact source-NIF value available when getMatrix is unavailable
     or fails its readability check.  This remains numeric and generation
     scoped; no native pointer is cached. */
  memcpy(s->matrix,gCombatLeftNativeShieldMatrix,sizeof(s->matrix));s->valid=1;
 }
 return 1;
}
static int combat_left_native_saved(void *anim){
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!combat_left_native_context(anim,&root,&insert,&view))return 0;
 CombatLeftNativeState *s=combat_left_native_state(anim,root,insert,view,0);return s&&s->valid;
}
static int combat_left_reparent_to(void *anim,void *bone,void *target);

/* Restore the native Shield Bone parent and local transform on the live
 * MELEE -> shield/armor transition.  A state from another root/view generation
 * is discarded; the current skeleton is resolved by name and receives the
 * exact NIF fallback matrix if no live snapshot exists. */
static int combat_left_native_restore(void *anim){
 if(!gThrowAttachmentReady||(!combat_throw_live_npc(anim)&&!combat_live_creature81(anim)))return 0;
 if(!gThrowSetMatrix||!gThrowMatrixReady)return 0;
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!combat_left_native_context(anim,&root,&insert,&view))return 0;
 void *bone=COMBAT_THROW_BONE(anim,"Shield Bone");if(!bone)return 0;
 if(gThrowNumParents(bone)!=1)return 0;
 CombatLeftNativeState *s=combat_left_native_state(anim,root,insert,view,0);
 void *parent=gThrowParent(bone,0);if(!parent)return 0;
 void *target=0;
 if(s&&s->valid&&s->parentIndex<COMBAT_LEFT_PARENT_COUNT){
  /* Resolve the target from the CURRENT animation before comparing the saved
     numeric identity.  Never pass s->parent to OSG or dereference it. */
  target=COMBAT_THROW_BONE(anim,gCombatLeftParentNames[s->parentIndex]);
  if(!target||target==(void*)bone||(uintptr_t)target!=s->parent){s=0;target=0;}
 }
 if(!target){
  /* The supplied xbase_anim_sh.nif has Shield Bone below L Hand. Other
     native layouts retain their exact captured parent/matrix above. */
  target=COMBAT_THROW_BONE(anim,"Bip01 L Hand");
  if(!target||target==bone||!combat_left_parent_allowed(anim,target))return 0;
 }
 if(parent!=target&&!combat_left_reparent_to(anim,bone,target))return 0;
 gThrowSetMatrix(bone,s?s->matrix:gCombatLeftNativeShieldMatrix);
 if(s)memset(s,0,sizeof(*s));
 return 1;
}
/* The target nodes in xbase_anim_sh.nif are the stock right-belt/back
   carriers. Keep one deterministic transform policy for local and remote
   actors: the left one-hand item uses the left belt, while a second two-hand
   item is kept laterally separate and lower on the back. */
/* Exact mirrored Weapon Bone transform from xbase_anim_sh.nif, in
 * OSG row-vector order. The left hand moves with the authored KF.
 * A sword carrier is rigid relative to that hand. */
static const double gCombatLeftHandGrip[16]={
 -0.9980577230, 0.0524536297,-0.0336062796,0.0,
  0.0335990265,-0.0010203607,-0.9994348884,0.0,
 -0.0524582751,-0.9986228347,-0.0007440186,0.0,
  6.2637395855, 0.7814806700,-2.3276989459,1.0
};
/* The weapon runs along local Y, as on the belt and back sheath nodes.
 * Roll by 180 degrees around that axis at the palm, preserving tip direction. */
static const double gCombatLeftMeleeGrip[16]={
  0.9980577230,-0.0524536297, 0.0336062796,0.0,
  0.0335990265,-0.0010203607,-0.9994348884,0.0,
  0.0524582751, 0.9986228347, 0.0007440186,0.0,
  6.2637395855, 0.7814806700,-2.3276989459,1.0
};
static const double *combat_left_grip_matrix(short type){
 return type==11?gCombatLeftHandGrip:gCombatLeftMeleeGrip;
}
static int combat_left_grip_matches(const double *live,const double *grip){
 if(!live)return 0;
 if(!gThrowGetMatrixf)return !memcmp(live,grip,sizeof(gCombatLeftHandGrip));
 /* A Matrixf provider rounds the coefficients before the adapter widens them. */
 for(unsigned i=0;i<16u;i++)if(live[i]!=(double)(float)grip[i])return 0;
 return 1;
}
static void combat_left_set_grip_matrix_mode(void *bone,short type,int paired){
 (void)paired;
 if(gThrowMatrixReady&&bone)gThrowSetMatrix(bone,combat_left_grip_matrix(type));
}
static void combat_left_set_grip_matrix(void *bone){
 combat_left_set_grip_matrix_mode(bone,-1,0);
}
static const char *combat_left_sheath_name(short type){
 switch(type){
  case 0:return "Bip01 ShortBladeOneHand";
  case 1:return "Bip01 LongBladeOneHand";
  case 2:return "Bip01 LongBladeTwoClose";
  case 3:return "Bip01 BluntOneHand";
  case 4:return "Bip01 BluntTwoClose";
  case 5:return "Bip01 BluntTwoWide";
  case 6:return "Bip01 SpearTwoWide";
  case 7:return "Bip01 AxeOneHand";
  case 8:return "Bip01 AxeTwoClose";
  case 11:return "Bip01 MarksmanThrown";
  default:return 0;
 }
}
static int combat_left_reparent_to(void *anim,void *bone,void *target){
 gThrowAttachmentReason="left carrier or sheath node missing";
 if(!bone||!target||bone==target)return 0;
 if(gThrowNumParents(bone)!=1){gThrowAttachmentReason="left carrier does not have exactly one parent";return 0;}
 void *parent=gThrowParent(bone,0);if(parent==target)return 1;
 if(!combat_left_parent_allowed(anim,parent)){gThrowAttachmentReason="left carrier parent is outside the verified hand/sheath chain";return 0;}
 /* A custom NIF can put a named attachment under the carrier. Moving the
    carrier there would cycle the scene graph. Walk only on a parent change. */
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!combat_left_native_context(anim,&root,&insert,&view))return 0;
 void *checked[64]={target};
 unsigned count=1;
 for(unsigned i=0;i<count;i++){
  void *node=checked[i];
  if(node==bone)return 0;
  if((uintptr_t)node==root||(uintptr_t)node==insert)continue;
  unsigned parents=gThrowNumParents(node);
  if(parents>sizeof(checked)/sizeof(*checked))return 0;
  for(unsigned j=0;j<parents;j++){
   void *ancestor=gThrowParent(node,j);
   if(!ancestor)return 0;
   unsigned k=0;
   while(k<count&&checked[k]!=ancestor)k++;
   if(k<count)continue;
   if(count==sizeof(checked)/sizeof(*checked))return 0;
   checked[count++]=ancestor;
  }
 }
 if(!gThrowAddChild(target,bone)){gThrowAttachmentReason="OSG addChild refused left carrier";return 0;}
 if(!gThrowRemoveChild(parent,bone)){gThrowRemoveChild(target,bone);gThrowAttachmentReason="OSG removeChild refused left carrier";return 0;}
 int ok=gThrowNumParents(bone)==1&&gThrowParent(bone,0)==target;
 if(!ok&&gThrowAddChild(parent,bone))gThrowRemoveChild(target,bone);
 gThrowAttachmentReason=ok?"ready":"left carrier reparent postcondition failed";return ok;
}
static int combat_left_set_sheath_matrix(void *bone,short type){
 if(!gThrowMatrixReady||!bone)return 0;
 double m[16];memset(m,0,sizeof(m));m[0]=m[5]=m[10]=m[15]=1.0;
 /* RC32 moved the shared one-hand anchors to the RIGHT belt. Mirror only
    this LEFT item's carrier back to its original left-belt transform:
    C = oldLeftAnchor * inverse(currentRightAnchor), OSG row-vector order.
    Verified against all four anchors in both shipped NIFs and the RC31
    fixtures, including rotated pelvis parents. No live matrix inversion. */
 int oneHand=is_onehand(type);
 static const double kOffhandLeftBeltMatrix[16]={
  -0.9584642499684236,-0.030304486170650558,-0.28359838037520624,0.0,
   0.030304472970346635,0.9778898543702582,-0.20691330831828014,0.0,
   0.2835979526541054,-0.20691308638215536,-0.9363541043386809,0.0,
   3.1011369337782306,-2.2625897269588817,-21.173986531425143,1.0};
 static const double kOffhandTwoHandX=12.0;
 if(oneHand){memcpy(m,kOffhandLeftBeltMatrix,sizeof(m));}
 else{m[12]=type==11?.85:kOffhandTwoHandX;if(type!=11)m[13]=-4.0;}
 gThrowSetMatrix(bone,m);return 1;
}
/* Resolve exactly one scene-graph carrier. Clients may expose both the
   compatibility Weapon Bone Left and native CarriedLeft aliases; selecting
   both renders one inventory item twice (left plus back). */
static const char *combat_left_carrier_name(void *anim,void **out){
 /* The actual PRT_ShieldPartHolder is attached to Shield Bone. A bow alias
    can coexist without carrying this item; never sheath the empty bow node. */
 void *p=COMBAT_THROW_BONE(anim,"Shield Bone");
 if(p){if(out)*out=p;return "Shield Bone";}
 p=COMBAT_THROW_BONE(anim,"CarriedLeft");
 if(p){if(out)*out=p;return "CarriedLeft";}
 p=COMBAT_THROW_BONE(anim,"Weapon Bone Left");
 if(p){if(out)*out=p;return "Weapon Bone Left";}
 if(out)*out=0;
 return 0;
}
static int combat_left_weapon_sheath_set(void *anim,short type){
 if(!gThrowAttachmentReady||!combat_throw_live_npc(anim))return 0;
 const char *destName=combat_left_sheath_name(type);if(!destName)return 0;
 void *dest=COMBAT_THROW_BONE(anim,destName);
 if(!dest&&is_onehand(type)){
  /* AxeOneHand is supplied by BTW. The TES3MP stock axe uses the long-blade
     anchor. All supplied one-handed anchors share the belt transform. */
  static const char *const belt[]={"Bip01 LongBladeOneHand","Bip01 ShortBladeOneHand",
    "Bip01 BluntOneHand","Bip01 AxeOneHand"};
  for(unsigned i=0;i<sizeof(belt)/sizeof(belt[0])&&!dest;i++)dest=COMBAT_THROW_BONE(anim,belt[i]);
 }
 if(!dest)return 0;
 void *carrier=0;const char *carrierName=combat_left_carrier_name(anim,&carrier);
 if(!carrier||!carrierName)return 0;
 if(!strcmp(carrierName,"Shield Bone"))combat_left_native_capture(anim,carrier,COMBAT_THROW_BONE(anim,"Bip01 L Hand"));
 int ok=combat_left_reparent_to(anim,carrier,dest);
 if(ok&&gThrowMatrixReady)combat_left_set_sheath_matrix(carrier,type);
 return ok;
}
/* RC18: independently equipped thrown item uses the existing LEFT part.
   Native Shield Bone belongs to L Forearm; authored throw uses L Hand. */
static int combat_throw_left_attachment_set(void *anim,int left){
 if(!gThrowAttachmentReady||!combat_throw_live_npc(anim))return 0;
 void *bone=COMBAT_THROW_BONE(anim,"Shield Bone");
 void *hand=COMBAT_THROW_BONE(anim,"Bip01 L Hand");
 if(!bone||!hand)return 0;
 if(!left)return combat_left_native_restore(anim);
 int moved=gThrowNumParents(bone)==1&&gThrowParent(bone,0)!=hand;
 combat_left_native_capture(anim,bone,hand);
 int ok=combat_left_reparent_to(anim,bone,hand);
 if(ok&&moved)combat_left_set_grip_matrix_mode(bone,11,0);
 return ok;
}
static int combat_left_weapon_attachment_set_mode(void *anim,short type,int paired){
 if(!gThrowAttachmentReady||(!combat_throw_live_npc(anim)&&!combat_live_creature81(anim)))return 0;
 void *hand=COMBAT_THROW_BONE(anim,"Bip01 L Hand");if(!hand)return 0;
 /* Native PRT_Shield attaches the actual CarriedLeft model to Shield Bone.
    Weapon Bone Left is the bow attachment and may exist without this model. */
 void *carrier=COMBAT_THROW_BONE(anim,"Shield Bone");
 if(!carrier)return 0;
 int moved=0;if(gThrowNumParents(carrier)==1)moved=gThrowParent(carrier,0)!=hand;
 /* Shield Bone is the native left carrier in the supplied skeleton. Snapshot
    its live parent/matrix before the first melee reparent so armor or a shield
    can put the node back exactly where the engine expects it. */
 combat_left_native_capture(anim,carrier,hand);
 int ok=combat_left_reparent_to(anim,carrier,hand);
 if(ok&&moved)combat_left_set_grip_matrix_mode(carrier,type,paired);
 return ok;
}
static int combat_left_weapon_attachment_set(void *anim){
 return combat_left_weapon_attachment_set_mode(anim,-1,0);
}
/* Restore native held-mesh visibility after an interrupted shoot follow-through.
 * The caller must additionally verify currently drawn thrown equipment. */
static int combat_throw_show_weapon(void *anim,int show){
 static const unsigned char sig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 if(!gThrowAttachmentReady||!combat_throw_live_npc(anim)||
    !readable(gHost+0x6b640u,sizeof(sig))||memcmp(gHost+0x6b640u,sig,sizeof(sig)))return 0;
 ((void(*)(void*,unsigned char))(gHost+0x6b640u))(anim,show?1:0);
 return 1;
}
#endif
