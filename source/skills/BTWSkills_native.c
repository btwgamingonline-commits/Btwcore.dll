#include "../integration/host_fingerprint.h"
#include "../integration/module_api.h"
#include "win_min.h"
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
#include "ui_logic.h"
#include "skill_catalog.h"
#include "stealth_edge.h"
#include "boss_api83.h"
#include "boss_policy83.h"
#include "projectile_lifetime182.h"
#include "../brutalcombat/BTWBrutalCombat.h"
int _fltused=0;
int _vsnprintf(char *,size_t,const char *,__builtin_va_list);
static int safe_format(char *out,size_t cap,const char *fmt,...){
 if(!cap)return -1;__builtin_va_list args;__builtin_va_start(args,fmt);
 int r=_vsnprintf(out,cap,fmt,args);__builtin_va_end(args);out[cap-1]=0;
 if(r<0||(size_t)r>=cap){size_t cut=cap-1;while(cut>0&&((unsigned char)out[cut-1]&0xc0)==0x80)--cut;if(cut>0&&((unsigned char)out[cut-1]&0x80))--cut;out[cut]=0;}return r;
}
#define _snprintf safe_format
/* Local-only postprocess toggle exported by embedded BetterCombat. */
extern void BTW_SetStealthFx(int enabled);
void BTWAudio119_Play(int clip);
extern int BTWOblivion_UIInput57(int eventCode);

typedef struct {union {char small[16];char *heap;} data;uint64_t size,capacity;} NativeString;
typedef struct {float r,g,b,a;} Colour;
typedef struct {int x,y;} NativePoint;
typedef ULONG_PTR UINT_PTR;
typedef void *HWND;
typedef void (CALLBACK *TIMERPROC)(HWND,UINT,UINT_PTR,DWORD);
typedef UINT_PTR (WINAPI *SetTimerFn)(HWND,UINT_PTR,UINT,TIMERPROC);
_Static_assert(sizeof(NativeString)==32,"MSVC string ABI");
typedef struct __attribute__((packed)) { short effectId; signed char skill,attribute; int range,area,duration,magnMin,magnMax; } SfEnam;
typedef struct { SfEnam *begin,*end,*capacity; } SfEffectList;
_Static_assert(sizeof(SfEnam)==24,"TES3MP ENAM ABI");

#define CLASS_COUNT 9
#define SKILL_COUNT 31
#define COMMON_COUNT 9
#define RESOURCE_COUNT 5
#define LINE_COUNT 96
#define AURA_COUNT 12

static unsigned char *host;
static wchar_t logpath[MAX_PATH],iniPath[MAX_PATH],denySoundPath[MAX_PATH],learnSoundPath[MAX_PATH];
static int denySound=0,learnSound=1;
static uintptr_t guiLo,guiHi;
static char skillIconPath[CLASS_COUNT][SKILL_COUNT][MAX_PATH];
static char masteryIconPath[CLASS_COUNT][MAX_PATH];
static char commonIconPath110[COMMON_COUNT][MAX_PATH];
static const char *iconFolders110[CLASS_COUNT]={"healer","mage","sorcerer","warrior","defender","smith","archer","assassin","alchemist"};
static wchar_t dodgeSoundPath77[MAX_PATH];
static DWORD uiThread;static int busy,enabled;static SetTimerFn setTimerFn;static UINT_PTR uiTimerId;

static void *(*gui_instance)(void),*(*create_root)(void *,const NativeString *,const NativeString *,int,int,int,int,unsigned,const NativeString *,const NativeString *);
static void *(*create_widget)(void *,const NativeString *,const NativeString *,int,int,int,int,unsigned,const NativeString *);
static void (*widget_visible)(void *,unsigned char),(*button_selected)(void *,unsigned char),(*widget_enabled)(void *,unsigned char);
static unsigned char (*visible)(void *);
static void (*set_coord)(void *,int,int,int,int),(*font_height)(void *,int),(*text_align)(void *,unsigned);
static void (*ustring_ctor)(void *,const char *),(*ustring_dtor)(void *),(*text_caption)(void *,const void *);
static void (*edit_font)(void *,int),(*edit_align)(void *,unsigned);
static void (*edit_caption)(void *,const void *),(*edit_readonly)(void *,unsigned char),(*edit_multiline)(void *,unsigned char),(*edit_wrap)(void *,unsigned char),(*edit_colour)(void *,const Colour *);
static void (*widget_alpha)(void *,float),(*widget_colour)(void *,const Colour *);
static void (*progress_range)(void *,unsigned long long),(*progress_pos)(void *,unsigned long long);
static void (*image_texture)(void *,const NativeString *);
static void (*image_coord)(void *,const Rect *);
static const Rect *(*get_coord)(void *);
static int (*absolute_left)(void *),(*absolute_top)(void *),(*view_width)(void *),(*view_height)(void *);
static unsigned char (*is_modal)(void *);
static void *(*input_instance)(void),*(*mouse_focus)(void *),*(*widget_parent)(void *);
static const NativePoint *(*mouse_position)(void *);

static const char *classes[CLASS_COUNT]={"Целитель","Волшебник","Колдун","Воин","Защитник","Кузнец","Стрелок","Убийца","Алхимик"};
static const char *masteryNames[CLASS_COUNT]={"Исповедь","Объятие элементаля","Отступник из Шарна","Ярость Боя","Неуязвимость","Стальная хватка","Непредсказуемость","Мобильность","Травничество"};
static const char *masteryStems[CLASS_COUNT]={"O_healPower","O_mage_baff","O_s_blood_SPEED","O_novice_war","O_novice_Def","O_novice_smith","O_novice_arrow","O_novice_thief","O_Tod"};
static const int masteryRomanAtOne[CLASS_COUNT]={1,0,0,1,0,0,1,0,0};
static const char *roman[10]={"I","II","III","IV","V","VI","VII","VIII","IX","X"};
static const char *resourceNames[RESOURCE_COUNT]={"Дрейков","Обрывков двемеров","Золотых сфер","Кристалл магии","Сфер испытаний"};
static const char *commonNames[COMMON_COUNT]={"Дар торговли","Размер дома","Торговля в доме","Знак","Ускользание","Лучший удар","Удача искателя сфер","Удача искателя свитков","Адепт алхимии"};
static const int commonMax[COMMON_COUNT]={10,10,1,5,10,3,10,10,3};
static const int parents[SKILL_COUNT][2]={{0}};

static void (*descScroll164)(void*,size_t),(*descLimit164)(void*,size_t);
static void (*descVBar164)(void*,unsigned char);
static char descCache164[24u*1024u];
static void (*masteryCaption207)(void *,const NativeString *);
static void (*descriptionWide211)(void *,const wchar_t *);
int WINAPI MultiByteToWideChar(unsigned,DWORD,const char*,int,wchar_t*,int);
static void *pane,*pointsText,*descriptionPanel,*description,*statusText,*pointButton,*pointIcon,*backButton,*backIcon,*resetButton;
static void *classButton[CLASS_COUNT];
static void *treePanel110,*commonPanel110,*classTitle110,*commonTitle110,*detailTitle110,*masteryName110;
static int iconLoaded110[SKILL_COUNT];
typedef struct{void *w;char text[512];int valid;}UiCaption110;
static UiCaption110 captionCache110[160];static unsigned captionCount110;
static void *node[SKILL_COUNT],*nodeFrame[SKILL_COUNT],*nodeIcon[SKILL_COUNT],*nodeBadge[SKILL_COUNT],*nodeText[SKILL_COUNT];
static void *masteryNode,*masteryFrame,*masteryMaxFrame,*masteryImage,*masteryBadge,*masteryText;
static void *commonNode[COMMON_COUNT],*commonFrame[COMMON_COUNT],*commonIcon[COMMON_COUNT],*commonBadge[COMMON_COUNT],*commonText[COMMON_COUNT];
static void *lines[LINE_COUNT],*auraRunes[AURA_COUNT];
static Rect auraSlots[AURA_COUNT];
static int lineCount;

/* BTWSkills RC12.24.1: two-ring tree + independent hand chooser + Party/Pickup integration host. */
static void *sfPane,*sfTitle,*sfBasicPage,*sfAdvancedPage,*sfChooserPage,*sfSpellLabel,*sfSpellValue,*sfLearnedText,*sfPrimaryChanceBar,*sfSecondaryChanceBar,*sfStatus,*sfProjLabel,*sfSpreadLabel,*sfSpeedLabel,*sfSizeLabel,*sfBack;
#ifdef BTW_CORE_PRIVATE
static void *sfAdrenaline44;
static int sfAdrenalineValue44=-2;
int BTWCombat_Adrenaline44(void);
#endif
static void *sfProjMinus,*sfProjPlus,*sfProjValue,*sfSpreadMinus,*sfSpreadPlus,*sfSpreadValue;
static void *sfSpeedMinus,*sfSpeedPlus,*sfSpeedValue,*sfSizeMinus,*sfSizePlus,*sfSizeValue,*sfReset,*sfTabButton,*sfTabIcon,*sfPageButton;
static void *sfHomingButton,*sfRicLabel,*sfRicMinus,*sfRicPlus,*sfRicValue,*sfSplitLabel,*sfSplitMinus,*sfSplitPlus,*sfSplitValue,*sfChainLabel,*sfChainMinus,*sfChainPlus,*sfChainValue,*sfCastLabel,*sfCastMinus,*sfCastPlus,*sfCastValue,*sfDropButton;
static void *sfSpellChoice[6],*sfSpellPrev,*sfSpellNext,*sfSpellBack;
/* RC12.24.1: assignments and lists are separate from the removed legacy effect. */
static void *sfHandsPage,*sfHandRightButton,*sfHandLeftButton,*sfHandRightClear,*sfHandLeftClear,*sfHandRightChanceBar,*sfHandLeftChanceBar,*sfHandClose,*sfHandHint;
static int sfHandEnabled,sfHandToken,sfHandProtocol,sfHandPage,sfHandPages=1,sfHandCount,sfHandTarget,sfHandRightChance=100,sfHandLeftChance=100;
static char sfHandRight[192],sfHandLeft[192],sfHandRightName[192],sfHandLeftName[192];
static char sfHandIds[6][192],sfHandNames[6][192];
static int cb_spell_is_regular_id(const char *id);
static int cb_spell_display_name(const char *id,char *out,int cap);
static int cb_spell_set_native_selection(const char *id);
static int sf_weaving_node(int c){
 return (c>=0&&c<CLASS_COUNT)?weavingNodes[c]-1:-1;
}
static int sf_weaving_known(int c);

static Rect sfPaneRect,sfTabRect,sfNativeBarRect;
static void *sfNativeBar;static int sfActive,sfTabActive,sfTabPressed,sfBaseSelected=-1,sfGuiCreateState=0; /* 0=not attempted, 1=ready, -1=failed */
static int sfServerReady,sfEnabled,sfProjectiles=1,sfMaxProjectiles=1,sfSpread,sfSpeed=100,sfSize=100,sfLearned,sfRevision,sfSerial,sfStatusCode;
static int sfProtocol,sfHoming,sfRicochet,sfSplit,sfChain,sfCastSpeed=100,sfDropTop,sfSpellPage,sfSpellPages=1,sfSpellCount,sfPage;
static char sfSecondarySpell[192],sfPrimaryName[192],sfSecondaryName[192],sfSpellChoices[6][192],sfSpellChoiceIds[6][192];
#define SF_TARGET_CACHE_MAX 256
static char sfTargetIds[SF_TARGET_CACHE_MAX][192],sfTargetNames[SF_TARGET_CACHE_MAX][192];
static int sfTargetServerIndex[SF_TARGET_CACHE_MAX],sfTargetCount,sfServerSpellPage,sfServerSpellPages=1,sfChooserScanning,sfScanNextPage;
static int sfNonce,sfWaiting;static int sfPendingProjectiles=-1,sfPendingSpread=-1,sfPendingSpeed=-1;static ULONGLONG sfLastPoll,sfLastRequest;static char sfSelectedSpell[192],sfNativeRight[192];
#include "consumption_snapshot.h"
static BtwConsumeCursor sfConsumeCursor;static void *sfConsumeWorld;
static int sfConsumePendingKind;static char sfConsumeRef[192];
int BTWNetSync_NotifyConsumption(const void*,int);
int BTWNetSync_ReceiveAnimationVisual(const void*,const char*,unsigned,int);
int BTWCombat_ActorAlive(const void*);
void BTWNetSync_ResetAnimationVisual(void);
void BTWNetSync_ClearLocalConsumption(void);
static int sfLoadCallSeen=0,sfBootstrapLogged=0;
static void *sfPressedWidget;static int sfPressedKind;
enum {SF_PROJ_MINUS=101,SF_PROJ_PLUS,SF_SPREAD_MINUS,SF_SPREAD_PLUS,SF_SPEED_MINUS,SF_SPEED_PLUS,SF_RESET,SF_TOGGLE,SF_PAGE,
 SF_HOMING,SF_RIC_MINUS,SF_RIC_PLUS,SF_SPLIT_MINUS,SF_SPLIT_PLUS,SF_CHAIN_MINUS,SF_CHAIN_PLUS,SF_CAST_MINUS,SF_CAST_PLUS,SF_DROP,
 SF_SPELL_1,SF_SPELL_2,SF_SPELL_3,SF_SPELL_4,SF_SPELL_5,SF_SPELL_6,SF_SPELL_PREV,SF_SPELL_NEXT,SF_SPELL_BACK,
 SF_HAND_RIGHT,SF_HAND_LEFT,SF_HAND_CLEAR_RIGHT,SF_HAND_CLEAR_LEFT,SF_HAND_CLOSE};

/* Spellforge native projectile runtime + deterministic TES3MP network replication (2.0.0).
   All addresses below are fingerprint-gated by expected_exe, so these offsets are
   only used with the exact BTWmp-ClassicGrid.exe shipped in this package. */
#define SF_MAGIC_BOLT_RVA 0x30e6b0u
#define SF_LAUNCH_PROJECTILE_RVA 0x30f1e0u
#define SF_MOVE_PROJECTILE_RVA 0x310110u
#define SF_PROCESS_CAST_RVA 0x411370u
#define SF_START_SPELL_CAST_RVA 0x2730a0u
#define SF_ANIM_PLAY_RVA 0x04fb90u
#define SF_GET_PROJECTILE_RVA 0x31c930u
#define SF_PROJECTILE_SETPOS_RVA 0x326200u
#define SF_PROJECTILE_GETPOS_RVA 0x325f40u
#define SF_MOVE_MAGIC_RVA 0x30fba0u
#define SF_PROCESS_HITS_RVA 0x310440u
#define SF_ENV_GET_RVA 0x3c87c0u
#define SF_SPELL_FIND_RVA 0x2dc130u
#define SF_CASTSPELL_CTOR_RVA 0x391d50u
#define SF_CASTSPELL_INFLICT_RVA 0x394f60u
#define SF_NATIVE_STRING_DTOR_RVA 0x03d670u
#define SF_NATIVE_STRING_ASSIGN_RVA 0x03da10u
#define SF_LOCAL_CAST_OFFSET 0x13d8u
#define SF_PACKET_PLAYER_CAST 0xe5u
#define SF_WORLD_PROJECTILE_MANAGER_OFFSET 0x0b80u /* World::launchMagicBolt @ 0x14026c280: mov rcx,[rcx+0xB80] */
#define SF_TAG_PARENT 0x53465037u /* "SFP7": RC8 skill-derived magic release event */
#define SF_TAG_EXTRA  0x53465837u /* "SFX7": dynamic magic child event */
#define SF_TAG_CONFIG 0x53464337u /* "SFC7": skill-derived magic cast-start descriptor */
#define SF_TAG_ARCHER 0x53464137u /* "SFA7": Archer skill-derived arrow/bolt descriptor */
#define SF_TAG_ARCHER_CHILD 0x53414337u /* "SAC7": authoritative Archer child projectile event */
#define SF_MAX_BOLTS 10
#define SF_SPREAD_MAX 40
#define SF_SPREAD_STEP 20
#define SF_NET_PACK_MAGIC 0xa6000000u
#define SF_CAST_TARGET_ISPLAYER 0x00u
#define SF_CAST_TARGET_REFNUM 0x28u
#define SF_CAST_TARGET_MPNUM 0x2cu
#define SF_CAST_TYPE 0x60u
#define SF_CAST_SPELLID 0x68u
#define SF_CAST_HASPROJECTILE 0xa8u
#define SF_CAST_PROJECTILE_ORIGIN 0xacu
#define SF_CAST_SUCCESS 0xc9u
#define SF_CAST_PRESSED 0xcau
#define SF_CAST_INSTANT 0xcbu
#define SF_CAST_SHOULDSEND 0xccu

typedef struct { unsigned char isPlayer; unsigned char pad0[7]; NativeString refId; uint32_t refNum,mpNum; NativeString name; unsigned char guid[16]; } SfTargetLayout;
typedef struct { SfTargetLayout target; unsigned char type; unsigned char pad1[7]; NativeString spellId,itemId; unsigned char hasProjectile; unsigned char pad2[3]; float projectileOrigin[7]; unsigned char isHit,success,pressed,instant,shouldSend; } SfCastLayout;
_Static_assert(sizeof(SfTargetLayout)==0x60,"TES3MP Target ABI");
_Static_assert(offsetof(SfCastLayout,type)==SF_CAST_TYPE,"TES3MP Cast.type ABI");
_Static_assert(offsetof(SfCastLayout,spellId)==SF_CAST_SPELLID,"TES3MP Cast.spellId ABI");
_Static_assert(offsetof(SfCastLayout,hasProjectile)==SF_CAST_HASPROJECTILE,"TES3MP Cast.hasProjectile ABI");
_Static_assert(offsetof(SfCastLayout,projectileOrigin)==SF_CAST_PROJECTILE_ORIGIN,"TES3MP Cast.projectileOrigin ABI");
_Static_assert(offsetof(SfCastLayout,success)==SF_CAST_SUCCESS,"TES3MP Cast.success ABI");
_Static_assert(offsetof(SfCastLayout,pressed)==SF_CAST_PRESSED,"TES3MP Cast.pressed ABI");
_Static_assert(offsetof(SfCastLayout,shouldSend)==SF_CAST_SHOULDSEND,"TES3MP Cast.shouldSend ABI");

typedef void (*SfMagicBoltFn)(void *,const NativeString *,const void *,const float *);
typedef void (*SfProcessCastFn)(void *,const void *);
typedef unsigned char (*SfStartSpellCastFn)(void *,const void *);
typedef void (*SfAnimPlayFn)(void *,const NativeString *,const void *,int,unsigned char,float,const NativeString *,const NativeString *,float,size_t,unsigned char);
typedef void (*SfMoveMagicFn)(void *,float);
typedef void (*SfProcessHitsFn)(void *);
typedef void (*SfLaunchProjectileFn)(void *,const void *,const void *,const float *,const double *,const void *,float,float);
typedef void (*SfMoveProjectileFn)(void *,float);
typedef struct {void *mRef,*mCell,*mContainerStore;} SfPtr;
static int sf_hud_spell_chance(const SfPtr*,const char*);
static void sf_hud_poll(void*);
static void sf_hud_reset(void);
static void sf_hud_initialize(HMODULE);
static void sf_stealth_poll_client(void);
static void sf_stealth_acknowledge(int,unsigned);
static int sf_install_stealth_client(void);
static void sf_stealth_transition(int,const char*);
static void sf_disable_stealth(void);
typedef struct {SfPtr *begin,*end,*cap;} SfPtrVector;
typedef struct {
 int used,projectileId; unsigned char homing,ricochet,split,chain,generation; unsigned short speed; unsigned char authority,targetLocked,instantShock,visitedCount;
 void *visited[4]; SfPtr homingTarget; void *lastTargetRef; ULONGLONG born; char secondary[192];
 SfProjectileMotion182 motion;
} SfBoltMeta;
typedef struct {
 int projectileId; SfPtr caster,target; float pos[3],normal[3],dir[3]; char spell[192]; SfBoltMeta meta;
} SfHitEvent;
typedef struct {
 int used; void *casterRef; int spread; ULONGLONG stamp; char secondary[192];
    int castSpeed125;
} SfRemoteConfig;
typedef struct {
 int used; void *casterRef; ULONGLONG stamp; int count,spread,speed,homing,ricochet,split,chain,dropTop; char secondary[192];
} SfArcherConfig;
typedef struct {
 int used; void *casterRef; ULONGLONG stamp; SfPtr projectile,bow; float baseSpeed,attackStrength;
} SfArcherTemplate;
typedef struct {
 int used,projectileId; unsigned char homing,ricochet,split,chain,generation; unsigned short speed; unsigned char authority,targetLocked;
 SfPtr projectile,bow,homingTarget; float baseSpeed,attackStrength; void *lastTargetRef; ULONGLONG born; char secondary[192];
 SfProjectileMotion182 motion;
} SfArrowMeta;
typedef struct {
 int projectileId; SfPtr caster,target; float pos[3],normal[3],dir[3]; SfArrowMeta meta;
} SfArrowHitEvent;
static SfMagicBoltFn sfMagicOriginal;
static SfProcessCastFn sfProcessCastOriginal;
static SfStartSpellCastFn sfStartSpellCastOriginal;
static SfAnimPlayFn sfAnimPlayOriginal;
static SfMoveMagicFn sfMoveMagicOriginal;
static SfProcessHitsFn sfProcessHitsOriginal;
static SfLaunchProjectileFn sfLaunchProjectileOriginal;
static SfMoveProjectileFn sfMoveProjectileOriginal;
static void *sfProjectileWorld182,*sfProjectileManager182,*sfProjectilePhysics182;
static float sfMotionTime182[2];
static int sfMagicHookReady,sfProcessHookReady,sfManaHookReady,sfAnimHookReady,sfMoveHookReady,sfHitsHookReady,sfProjectileHookReady,sfMoveProjectileHookReady,sfMagicDepth,sfProjectileDepth,sfManaDepth,sfNetReplication=1,sfVerboseRuntimeLog=0;
#define SF_META_MAX 256
static SfBoltMeta sfBoltMeta[SF_META_MAX];
static SfHitEvent sfHitEvents[64];
static int sfHitsDepth=0;
#define SF_REMOTE_CFG_MAX 16
#define SF_ARROW_META_MAX 256
static SfRemoteConfig sfRemoteConfig[SF_REMOTE_CFG_MAX];
static SfArcherConfig sfArcherConfig[SF_REMOTE_CFG_MAX];
static SfArcherTemplate sfArcherTemplate[SF_REMOTE_CFG_MAX];
/* Native remote fire waits for an animation key. A fast ricochet packet
 * can reach this client before the primary arrow exists. Retain only its
 * bounded descriptor, never a pointer into the packet or inventory. */
typedef struct {
 void *casterRef;
 ULONGLONG stamp;
 float pose[7];
 int speed,homing,ricochet,split,chain;
 char secondary[192];
} SfPendingArrow182;
static SfPendingArrow182 sfPendingArrows182[32];
static SfArrowMeta sfArrowMeta[SF_ARROW_META_MAX];
static SfArrowHitEvent sfArrowHitEvents[64];
static SfPtr sfActorScratch[8192];
static int sfExpectSpellcastAnim;static ULONGLONG sfExpectSpellcastUntil;
/* Stealth is a transition state, not a per-animation effect.  The native
   animation callback can run dozens of times per second, so never re-send an
   already active state or re-apply the local post-process on every callback. */
static int sfStealthState;
static int sfStealthFxState;
static unsigned sfStealthSequence;
static int sfStealthServerState=-1;
static int sfStealthServerRevision=-1;
static int sfStealthServerKnown;
static int sfCastStartConfigSent=0;
int BTWCombat_Initialize(void);
int BTWCore_CombatEnabled(void);
void BTWCore_Tick(void);
int BTWCore_IsReady(void);
static Rect paneRect,classRect[CLASS_COUNT],nodeRect[SKILL_COUNT],masteryRect,commonRect[COMMON_COUNT],pointRect,backRect,resetRect;
static void *ownerManager,*sessionWorld;
static ULONGLONG lastDraw,lastStatePoll,lastAuraDraw,lastSync,lastRequest,resetArmUntil;

static int selectedClass=0,currentClass=0,selectedNode=-1,selectedCommon=-1,selectedMastery=0;
static int active,lastSelected=-1,serverReady,lastGameTab;
static int skillsPressed162;
static void *inventory_skills_widget163(void *wm,int create);
static const NativeString *(*skillsWidgetName162)(void*);
static void (*skillsProperty162)(void*,const NativeString*,const NativeString*);
static int points,purchases,classesMask,masks[CLASS_COUNT],activeMasks[CLASS_COUNT],levels[CLASS_COUNT][SKILL_COUNT],masteryLevels[CLASS_COUNT],commonLevels[COMMON_COUNT];
static int resources[RESOURCE_COUNT],pointCost[RESOURCE_COUNT],masteryCost[CLASS_COUNT][RESOURCE_COUNT],skillCost[SKILL_COUNT][RESOURCE_COUNT],commonCost[COMMON_COUNT][RESOURCE_COUNT],resetCost[RESOURCE_COUNT];
static int learnNonce,lastPlayedNonce;
static int quoteToken,quotePrice,stateStatus,revision,nonce,waiting,ack,pendingAction,pointPending;
static int readable(const void*,size_t);
static const char *sf_native_string_data(const NativeString*);
#include "sign_view136.h"
static char signId[96],signDesc[256];static int signRevision133,signKind136;
static SfSign136 liveSign136;static ULONGLONG signPoll136;
static const void *signScannedSpells194;
static size_t signScannedCount194;
static int signScannedRevision194,signAbi194;
static void sign_poll136(int force);
static void describe_common(int k);
static int sign_use_live136(void){
 return liveSign136.kind&&(!serverReady||!signId[0]||liveSign136.rank>commonLevels[3]||
    (liveSign136.rank==commonLevels[3]&&liveSign136.kind>=signKind136));
}
static int sign_rank_display136(void){return sign_use_live136()?liveSign136.rank:commonLevels[3];}
static int sign_known136(void){return liveSign136.kind||signId[0];}
static int iconClass=-1,masteryClass=-1,pointTextureState=-1,frameState[SKILL_COUNT],commonFrameState[COMMON_COUNT];
static void *pressedWidget;static int pressedKind,pressedValue;
static int lastHoverKind=-1,lastHoverValue=-999;

static const Colour COL_NORMAL={1.f,1.f,1.f,1.f};
static const Colour COL_DIM={.56f,.54f,.50f,1.f};
static const Colour COL_AVAILABLE={1.f,.95f,.74f,1.f};
static const Colour COL_GOLD={1.f,.76f,.24f,1.f};
static const Colour COL_LEARNED_SAND={1.f,.82f,.53f,1.f};
static const Colour COL_CURRENT={1.f,.82f,.42f,1.f};
static const Colour COL_SELECTED={.94f,.88f,.72f,1.f};
static const Colour COL_COMMON={.96f,.78f,.34f,1.f};
static const Colour COL_SF={.58f,.80f,1.f,1.f};
static const Colour COL_SF_LOCKED={.48f,.48f,.48f,1.f};
static const Colour COL_RANK_BLUE133={.27f,.63f,1.f,1.f};
static const Colour COL_RANK_RED133={1.f,.26f,.26f,1.f};
static void(*text_colour133)(void*,const Colour*);
static const Colour *rank_colour133(int known,int level,int cap){
 return !known?&COL_DIM:cap>0&&level>=cap?&COL_RANK_RED133:&COL_RANK_BLUE133;
}

static int tradePay135;
static const char *statusNames[29]={
 "Состояние синхронизировано.","Цена очка подтверждена.","Класс не определён.","Цена устарела — повторите.","Недостаточно ресурсов.","Получено очко навыков.","Достигнут предел покупок.","Некорректный запрос.","Повторный запрос отклонён.","Ошибка сохранения — операция отменена.","Умение уже X уровня.","Недоступно для изучения.","Нет свободных очков навыков.","Умение изучено.","Недостаточно ресурсов для очка навыков.","Навыки сброшены.","Недостаточно ресурсов для сброса.","Нет вложенных очков навыков для сброса.","Мастерство повышено.","Мастерство уже X уровня.","Общий навык повышен.","Этот мировой знак нельзя улучшать из меню.","Выбранный класс не является классом персонажа.","Недостаточно ресурсов для умения.","Недостаточно ресурсов для мастерства.","Недостаточно ресурсов для общего навыка.","Общий навык уже максимального уровня.","Подтвердите действие во всплывающем окне.","Действие отменено."
};

static void log_line(const char *s){ (void)s; /* RC92: non-auction diagnostics disabled. */ }
static int readable(const void *p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=end&&n<=end-a;}
static NativeString borrowed(const char *text){NativeString s={0};s.size=strlen(text);if(s.size<16){memcpy(s.data.small,text,s.size+1);s.capacity=15;}else{s.data.heap=(char *)text;s.capacity=s.size;}return s;}
static void wrap(char *s,int columns);
static void caption(void *w,const char *text){if(!w)return;char statusBuffer[700];if(w==statusText){_snprintf(statusBuffer,sizeof(statusBuffer),"%s",text);wrap(statusBuffer,23);text=statusBuffer;}
 size_t len=strlen(text);UiCaption110 *cache=0;for(unsigned i=0;i<captionCount110;i++)if(captionCache110[i].w==w){cache=captionCache110+i;break;}
 if(len<512){if(cache&&cache->valid&&!strcmp(cache->text,text))return;if(!cache&&captionCount110<160){cache=captionCache110+captionCount110++;cache->w=w;cache->valid=0;}}else if(cache)cache->valid=0;
 unsigned char u[256] __attribute__((aligned(16)))={0};ustring_ctor(u,text);if(w==description||w==sfHandHint)edit_caption(w,u);else text_caption(w,u);ustring_dtor(u);if(cache&&len<512){memcpy(cache->text,text,len+1);cache->valid=1;}
}
static void *make(void *parent,const char *type,const char *skin,const char *name,int x,int y,int w,int h){NativeString t=borrowed(type),s=borrowed(skin),n=borrowed(name),layer=borrowed("Windows");void *v=parent?create_widget(parent,&t,&s,x,y,w,h,10,&n):create_root(gui_instance(),&t,&s,x,y,w,h,10,&layer,&n);if(v&&(!strcmp(type,"Button")||!strcmp(type,"TextBox"))){font_height(v,17);text_align(v,!strcmp(type,"TextBox")?10:0);}return v;}
static void tint(void *w,const Colour *c){if(w&&widget_colour)widget_colour(w,c);}
static void image(void *w,const char *path){if(!w)return;NativeString p=borrowed(path);image_texture(w,&p);}
static void rect_set(void *w,Rect r){if(w)set_coord(w,r.x,r.y,r.w,r.h);}
static int mini(int a,int b){return a<b?a:b;}static int absi(int a){return a<0?-a:a;}

static void *manager(void){void *e=*(void **)(host+0x98a010);if(!readable(e,32))return 0;void *w=*(void **)((char *)e+0x18);return readable(w,0x2e8)&&*(void **)w==host+0x7a44a0?w:0;}
static void *window(void *wm,int i){const int offsets[]={0x148,0x108,0x188,0xf0};void *p=*(void **)((char *)wm+offsets[i]);return readable(p,16)?*(void **)((char *)p+8):0;}
static void *current_world(void){void *e=*(void **)(host+0x98a010);if(!readable(e,8))return 0;void *world=*(void **)e;return readable(world,8)&&*(void **)world==host+0x7b7268?world:0;}
static int gui_ptr(const void *p){uintptr_t a=(uintptr_t)p;return a>=guiLo&&a<guiHi;}
static int widget_alive(void *w){if(!w||!readable(w,16))return 0;void *v0=*(void **)w,*v1=*(void **)((char *)w+8);return gui_ptr(v0)&&gui_ptr(v1);}
/* These text widgets are created and owned by this pane. Their primary vtable
   can belong to the EXE as well as MyGUI; lifetime follows the guarded root. */
static int widget_callable(void *w){return w && readable(w,8) && pane && widget_alive(pane);}

void BTWAudio119_Deny124(void);
static void play_deny(void){if(denySound)BTWAudio119_Deny124();}
static void play_learn(void){if(learnSound)BTWAudio119_Play(12);}

static int global(const char *name,int *out){void *e=*(void **)(host+0x98a010);if(!readable(e,8))return 0;void *world=*(void **)e;if(!readable(world,8)||*(void **)world!=host+0x7b7268||!readable(*(void **)world,0x120))return 0;void **vt=*(void ***)world;NativeString s=borrowed(name);if(!((unsigned char (*)(void *,const NativeString *))vt[0xf8/8])(world,&s))return 0;*out=((int (*)(void *,const NativeString *))vt[0x118/8])(world,&s);return 1;}
static int global_key(const char *fmt,int a,int b,int *out){char key[64];if(b>=0)_snprintf(key,sizeof(key),fmt,a,b);else _snprintf(key,sizeof(key),fmt,a);return global(key,out);}
static void read_packed_text(const char *prefix,char *out,int cap,int maxBytes){char key[48];int len=0;_snprintf(key,sizeof(key),"btw_sk_%slen",prefix);if(!global(key,&len)||len<0||len>maxBytes){out[0]=0;return;}int pos=0,slots=(len+2)/3;for(int i=1;i<=slots&&pos<cap-1;i++){int v=0;_snprintf(key,sizeof(key),"btw_sk_%s%d",prefix,i);if(!global(key,&v)||v<0){out[0]=0;return;}for(int j=0;j<3&&pos<len&&pos<cap-1;j++){out[pos++]=(char)(v&255);v/=256;}}out[pos]=0;}
static void read_sf_packed(const char *prefix,char *out,int cap){
 char key[48];int len=0;_snprintf(key,sizeof(key),"btw_sf_%slen",prefix);if(!global(key,&len)||len<0||len>180){out[0]=0;return;}
 int pos=0,slots=(len+2)/3;for(int i=1;i<=slots&&pos<cap-1;i++){int v=0;_snprintf(key,sizeof(key),"btw_sf_%s%d",prefix,i);if(!global(key,&v)||v<0){out[0]=0;return;}for(int j=0;j<3&&pos<len&&pos<cap-1;j++){out[pos++]=(char)(v&255);v/=256;}}out[pos]=0;
}
static void read_sf_text(char *out,int cap){read_sf_packed("sel",out,cap);}

/* Exact native TES3MP chat-command packet path retained from the working 1.2/1.3 adapter. */
static int send_command(const char *command){void *main=((void *(*)(void))(host+0x46e760))();if(!readable(main,8))return 0;void *player=((void *(*)(void *))(host+0x2ad480))(main),*network=*(void **)main;if(!readable(player,0x14e8)||!readable(network,8))return 0;void *packet=((void *(*)(void *,unsigned char))(host+0x3ca0a0))(network,0x8a);if(!readable(packet,8)||!readable(*(void **)packet,32))return 0;((void (*)(void *,const char *,size_t))(host+0x3da10))((char *)player+0x14c8,command,strlen(command));((void (*)(void *,void *))(host+0x59c6e0))(packet,(char *)player+8);((void (*)(void *,unsigned char))(*(void ***)packet)[3])(packet,1);return 1;}

/* Archer bridge is exported before the larger Spellforge helper block so the
 * compact native ABI can be resolved by BTWCombat.  Keep these declarations
 * local instead of moving the public export into the generated section. */
static int sf_archer_class_local(void);
static int sf_thrown_class_local(void);
static int sf_speed_valid(unsigned v);

/* Small external-module ABI. The server treats every value as untrusted and
   derives the account from the authenticated TES3MP session. */
BTW_MODULE_API int BTWSkills_SendServerCommand(const char *command){
 if(!BTWCore_IsReady()||!enabled||!command||!readable(command,1))return 0;
 size_t n=strlen(command);if(n<1||n>512||command[0]!='/')return 0;
 return send_command(command);
}
BTW_MODULE_API unsigned BTWSkills_GetSessionMarker(void){
 int marker=0;
 if(!BTWCore_IsReady()||!enabled||(!global("btw_ob_session",&marker)&&!global("btw_sf_oblivion",&marker))||marker<1)return 0;
 return (unsigned)marker;
}
BTW_MODULE_API unsigned BTWSkills_GetSessionChallenge(void){
 int challenge=0;
 if(!BTWCore_IsReady()||!enabled||(!global("btw_ob_challenge",&challenge)&&!global("btw_sf_oblivionchallenge",&challenge))||challenge<1)return 0;
 return (unsigned)challenge;
}
static void *sf_local_player(void);
/* Equipment reads the server's published ranks on the game thread. A
   pending menu nonce must not invalidate a learned passive. */
static int equipment_class(void){
 int protocol=0,ui=0,c=0;
 if(!host||!BTWCore_IsReady()||!uiThread||GetCurrentThreadId()!=uiThread)return -1;
 if(!enabled)return 0;
 void *player=sf_local_player();
 if(!readable(player,0x17c9)||!((BYTE(*)(void*))(host+0x3d0b20u))(player))return -1;
 if(!global("btw_sk_protocol",&protocol)||protocol!=6||!global("btw_sk_ui",&ui)||ui!=11||
    !global("btw_sk_current",&c)||c<0||c>CLASS_COUNT)return -1;
 return c;
}
static int equipment_rank_v(int c,int node){
 int level=0;
 return c>0&&node>0&&node<=SKILL_COUNT&&global_key("btw_sk_l%d_%d",c,node,&level)&&level>=5&&level<=10;
}
static int equipment_rank205(int c,int node){
 int level=0;
 return c>0&&node>0&&node<=SKILL_COUNT&&global_key("btw_sk_l%d_%d",c,node,&level)&&level>=1&&level<=10?level:0;
}
BTW_MODULE_API int BTWSkills_IsLocalConsumptionActor(const void*);
int BTWSkills_LocalRank205(const void *actor,int c,int node){
 return equipment_class()==c&&BTWSkills_IsLocalConsumptionActor(actor)?equipment_rank205(c,node):0;
}
/* -1: wait for the server's class snapshot. The equip receipt remains authoritative. */
int BTWSkills_HeavyShield216(void){
 int c=equipment_class();
 return c<0?-1:c==5&&equipment_rank205(5,11)>0;
}

int BTWCombat_ThrownExtra205(const void*,const void*,int);
BTW_MODULE_API int BTWSkills_GetArcherThrownScale(int *speedOut){
 /* Type-11 knives/stars use WeaponAnimation::releaseArrow, not
  * ProjectileManager::launchProjectile. The profile is available to Archer
  * and Assassin only after the dedicated node 21 gate. */
 if(!speedOut||!BTWCore_IsReady()||!enabled||!sfServerReady||!sfEnabled||!sf_thrown_class_local())return 0;
 if(currentClass==7&&!equipment_rank_v(7,21))return 0;
 int v=sf_speed_valid((unsigned)sfSpeed)?sfSpeed:100;if(v<100)v=100;if(v>300)v=300;*speedOut=v;return 1;
}
static int sf_thrown_profile205(int *countOut,int *speedOut,int *homingOut,int *ricOut,int *splitOut,int *chainOut){
 int c=equipment_class();
 if(c!=7&&c!=8)return 0;
 int count=1,speed=100,homing=0,ric=0,split=0,chain=0;
 int pair=equipment_rank_v(c,21);
 if(c==8){
  count=1+equipment_rank205(c,7)/2;
  if(pair){if(count<2)count=2;speed=120;homing=1;ric=1;split=1;chain=1;}
  if(!pair&&count==1)return 0;
 }
 else if(!pair)return 0;
 else if(currentClass==c&&sfServerReady&&sfEnabled){
  count=sfProjectiles;speed=sfSpeed;homing=sfHoming;ric=sfRicochet;split=sfSplit;chain=sfChain;
 }
 if(count<1)count=1;if(count>SF_MAX_BOLTS)count=SF_MAX_BOLTS;if(!sf_speed_valid((unsigned)speed))speed=100;
 if(homing<0)homing=0;if(homing>1)homing=1;if(ric<0)ric=0;if(ric>3)ric=3;if(split<0)split=0;if(split>3)split=3;if(chain<0)chain=0;if(chain>3)chain=3;
 if(countOut)*countOut=count;if(speedOut)*speedOut=speed;if(homingOut)*homingOut=homing;if(ricOut)*ricOut=ric;if(splitOut)*splitOut=split;if(chainOut)*chainOut=chain;return 1;
}
BTW_MODULE_API int BTWSkills_GetThrownSpellforgeProfile(int *countOut,int *speedOut,int *homingOut,int *ricOut,int *splitOut,int *chainOut){
 int c=equipment_class();
 return (c==7||c==8)&&equipment_rank_v(c,21)&&sf_thrown_profile205(countOut,speedOut,homingOut,ricOut,splitOut,chainOut);
}
/* Internal bridge. The old ABI remains a boolean permission for pair-aware
   consumers. Combat also needs to distinguish light and heavy equipment. */
int BTWSkills_MeleePairMode(void){
 int c=equipment_class();
 if(c<0)return -1; /* Server may have sent equipment before class globals. */
 return c>0&&equipment_rank_v(c,meleePairNodes[c-1])?meleePairModes[c-1]:0;
}
BTW_MODULE_API int BTWSkills_GetTwoHandWeaponUnlock(void){
 return BTWSkills_MeleePairMode()>0;
}

/* Exact paired FP suffixes preserve the existing Assassin sneak semantics. */
static int sf_pair_sneak_motion(const char *group){
 if(!group)return 0;
 static const char *const bases[]={"sneakforward","sneakback","sneakleft","sneakright"};
 for(unsigned i=0;i<4;i++){
  size_t n=strlen(bases[i]);if(strlen(group)<n||memcmp(group,bases[i],n))continue;
  const char *suffix=group+n;
  if(!strcmp(suffix,"btw1h")||!strcmp(suffix,"btw2h")||!strcmp(suffix,"btwt")||!strcmp(suffix,"btwtr"))return 1;
 }
 return 0;
}
static int sf_sneak_group(const char *group){
 return group&&(!strcmp(group,"idlesneak")||!strcmp(group,"sneakforward")||
  !strcmp(group,"sneakback")||!strcmp(group,"sneakleft")||!strcmp(group,"sneakright")||
  !strcmp(group,"idlebtw1hs")||!strcmp(group,"idlebtw2hs")||!strcmp(group,"idlebtwts")||!strcmp(group,"idlebtwtrs")||sf_pair_sneak_motion(group));
}
static int sf_sneak_motion_group(const char *group){
 return group&&(!strcmp(group,"sneakforward")||!strcmp(group,"sneakback")||
  !strcmp(group,"sneakleft")||!strcmp(group,"sneakright")||sf_pair_sneak_motion(group));
}
static int sf_stealth_action_group(const char *group){
 return group&&(strstr(group,"attack")||strstr(group,"cast")||
  strstr(group,"spellcast")||strstr(group,"shoot")||strstr(group,"bow")||
  strstr(group,"crossbow")||strstr(group,"throw")||strstr(group,"kick")||
  strstr(group,"parry"));
}
static void *sf_local_player(void);
/* MWWorld::Player::getPtr takes the WORLD player, not mwmp::LocalPlayer.
   The latter owns the Cast packet buffer and is a different C++ object. */
static int sf_world_player_ptr(SfPtr *out){
 if(!out)return 0;memset(out,0,sizeof(*out));void *world=current_world();
 void *player=world&&readable((char*)world+0xb48,sizeof(void*))?*(void**)((char*)world+0xb48):0;
 if(!player||!readable(player,0x240))return 0;
 ((void*(*)(void*,SfPtr*))(host+0x29ef50u))(player,out);
 return out->mRef!=0;
}
static int sf_anim_is_local_player(void *anim){
 if(!anim||!readable((char*)anim+0xe0,sizeof(SfPtr)))return 0;
 SfPtr actor;memcpy(&actor,(char*)anim+0xe0,sizeof(actor));if(!actor.mRef)return 0;
 SfPtr local={0};if(!sf_world_player_ptr(&local))return 0;
 return local.mRef==actor.mRef&&local.mCell==actor.mCell;
}
/* One server-confirmed potion/ingredient use schedules one native KF
   transition.  The sequence is consumed once; no input polling or per-frame
   network event is used. */
static void sf_consume_try_dispatch(void *anim){
 if(!sfConsumePendingKind||!sfAnimPlayOriginal||!sf_anim_is_local_player(anim))return;
 int fp=readable((char*)anim+0x4cc,4)&&*(unsigned*)((char*)anim+0x4c8)!=0;
 const char *name=sfConsumePendingKind==1?(fp?"potionr":"potionl"):(fp?"eating1":"eatingr");
 NativeString group=borrowed(name),start=borrowed("start"),stop=borrowed("stop");
 int priority[4]={1,7,8,8};int mask=sfConsumePendingKind==1?(fp?8:6):(fp?12:14);
 sfConsumePendingKind=0;sfAnimPlayOriginal(anim,&group,priority,mask,1,1.f,&start,&stop,0.f,0,1);
}
BTW_MODULE_API int BTWSkills_ConsumptionBeforeRun(void *anim){
 if(!sfConsumePendingKind||!anim||!readable((char*)anim+0xe0,sizeof(SfPtr)))return 0;
 SfPtr actor;memcpy(&actor,(char*)anim+0xe0,sizeof(actor));
 if(!sf_anim_is_local_player(anim))return 0;
 if(!BTWCombat_ActorAlive(&actor)){sfConsumePendingKind=0;return 0;}
 sf_consume_try_dispatch(anim);return 1;
}
static void sf_consume_poll(void){
 int sequence=0,kind=0;
 /* TES3MP Globals::addRecord lowercases IDs, but hasRecord (called by
    global() before getGlobalInt) performs an exact case-sensitive lookup. */
 if(!global("btw_sf_consumeseq",&sequence)||!global("btw_sf_consumekind",&kind)||sequence<0||sequence>(int)BTW_CONSUME_SEQ_MAX)return;
 int epoch=0,trail=0;unsigned kinds[BTW_CONSUME_WINDOW],count=0,oldEpoch=sfConsumeCursor.epoch,oldSequence=sfConsumeCursor.sequence;
 if(global("btw_sf_consumeepoch",&epoch)&&global("btw_sf_consumetrail",&trail)){
  count=btw_consume_snapshot(&sfConsumeCursor,(unsigned)epoch,(unsigned)sequence,(unsigned)kind,(unsigned)trail,kinds);
  if(oldEpoch!=sfConsumeCursor.epoch||(oldSequence&&!sfConsumeCursor.sequence)){sfConsumePendingKind=0;BTWNetSync_ClearLocalConsumption();}
 }else { /* Existing RC12.34 server: retain its one-edge fallback. */
  if(!sequence&&!kind){sfConsumeCursor.sequence=0;if(oldSequence){sfConsumePendingKind=0;BTWNetSync_ClearLocalConsumption();}return;}
  if(sequence<=0||kind<1||kind>2||(unsigned)sequence==sfConsumeCursor.sequence)return;
  sfConsumeCursor.sequence=(unsigned)sequence;kinds[0]=(unsigned)kind;count=1;
 }
 if(!count)return;
 SfPtr actor;int haveActor=sf_world_player_ptr(&actor);
 for(unsigned i=0;i<count;i++)if(!haveActor||!BTWNetSync_NotifyConsumption(&actor,(int)kinds[i]))sfConsumePendingKind=(int)kinds[i];
}
static void sf_brutal_clear225(void);
static void sf_consume_world_changed(void *world){
 if(sfConsumeWorld==world)return;sfConsumeWorld=world;
 sf_brutal_clear225();
 memset(&sfConsumeCursor,0,sizeof(sfConsumeCursor));sfConsumePendingKind=0;sfConsumeRef[0]=0;
 BTWNetSync_ResetAnimationVisual();
}
BTW_MODULE_API int BTWSkills_IsLocalConsumptionActor(const void *actor){
 if(!readable(actor,sizeof(SfPtr)))return 0;SfPtr local;
 return sf_world_player_ptr(&local)&&local.mRef==((const SfPtr*)actor)->mRef&&local.mCell==((const SfPtr*)actor)->mCell&&local.mContainerStore==((const SfPtr*)actor)->mContainerStore;
}
static void sf_stealth_fx(int enabled){
 int target=enabled?1:0;
 if(sfStealthFxState==target)return;
 sfStealthFxState=target;
 BTW_SetStealthFx(target);
}
static unsigned sf_stealth_next_sequence(void){
 if(sfStealthSequence>=2000000000u)sfStealthSequence=1u;else ++sfStealthSequence;
 return sfStealthSequence;
}


static const char *sf_native_string_data(const NativeString *s){
 if(!s||!readable(s,sizeof(*s))||s->size>1024||s->capacity<s->size)return 0;
 const char *p=s->capacity<16?s->data.small:s->data.heap;
 if(!p||!readable(p,s->size+1))return 0;return p;
}
static void *sf_local_player(void){void *main=((void *(*)(void))(host+0x46e760))();if(!readable(main,8))return 0;void *p=((void *(*)(void *))(host+0x2ad480))(main);return readable(p,0x14e8)?p:0;}
static int skills_logged183(void){
 void *p=sf_local_player();
 return readable(p,0x17c9u)&&((unsigned char(*)(void*))(host+0x3d0b20u))(p);
}
/* A server-wide opt-in in the existing authenticated Spellforge snapshot.
 * Read it on the already running 200 ms poll, not in a second timer or on
 * NPC updates. A genuine attack rechecks the live session before spending. */
static BtwBrutalSession225 sfBrutalSession225;
void BTWCombat_BrutalSync225(BtwBrutalSession225,const void*);
static BtwBrutalSession225 sfMovementSession228;
static BtwBrutalSession225 sfBrutal44Session;
static void sf_brutal_clear225(void){
 sfMovementSession228=(BtwBrutalSession225){0};
 sfBrutal44Session=(BtwBrutalSession225){0};
 if(!sfBrutalSession225.epoch)return;
 sfBrutalSession225=(BtwBrutalSession225){0};
 BTWCombat_BrutalSync225(sfBrutalSession225,0);
}
static void sf_brutal_sync225(int protocol){
 int allow=0,epoch=0,marker=0,challenge=0;
 if(protocol!=9||!global("btw_sf_brutalepoch225",&allow)||allow<1||allow>1999999999){sf_brutal_clear225();return;}
 if(!skills_logged183()||!global("btw_sf_consumeepoch",&epoch)||epoch!=allow||
    !global("btw_sf_oblivion",&marker)||marker<1||
    !global("btw_sf_oblivionchallenge",&challenge)||challenge<1||
    BTWSkills_GetSessionMarker()!=(unsigned)marker||BTWSkills_GetSessionChallenge()!=(unsigned)challenge){sf_brutal_clear225();return;}
 BtwBrutalSession225 session={(unsigned)epoch,(unsigned)marker,(unsigned)challenge};
 if(!btw_brutal_session_valid225(session)||
    (!btw_brutal_session_equal225(sfBrutalSession225,session)&&equipment_class()<0)){sf_brutal_clear225();return;}
 SfPtr actor={0};if(!sf_world_player_ptr(&actor)){sf_brutal_clear225();return;}
 sfBrutalSession225=session;BTWCombat_BrutalSync225(session,&actor);
 int native=0,movement=0,brutal44=0;
 const int nativeGranted=global("btw_sf_nativeepoch227",&native)&&(unsigned)native==session.epoch;
 sfMovementSession228=nativeGranted&&global("btw_sf_moveepoch227",&movement)&&
    (unsigned)movement==session.epoch?session:(BtwBrutalSession225){0};
 sfBrutal44Session=nativeGranted&&global("btw_sf_brutal44epoch",&brutal44)&&
    (unsigned)brutal44==session.epoch?session:(BtwBrutalSession225){0};
}
int BTWSkills_BrutalSession225(BtwBrutalSession225 *out){
 if(!out)return 0;*out=(BtwBrutalSession225){0};
 const BtwBrutalSession225 session=sfBrutalSession225;
 if(!btw_brutal_session_valid225(session)||!enabled||!BTWCore_IsReady()||!uiThread||
    GetCurrentThreadId()!=uiThread||!skills_logged183())return 0;
 int epoch=0,allow=0;
 if(!global("btw_sf_brutalepoch225",&allow)||(unsigned)allow!=session.epoch||
    !global("btw_sf_consumeepoch",&epoch)||(unsigned)epoch!=session.epoch||
    BTWSkills_GetSessionMarker()!=session.marker||BTWSkills_GetSessionChallenge()!=session.challenge)return 0;
 *out=session;return 1;
}
int BTWSkills_NativeCombatSession227(BtwBrutalSession225 *out){
 if(!BTWSkills_BrutalSession225(out))return 0;
 int nativeEpoch=0;
 if(global("btw_sf_nativeepoch227",&nativeEpoch)&&(unsigned)nativeEpoch==out->epoch)return 1;
 *out=(BtwBrutalSession225){0};return 0;
}
int BTWSkills_NativeFinisherSession231(BtwBrutalSession225 *out){
 if(!BTWSkills_NativeCombatSession227(out))return 0;
 int finishEpoch=0;
 if(global("btw_sf_finishepoch231",&finishEpoch)&&(unsigned)finishEpoch==out->epoch)return 1;
 *out=(BtwBrutalSession225){0};return 0;
}
int BTWSkills_NativeMovementSession228(BtwBrutalSession225 *out){
 if(!out)return 0;
 *out=(BtwBrutalSession225){0};
 const BtwBrutalSession225 session=sfMovementSession228;
 if(!enabled||!BTWCore_IsReady()||GetCurrentThreadId()!=uiThread||
    !btw_brutal_session_valid225(session)||!btw_brutal_session_equal225(sfBrutalSession225,session)||
    BTWSkills_GetSessionMarker()!=session.marker||BTWSkills_GetSessionChallenge()!=session.challenge||
    !skills_logged183())return 0;
 *out=session;return 1;
}
int BTWSkills_Brutal44Session(BtwBrutalSession225 *out){
 if(!out)return 0;
 *out=(BtwBrutalSession225){0};
 const BtwBrutalSession225 session=sfBrutal44Session;
 if(!btw_brutal_session_valid225(session)||!enabled||!BTWCore_IsReady()||
    GetCurrentThreadId()!=uiThread||!btw_brutal_session_equal225(sfBrutalSession225,session)||
    BTWSkills_GetSessionMarker()!=session.marker||BTWSkills_GetSessionChallenge()!=session.challenge||
    !skills_logged183())return 0;
 *out=session;return 1;
}
static void *sf_projectile_manager182(void *world){
 if(!world||!readable((char*)world+SF_WORLD_PROJECTILE_MANAGER_OFFSET,sizeof(void*)))return 0;
 void *mgr=*(void**)((char*)world+SF_WORLD_PROJECTILE_MANAGER_OFFSET);
 return readable(mgr,0x58)?mgr:0;
}
static int sf_projectile_context182(void *world,void *mgr){
 void *physics=mgr?*(void**)((char*)mgr+0x18):0;
 if(world!=sfProjectileWorld182||mgr!=sfProjectileManager182||physics!=sfProjectilePhysics182){
  memset(sfArrowMeta,0,sizeof(sfArrowMeta));memset(sfBoltMeta,0,sizeof(sfBoltMeta));
  memset(sfRemoteConfig,0,sizeof(sfRemoteConfig));memset(sfArcherConfig,0,sizeof(sfArcherConfig));
  memset(sfArcherTemplate,0,sizeof(sfArcherTemplate));memset(sfPendingArrows182,0,sizeof(sfPendingArrows182));memset(sfMotionTime182,0,sizeof(sfMotionTime182));
  sfProjectileWorld182=world;sfProjectileManager182=mgr;sfProjectilePhysics182=physics;
 }
 return mgr&&physics;
}
static void *sf_resolve_projectile_manager(void){
 void *world=current_world(),*mgr=sf_projectile_manager182(world);
 return sf_projectile_context182(world,mgr)?mgr:0;
}
static int sf_bind_projectile_manager182(void *mgr){
 if(mgr&&sfProjectilePhysics182&&mgr==sfProjectileManager182&&*(void**)((char*)mgr+0x18)==sfProjectilePhysics182)return 1;
 return mgr&&mgr==sf_resolve_projectile_manager();
}
static int sf_send_cast_packet(void *player){
 void *main=((void *(*)(void))(host+0x46e760))();if(!readable(main,8)||!readable(player,0x14e8))return 0;void *network=*(void **)main;if(!readable(network,8))return 0;
 void *packet=((void *(*)(void *,unsigned char))(host+0x3ca0a0))(network,SF_PACKET_PLAYER_CAST);if(!readable(packet,8)||!readable(*(void **)packet,32))return 0;
 ((void (*)(void *,void *))(host+0x59c6e0))(packet,(char *)player+8);
 return ((uint32_t (*)(void *,unsigned char))(*(void ***)packet)[3])(packet,1)!=0;
}
static int sf_speed_valid(unsigned v){return v>=100&&v<=300&&((v-100)%20u)==0;}
/* RC8 packs 100..300% as a 0..10 step code so values above 255 never wrap. */
static unsigned sf_net_pack_adv(int count,int speed,int homing,int ric,int split,int chain,int castspeed){int vsi=(speed-100)/20,csi=(castspeed-100)/8;if(vsi<0)vsi=0;if(vsi>10)vsi=10;if(csi<0)csi=0;if(csi>10)csi=10;return SF_NET_PACK_MAGIC|((unsigned)vsi&0xfu)|(((unsigned)count&0xfu)<<4)|((homing?1u:0u)<<8)|(((unsigned)ric&3u)<<9)|(((unsigned)split&3u)<<11)|(((unsigned)chain&3u)<<13)|(((unsigned)csi&0xfu)<<15);}
static int sf_net_unpack_adv(unsigned packed,int *count,int *speed,int *homing,int *ric,int *split,int *chain,int *castspeed){if((packed&0xff000000u)!=SF_NET_PACK_MAGIC)return 0;int v=100+(int)(packed&0xfu)*20,c=(int)((packed>>4)&0xfu),h=(int)((packed>>8)&1u),r=(int)((packed>>9)&3u),sp=(int)((packed>>11)&3u),ch=(int)((packed>>13)&3u),cs=100+(int)((packed>>15)&0xfu)*8;if(c<1||c>SF_MAX_BOLTS||!sf_speed_valid((unsigned)v)||r>3||sp>3||ch>3||cs<100||cs>180||((cs-100)%8))return 0;if(count)*count=c;if(speed)*speed=v;if(homing)*homing=h;if(ric)*ric=r;if(split)*split=sp;if(chain)*chain=ch;if(castspeed)*castspeed=cs;return 1;}
static int sf_scale_last_magic_speed(void *mgr,int pct){
 if(!mgr||!readable((char *)mgr+0x28,16))return 0;unsigned char *begin=*(unsigned char **)((char *)mgr+0x28),*end=*(unsigned char **)((char *)mgr+0x30);
 if(!begin||!end||end<=begin)return 0;uintptr_t bytes=(uintptr_t)(end-begin);if(bytes<0x100||bytes%0x100)return 0;
 float *speed=(float *)(end-0x30);if(!readable(speed,sizeof(float)))return 0;
 /* A zero or non-finite MGEF multiplier leaves native physics at the origin. */
 float base=*speed;if(!(base>0.f&&base<100000.f))base=1.f;
 *speed=base*(sf_speed_valid((unsigned)pct)?(float)pct/100.f:1.f);return 1;
}

/* Advanced Spellforge runtime. Metadata is kept outside MagicBoltState because the engine vector can reallocate. */
static float sf_sqrtf(float x){return x>0.f?__builtin_sqrtf(x):0.f;}
static float sf_len3(const float v[3]){return sf_sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);}
static int sf_norm3(float v[3]){float n=sf_len3(v);if(n<.00001f)return 0;v[0]/=n;v[1]/=n;v[2]/=n;return 1;}
static float sf_dot3(const float a[3],const float b[3]){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static void sf_forward_from_node(void *node,float d[3]){
 double qx=*(double *)((char *)node+0x108),qy=*(double *)((char *)node+0x110),qz=*(double *)((char *)node+0x118),qw=*(double *)((char *)node+0x120);
 d[0]=(float)(2.0*(qx*qy-qw*qz));d[1]=(float)(1.0-2.0*(qx*qx+qz*qz));d[2]=(float)(2.0*(qy*qz+qw*qx));if(!sf_norm3(d)){d[0]=0;d[1]=1;d[2]=0;}
}
static void sf_quat_from_forward(const float in[3],double q[4]){
 float d[3]={in[0],in[1],in[2]};if(!sf_norm3(d)){q[0]=q[1]=q[2]=0.;q[3]=1.;return;}float dot=d[1];
 if(dot<-0.9999f){q[0]=1.;q[1]=q[2]=q[3]=0.;return;}float w=sf_sqrtf((1.f+dot)*.5f);float den=2.f*w;if(den<.0001f){q[0]=1.;q[1]=q[2]=q[3]=0.;return;}
 q[0]=d[2]/den;q[1]=0.;q[2]=-d[0]/den;q[3]=w;
}
static void sf_dirty_projectile_bound182(void *node){
 void (*dirty)(void*)=0;memcpy(&dirty,host+0x78a5a0u,sizeof(dirty));
 if(dirty)dirty(node);
}
static void sf_set_node_direction(void *node,const float dir[3]){
 if(!readable(node,0x128))return;
 double q[4];sf_quat_from_forward(dir,q);
 memcpy((char*)node+0x108,q,sizeof(q));sf_dirty_projectile_bound182(node);
}
static void sf_set_node_position(void *node,const float p[3]){
 if(!readable(node,0x108)||!sf_valid_projectile_position182(p))return;
 double *xyz=(double*)((char*)node+0xf0);
 for(unsigned i=0;i<3;i++)xyz[i]=p[i];
 sf_dirty_projectile_bound182(node);
}
static void sf_copy_text(char *dst,size_t cap,const char *src){if(!cap)return;if(!src){dst[0]=0;return;}size_t i=0;for(;i+1<cap&&src[i];i++)dst[i]=src[i];dst[i]=0;}
static int sf_spell_target_info(const char *spellId,char *name,size_t nameCap){
 if(!spellId||!spellId[0])return 0;void *world=current_world();if(!world)return 0;NativeString key=borrowed(spellId);
 void *spell=((void *(*)(void *,const NativeString *))(host+SF_SPELL_FIND_RVA))((char *)world+0x768,&key);if(!spell||!readable(spell,0x68))return 0;
 const SfEffectList *fx=(const SfEffectList *)((char *)spell+0x50);if(!readable(fx,sizeof(*fx))||!fx->begin||!fx->end)return 0;
 uintptr_t b=(uintptr_t)fx->begin,e=(uintptr_t)fx->end;if(e<b||(e-b)%sizeof(SfEnam))return 0;size_t count=(size_t)((e-b)/sizeof(SfEnam));
 if(count==0||count>64||!readable(fx->begin,count*sizeof(SfEnam)))return 0;int target=0;for(size_t i=0;i<count;i++)if(fx->begin[i].range==2){target=1;break;}if(!target)return 0;
 if(name&&nameCap){const char *display=sf_native_string_data((const NativeString *)((char *)spell+0x30));sf_copy_text(name,nameCap,(display&&display[0])?display:spellId);}return 1;
}
static void sf_target_cache_reset(void){sfTargetCount=0;sfSpellPage=0;sfSpellPages=1;for(int i=0;i<SF_TARGET_CACHE_MAX;i++){sfTargetIds[i][0]=0;sfTargetNames[i][0]=0;sfTargetServerIndex[i]=0;}}
static void sf_target_cache_add(const char *id,int serverIndex){
 if(!id||!id[0]||sfTargetCount>=SF_TARGET_CACHE_MAX)return;for(int i=0;i<sfTargetCount;i++)if(!_stricmp(sfTargetIds[i],id))return;char label[192]={0};if(!sf_spell_target_info(id,label,sizeof(label)))return;
 sf_copy_text(sfTargetIds[sfTargetCount],sizeof(sfTargetIds[0]),id);sf_copy_text(sfTargetNames[sfTargetCount],sizeof(sfTargetNames[0]),label);sfTargetServerIndex[sfTargetCount]=serverIndex;sfTargetCount++;
}
static void sf_target_cache_ingest_page(int page){for(int i=0;i<6;i++)if(sfSpellChoiceIds[i][0])sf_target_cache_add(sfSpellChoiceIds[i],page*6+i+1);}
static void *sf_caster_key(const void *caster){if(!caster||!readable(caster,sizeof(SfPtr)))return 0;return ((const SfPtr *)caster)->mRef;}
static SfRemoteConfig *sf_remote_cfg_slot(void *key){
 if(!key)return 0;SfRemoteConfig *freeSlot=0,*oldest=&sfRemoteConfig[0];for(int i=0;i<SF_REMOTE_CFG_MAX;i++){SfRemoteConfig *c=&sfRemoteConfig[i];if(c->used&&c->casterRef==key)return c;if(!c->used&&!freeSlot)freeSlot=c;if(c->stamp<oldest->stamp)oldest=c;}return freeSlot?freeSlot:oldest;
}
static void sf_remote_cfg_set(const void *caster,int spread,const char *secondary,int castSpeed){void *key=sf_caster_key(caster);SfRemoteConfig *c=sf_remote_cfg_slot(key);if(!c)return;memset(c,0,sizeof(*c));c->used=1;c->casterRef=key;c->spread=spread<0?0:spread>SF_SPREAD_MAX?SF_SPREAD_MAX:spread;c->castSpeed125=castSpeed;c->stamp=GetTickCount64();sf_copy_text(c->secondary,sizeof(c->secondary),secondary?secondary:"");}
static SfRemoteConfig *sf_remote_cfg_get(const void *caster){void *key=sf_caster_key(caster);if(!key)return 0;ULONGLONG now=GetTickCount64();for(int i=0;i<SF_REMOTE_CFG_MAX;i++){SfRemoteConfig *c=&sfRemoteConfig[i];if(c->used&&c->casterRef==key){if(now-c->stamp>30000){memset(c,0,sizeof(*c));return 0;}return c;}}return 0;}
static int sf_magic_class_local(void){return currentClass==2||currentClass==9;}
static int sf_archer_class_local(void){return currentClass==7;}
static int sf_thrown_class_local(void){return currentClass==7||currentClass==8;}
static SfArcherConfig *sf_archer_cfg_slot(void *key){
 if(!key)return 0;SfArcherConfig *freeSlot=0,*oldest=&sfArcherConfig[0];for(int i=0;i<SF_REMOTE_CFG_MAX;i++){SfArcherConfig *c=&sfArcherConfig[i];if(c->used&&c->casterRef==key)return c;if(!c->used&&!freeSlot)freeSlot=c;if(c->stamp<oldest->stamp)oldest=c;}return freeSlot?freeSlot:oldest;
}
static void sf_archer_cfg_set(const void *caster,int count,int spread,int speed,int homing,int ric,int split,int chain,int dropTop,const char *secondary){
 void *key=sf_caster_key(caster);SfArcherConfig *c=sf_archer_cfg_slot(key);if(!c)return;memset(c,0,sizeof(*c));c->used=1;c->casterRef=key;c->stamp=GetTickCount64();c->count=count<1?1:count>SF_MAX_BOLTS?SF_MAX_BOLTS:count;c->spread=spread<0?0:spread>SF_SPREAD_MAX?SF_SPREAD_MAX:spread;c->speed=sf_speed_valid((unsigned)speed)?speed:100;c->homing=homing?1:0;c->ricochet=ric<0?0:ric>3?3:ric;c->split=split<0?0:split>3?3:split;c->chain=chain<0?0:chain>3?3:chain;c->dropTop=dropTop?1:0;sf_copy_text(c->secondary,sizeof(c->secondary),secondary?secondary:"");
}
static int sf_archer_cfg_take(const void *caster,SfArcherConfig *out){
 void *key=sf_caster_key(caster);if(!key)return 0;ULONGLONG now=GetTickCount64();for(int i=0;i<SF_REMOTE_CFG_MAX;i++){SfArcherConfig *c=&sfArcherConfig[i];if(c->used&&c->casterRef==key){if(now-c->stamp>3000){memset(c,0,sizeof(*c));return 0;}if(out)*out=*c;memset(c,0,sizeof(*c));return 1;}}return 0;
}
static SfArcherTemplate *sf_archer_template_slot(void *key){
 if(!key)return 0;SfArcherTemplate *freeSlot=0,*oldest=&sfArcherTemplate[0];for(int i=0;i<SF_REMOTE_CFG_MAX;i++){SfArcherTemplate *t=&sfArcherTemplate[i];if(t->used&&t->casterRef==key)return t;if(!t->used&&!freeSlot)freeSlot=t;if(t->stamp<oldest->stamp)oldest=t;}return freeSlot?freeSlot:oldest;
}
static void sf_archer_template_set(const void *caster,const SfPtr *projectile,const SfPtr *bow,float baseSpeed,float attackStrength){
 void *key=sf_caster_key(caster);SfArcherTemplate *t=sf_archer_template_slot(key);if(!t||!projectile||!bow)return;memset(t,0,sizeof(*t));t->used=1;t->casterRef=key;t->stamp=GetTickCount64();t->projectile=*projectile;t->bow=*bow;t->baseSpeed=baseSpeed;t->attackStrength=attackStrength;
}
static SfArcherTemplate *sf_archer_template_get(const void *caster){
 void *key=sf_caster_key(caster);if(!key)return 0;ULONGLONG now=GetTickCount64();for(int i=0;i<SF_REMOTE_CFG_MAX;i++){SfArcherTemplate *t=&sfArcherTemplate[i];if(t->used&&t->casterRef==key){if(now-t->stamp>10000){memset(t,0,sizeof(*t));return 0;}return t;}}return 0;
}
static void sf_pack_archer_text(char *out,size_t cap,int spread,int dropTop,const char *secondary){if(!out||!cap)return;if(spread<0)spread=0;if(spread>SF_SPREAD_MAX)spread=SF_SPREAD_MAX;_snprintf(out,cap,"%d|%d|%s",spread,dropTop?1:0,secondary?secondary:"");out[cap-1]=0;}
static void sf_unpack_archer_text(const char *text,int *spreadOut,int *dropOut,const char **secondaryOut){int spread=0,drop=0;const char *secondary="";if(text){const char *p=text;while(*p>='0'&&*p<='9'){spread=spread*10+(*p-'0');if(spread>SF_SPREAD_MAX)spread=SF_SPREAD_MAX;p++;}if(*p=='|'){p++;drop=(*p=='1');while(*p&&*p!='|')p++;if(*p=='|')secondary=p+1;}}if(spreadOut)*spreadOut=spread;if(dropOut)*dropOut=drop;if(secondaryOut)*secondaryOut=secondary;}
static unsigned char *sf_last_arrow_state(void *mgr){if(!mgr||!readable((char *)mgr+0x40,16))return 0;unsigned char *b=*(unsigned char **)((char *)mgr+0x40),*e=*(unsigned char **)((char *)mgr+0x48);if(!b||!e||e<=b||(uintptr_t)(e-b)%0xb0||(e-b)<0xb0)return 0;return e-0xb0;}
#include "arrow_policy87.h"
#include "arrow_visual87.h"
static SfArrowMeta *sf_arrow_meta_find(int projectileId){for(int i=0;i<SF_ARROW_META_MAX;i++)if(sfArrowMeta[i].used&&sfArrowMeta[i].projectileId==projectileId)return &sfArrowMeta[i];return 0;}
static void sf_arrow_meta_remove(int projectileId){SfArrowMeta *m=sf_arrow_meta_find(projectileId);if(m)memset(m,0,sizeof(*m));}
static SfArrowMeta *sf_arrow_meta_register(int projectileId,int homing,int ric,int split,int chain,int speed,const char *secondary,int generation,void *lastTargetRef,int authority,const SfPtr *projectile,const SfPtr *bow,float baseSpeed,float attackStrength){
 SfArrowMeta *m=sf_arrow_meta_find(projectileId);if(!m){for(int i=0;i<SF_ARROW_META_MAX;i++)if(!sfArrowMeta[i].used){m=&sfArrowMeta[i];break;}}if(!m){int oldest=0;for(int i=1;i<SF_ARROW_META_MAX;i++)if(sfArrowMeta[i].born<sfArrowMeta[oldest].born)oldest=i;m=&sfArrowMeta[oldest];}memset(m,0,sizeof(*m));m->used=1;m->projectileId=projectileId;m->homing=homing?1:0;m->ricochet=(unsigned char)(ric<0?0:ric>3?3:ric);m->split=(unsigned char)(split<0?0:split>3?3:split);m->chain=(unsigned char)(chain<0?0:chain>3?3:chain);m->generation=(unsigned char)(generation<0?0:generation>15?15:generation);m->speed=(unsigned short)(sf_speed_valid((unsigned)speed)?speed:100);m->authority=authority?1:0;m->lastTargetRef=lastTargetRef;m->born=GetTickCount64();if(projectile)m->projectile=*projectile;if(bow)m->bow=*bow;m->baseSpeed=baseSpeed;m->attackStrength=attackStrength;sf_copy_text(m->secondary,sizeof(m->secondary),secondary?secondary:"");return m;
}
static int sf_register_last_arrow(void *mgr,int homing,int ric,int split,int chain,int speed,const char *secondary,int generation,void *lastTargetRef,int authority,const SfPtr *projectile,const SfPtr *bow,float baseSpeed,float attackStrength){unsigned char *st=sf_last_arrow_state(mgr);if(!st||!readable(st,0xb0))return 0;int id=*(int *)(st+0x1c);if(id<0)return 0;return sf_arrow_meta_register(id,homing,ric,split,chain,speed,secondary,generation,lastTargetRef,authority,projectile,bow,baseSpeed,attackStrength)!=0;}
static int sf_any_arrow_homing(void){for(int i=0;i<SF_ARROW_META_MAX;i++)if(sfArrowMeta[i].used&&sfArrowMeta[i].homing)return 1;return 0;}
static void sf_pack_config_text(char *out,size_t cap,int spread,const char *secondary){if(!out||!cap)return;if(spread<0)spread=0;if(spread>SF_SPREAD_MAX)spread=SF_SPREAD_MAX;_snprintf(out,cap,"%d|%s",spread,secondary?secondary:"");out[cap-1]=0;}
static void sf_unpack_config_text(const char *text,int *spreadOut,const char **secondaryOut){int spread=0;const char *secondary="";if(text){const char *p=text;while(*p>='0'&&*p<='9'){spread=spread*10+(*p-'0');if(spread>SF_SPREAD_MAX)spread=SF_SPREAD_MAX;p++;}if(*p=='|')secondary=p+1;}if(spreadOut)*spreadOut=spread;if(secondaryOut)*secondaryOut=secondary;}
static void sf_assign_native(NativeString *s,const char *text){if(!s||!text)return;((void (*)(void *,const char *,size_t))(host+SF_NATIVE_STRING_ASSIGN_RVA))(s,text,strlen(text));}
static unsigned char *sf_last_magic_state(void *mgr){if(!mgr||!readable((char *)mgr+0x28,16))return 0;unsigned char *b=*(unsigned char **)((char *)mgr+0x28),*e=*(unsigned char **)((char *)mgr+0x30);if(!b||!e||e<=b||(uintptr_t)(e-b)%0x100||(e-b)<0x100)return 0;return e-0x100;}
static int sf_magic_pose185(void *mgr,const unsigned char *state,float pose[7]){
 if(!readable((char*)mgr+0x18,sizeof(void *))||!readable(state,0x100))return 0;
 void *physics=*(void**)((char*)mgr+0x18),*node=*(void*const*)state;
 if(!physics||!readable(node,0x128)||state[0x70])return 0;
 void *projectile=((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,*(const int*)(state+0x1c));
 if(!projectile)return 0;
 ((void(*)(void*,float*))(host+SF_PROJECTILE_GETPOS_RVA))(projectile,pose);
 const double *rotation=(const double*)((const char*)node+0x108);
 for(unsigned i=0;i<4;i++)pose[3+i]=(float)rotation[i];
 return sf_valid_projectile_origin182(pose);
}
static SfBoltMeta *sf_meta_find(int projectileId){for(int i=0;i<SF_META_MAX;i++)if(sfBoltMeta[i].used&&sfBoltMeta[i].projectileId==projectileId)return &sfBoltMeta[i];return 0;}
static void sf_meta_remove(int projectileId){SfBoltMeta *m=sf_meta_find(projectileId);if(m)memset(m,0,sizeof(*m));}
static SfBoltMeta *sf_meta_register(int projectileId,int homing,int ric,int split,int chain,int speed,const char *secondary,int generation,void *lastTargetRef,int authority){
 SfBoltMeta *m=sf_meta_find(projectileId);if(!m){for(int i=0;i<SF_META_MAX;i++)if(!sfBoltMeta[i].used){m=&sfBoltMeta[i];break;}}if(!m){int oldest=0;for(int i=1;i<SF_META_MAX;i++)if(sfBoltMeta[i].born<sfBoltMeta[oldest].born)oldest=i;m=&sfBoltMeta[oldest];}
 memset(m,0,sizeof(*m));m->used=1;m->projectileId=projectileId;m->homing=(unsigned char)(homing?1:0);m->ricochet=(unsigned char)(ric<0?0:ric>3?3:ric);m->split=(unsigned char)(split<0?0:split>3?3:split);m->chain=(unsigned char)(chain<0?0:chain>3?3:chain);m->generation=(unsigned char)(generation<0?0:generation>15?15:generation);m->speed=(unsigned short)(sf_speed_valid((unsigned)speed)?speed:100);m->authority=(unsigned char)(authority?1:0);m->targetLocked=0;memset(&m->homingTarget,0,sizeof(m->homingTarget));m->lastTargetRef=lastTargetRef;m->born=GetTickCount64();sf_copy_text(m->secondary,sizeof(m->secondary),secondary?secondary:"");return m;
}
static int sf_register_last_magic(void *mgr,int homing,int ric,int split,int chain,int speed,const char *secondary,int generation,void *lastTargetRef,int authority){unsigned char *st=sf_last_magic_state(mgr);if(!st||!readable(st,0x100))return 0;int id=*(int *)(st+0x1c);if(id<0)return 0;return sf_meta_register(id,homing,ric,split,chain,speed,secondary,generation,lastTargetRef,authority)!=0;}
static int sf_any_homing(void){for(int i=0;i<SF_META_MAX;i++)if(sfBoltMeta[i].used&&sfBoltMeta[i].homing)return 1;return 0;}
static int sf_ptr_position(const SfPtr *p,float out[3]){if(!p||!p->mRef||!readable(p->mRef,0x30))return 0;void *ref=((void *(*)(const void *))(host+0x2ad490))(p);float *pos=ref?((float *(*)(void *))(host+0x24d560))(ref):0;if(!pos||!readable(pos,3*sizeof(float)))return 0;out[0]=pos[0];out[1]=pos[1];out[2]=pos[2]+64.f;return 1;}
static int sf_collect_actors(const float pos[3],float radius,SfPtr **beginOut,SfPtr **endOut,void **allocationOut){
 if(beginOut)*beginOut=0;if(endOut)*endOut=0;if(allocationOut)*allocationOut=0;void *env=((void *(*)(void))(host+SF_ENV_GET_RVA))();if(!env||!readable(env,0x28))return 0;void *mech=*(void **)((char *)env+0x20);if(!mech||!readable(mech,8))return 0;void **vt=*(void ***)mech;if(!vt||!readable(vt,37*sizeof(void *)))return 0;void *fn=vt[36];if(!fn||!readable(fn,8))return 0;
 SfPtrVector vec={0,0,0};((void (*)(void *,const float *,float,SfPtrVector *))fn)(mech,pos,radius,&vec);
 size_t count=0;if(vec.begin&&vec.end>=vec.begin&&vec.cap>=vec.end)count=(size_t)(vec.end-vec.begin);
 if(count>8192)count=8192;
 if(count&&readable(vec.begin,count*sizeof(SfPtr)))memcpy(sfActorScratch,vec.begin,count*sizeof(SfPtr));else count=0;
 if(vec.begin){
  /* MSVC STL uses a 32-byte aligned allocation header for vectors >=4096 bytes. */
  void *allocation=vec.begin;size_t bytes=(size_t)((char*)vec.cap-(char*)vec.begin);
  if(bytes>=4096){allocation=((void**)vec.begin)[-1];}
  ((void (*)(void *))(host+0x736950u))(allocation);
 }
 if(beginOut)*beginOut=sfActorScratch;if(endOut)*endOut=sfActorScratch+count;return 1;
}
static int sf_pick_target(const float pos[3],const float forward[3],const SfPtr *caster,void *excludeRef,float radius,SfPtr *out){
 SfPtr *b=0,*e=0;void *mem=0;if(!sf_collect_actors(pos,radius,&b,&e,&mem))return 0;float best=1.0e30f;int found=0;for(SfPtr *it=b;it<e;it++){if(!it->mRef||it->mRef==(caster?caster->mRef:0)||it->mRef==excludeRef||(BTWBoss_Level83(caster)&&BTWBoss_Level83(it)))continue;float tp[3];if(!sf_ptr_position(it,tp))continue;float v[3]={tp[0]-pos[0],tp[1]-pos[1],tp[2]-pos[2]};float d2=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];if(d2<64.f*64.f)continue;if(forward){float n=sf_sqrtf(d2);if(n>.001f){float nd[3]={v[0]/n,v[1]/n,v[2]/n};if(sf_dot3(nd,forward)<.05f)continue;}}if(d2<best){best=d2;*out=*it;found=1;}}
 if(mem)HeapFree(GetProcessHeap(),0,mem);return found;
}
static int sf_send_config_packet(void *localPlayer,SfCastLayout *cast,int spread,const char *secondary,unsigned packed){
 if(!localPlayer||!cast)return 0;char meta[256];sf_pack_config_text(meta,sizeof(meta),spread,secondary);SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
 /* SFC7 is an event descriptor sent before TES3MP's ordinary pressed=true PlayerCast. Target.refId stays a genuine target field. */
 cast->target.isPlayer=0;cast->target.refNum=SF_TAG_CONFIG;cast->target.mpNum=packed;cast->type=0;cast->spellId=borrowed(meta);cast->hasProjectile=0;cast->pressed=0;cast->success=0;cast->instant=1;cast->shouldSend=0;
 int ok=sf_send_cast_packet(localPlayer);memcpy(cast,&saved,sizeof(saved));return ok;
}
static int sf_send_archer_config_packet(void *localPlayer,SfCastLayout *cast,int count,int spread,int speed,int homing,int ric,int split,int chain,int dropTop,const char *secondary){
 if(!sfNetReplication||!localPlayer||!cast)return 0;char meta[256];sf_pack_archer_text(meta,sizeof(meta),spread,dropTop,secondary);unsigned packed=sf_net_pack_adv(count,speed,homing,ric,split,chain,100);SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
 cast->target.isPlayer=0;cast->target.refNum=SF_TAG_ARCHER;cast->target.mpNum=packed;cast->type=0;cast->spellId=borrowed(meta);cast->hasProjectile=0;cast->pressed=0;cast->success=0;cast->instant=1;cast->shouldSend=0;int ok=sf_send_cast_packet(localPlayer);memcpy(cast,&saved,sizeof(saved));
 if(sfVerboseRuntimeLog){char line[280];_snprintf(line,sizeof(line),"SPELLFORGE ARCHER NET TX SFA7: sent=%d count=%d spread=%d speed=%d homing=%d ric=%d split=%d chain=%d",ok,count,spread,speed,homing,ric,split,chain);log_line(line);}return ok;
}
static int sf_send_arrow_child(const float start[3],const float dirIn[3],const SfArrowMeta *meta,int ric,int split,int chain){
 if(!sfNetReplication||!start||!dirIn||!meta)return 0;void *lp=sf_local_player();if(!lp)return 0;SfCastLayout *cast=(SfCastLayout*)((char*)lp+SF_LOCAL_CAST_OFFSET);if(!readable(cast,sizeof(*cast)))return 0;float d[3]={dirIn[0],dirIn[1],dirIn[2]};if(!sf_norm3(d))return 0;double q[4];sf_quat_from_forward(d,q);unsigned packed=sf_net_pack_adv(1,meta->speed,meta->homing,ric,split,chain,100);SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
 cast->target.isPlayer=0;cast->target.refNum=SF_TAG_ARCHER_CHILD;cast->target.mpNum=packed;cast->type=0;cast->spellId=borrowed(meta->secondary);cast->hasProjectile=1;cast->pressed=0;cast->success=0;cast->instant=1;cast->shouldSend=0;for(int i=0;i<3;i++)cast->projectileOrigin[i]=start[i];for(int i=0;i<4;i++)cast->projectileOrigin[i+3]=(float)q[i];int ok=sf_send_cast_packet(lp);memcpy(cast,&saved,sizeof(saved));if(sfVerboseRuntimeLog)log_line(ok?"SPELLFORGE ARCHER NET TX SAC7: child projectile mirrored.":"SPELLFORGE ARCHER NET TX SAC7 WARNING: child send failed.");return ok;
}
static int sf_send_magic_pose185(void *player,SfCastLayout *cast,const char *id,const float pose[7],unsigned tag,unsigned packed){
 if(!sf_valid_projectile_origin182(pose))return 0;
 SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
 cast->target.isPlayer=0;cast->target.refNum=tag;cast->target.mpNum=packed;
 cast->spellId=borrowed(id);cast->type=0;cast->pressed=0;cast->hasProjectile=1;
 cast->isHit=0;cast->success=tag==SF_TAG_PARENT;cast->instant=tag==SF_TAG_EXTRA||saved.instant;
 cast->shouldSend=0;memcpy(cast->projectileOrigin,pose,sizeof(cast->projectileOrigin));
 int sent=sf_send_cast_packet(player);memcpy(cast,&saved,sizeof(saved));return sent;
}
static int sf_send_replica_bolt(const char *spell,const float start[3],const float dirIn[3],int speed,const SfBoltMeta *meta,int ric,int split,int chain){
 if(!sfNetReplication||!spell||!spell[0]||!meta)return 0;void *lp=sf_local_player();if(!lp)return 0;
 SfCastLayout *cast=(SfCastLayout*)((char*)lp+SF_LOCAL_CAST_OFFSET);if(!readable(cast,sizeof(*cast)))return 0;
 float d[3]={dirIn[0],dirIn[1],dirIn[2]};if(!sf_norm3(d))return 0;double q[4];sf_quat_from_forward(d,q);
 float pose[7]={start[0],start[1],start[2],(float)q[0],(float)q[1],(float)q[2],(float)q[3]};
 if(!sf_valid_projectile_origin182(pose))return 0;
 unsigned packed=sf_net_pack_adv(1,speed,meta->homing,ric,split,chain,100);
 sf_send_config_packet(lp,cast,0,meta->secondary,packed);
 return sf_send_magic_pose185(lp,cast,spell,pose,SF_TAG_EXTRA,packed);
}

static void sf_process_hits_hook(void *mgr);
#include "sf_lightning_runtime22.h"

static int sf_spawn_magic_from_point(void *mgr,const char *spell,const SfPtr *caster,const float start[3],const float dirIn[3],int speed,const SfBoltMeta *parent,int ric,int split,int chain,void *lastTargetRef){
 int instant=parent&&parent->instantShock&&sf_lightning_spell(spell);if(instant&&sfHitsDepth&&sf22EventRemaining<=0)return 0;
 if(!mgr||!spell||!spell[0]||!caster||!caster->mRef||!sfMagicOriginal)return 0;float dir[3]={dirIn[0],dirIn[1],dirIn[2]};if(!sf_norm3(dir))return 0;unsigned char *previous=sf_last_magic_state(mgr);int previousId=previous?*(int *)(previous+0x1c):-1;NativeString sid=borrowed(spell);sfMagicDepth++;sfMagicOriginal(mgr,&sid,caster,dir);sfMagicDepth--;unsigned char *st=sf_last_magic_state(mgr);if(!st||!readable(st,0x100))return 0;void *node=*(void **)st;int projectileId=*(int *)(st+0x1c);if(projectileId==previousId)return 0;void *physics=*(void **)((char *)mgr+0x18);if(!physics)return 0;void *proj=((void *(*)(void *,int))(host+SF_GET_PROJECTILE_RVA))(physics,projectileId);if(!proj)return 0;((void (*)(void *,const float *))(host+SF_PROJECTILE_SETPOS_RVA))(proj,start);sf_set_node_position(node,start);sf_set_node_direction(node,dir);sf_scale_last_magic_speed(mgr,speed);int gen=parent?parent->generation+1:1;SfBoltMeta *cm=sf_meta_register(projectileId,parent?parent->homing:0,ric,split,chain,speed,parent?parent->secondary:"",gen,lastTargetRef,parent?parent->authority:1);if(cm&&instant){cm->instantShock=1;cm->visitedCount=parent->visitedCount;memcpy(cm->visited,parent->visited,sizeof(cm->visited));sf22_visit(cm->visited,&cm->visitedCount,lastTargetRef);sf_lightning_valid_targets(proj,start,caster,cm);if(sfHitsDepth)sf22EventRemaining--;float actual[3]={start[0],start[1],start[2]},end[3];float range=parent->chain>chain?SF22_CHAIN_RANGE:SF22_BEAM_RANGE;for(int i=0;i<3;i++)end[i]=start[i]+dir[i]*range;SfBoltMeta saved=*cm;int resolved=sf_lightning_resolve(mgr,st,end,actual);if(resolved<0){cm=sf_meta_find(projectileId);if(cm)cm->instantShock=0;}if(resolved>=0&&parent->authority&&!BTWBoss_Level83(caster))sf_send_lightning_segment(spell,start,actual,&saved,ric,split,chain,mgr,projectileId);}else if(cm&&parent&&parent->authority&&!BTWBoss_Level83(caster))sf_send_replica_bolt(spell,start,dir,speed,cm,ric,split,chain);return 1;
}
static void sf_rotate_xy(const float d[3],float c,float sn,float out[3]){out[0]=d[0]*c-d[1]*sn;out[1]=d[0]*sn+d[1]*c;out[2]=d[2];sf_norm3(out);}
static float sf_wrap_pi(float x){const float pi=3.14159265358979323846f,tau=6.28318530717958647692f;while(x>pi)x-=tau;while(x<-pi)x+=tau;return x;}
static float sf_sin_poly(float x){x=sf_wrap_pi(x);float x2=x*x;return x*(1.f+x2*(-.1666666667f+x2*(.0083333333f+x2*(-.0001984127f+x2*.0000027557f))));}
static float sf_cos_poly(float x){x=sf_wrap_pi(x);float x2=x*x;return 1.f+x2*(-.5f+x2*(.0416666667f+x2*(-.0013888889f+x2*(.0000248016f-x2*.0000002756f))));}
#include "sf_lightning_anchor46.h"
static float sf_spread_angle_deg(int index,int count,int spread){if(count<=1||spread<=0)return 0.f;if(spread>=SF_SPREAD_MAX)return 360.f*(float)index/(float)count;return (-(float)spread*.5f)+((float)spread*(float)index/(float)(count-1));}
static void sf_forward_from_origin(const float po[7],float d[3]){float qx=po[3],qy=po[4],qz=po[5],qw=po[6];d[0]=2.f*(qx*qy-qw*qz);d[1]=1.f-2.f*(qx*qx+qz*qz);d[2]=2.f*(qy*qz+qw*qx);if(!sf_norm3(d)){d[0]=0.f;d[1]=1.f;d[2]=0.f;}}
static void sf_origin_set_direction(float po[7],const float d[3]){double q[4];sf_quat_from_forward(d,q);po[3]=(float)q[0];po[4]=(float)q[1];po[5]=(float)q[2];po[6]=(float)q[3];}
static void sf_secondary_inflict(const char *spellId,const SfPtr *caster,const SfPtr *target,const float pos[3]){
 if(!spellId||!spellId[0]||!caster||!target||!target->mRef)return;void *world=current_world();if(!world)return;NativeString key=borrowed(spellId);void *spell=((void *(*)(void *,const NativeString *))(host+SF_SPELL_FIND_RVA))((char *)world+0x768,&key);if(!spell||!readable(spell,0x68))return;
 unsigned char obj[0x90] __attribute__((aligned(16)));memset(obj,0,sizeof(obj));((void (*)(void *,const SfPtr *,const SfPtr *,unsigned char,unsigned char))(host+SF_CASTSPELL_CTOR_RVA))(obj,caster,target,0,0);sf_assign_native((NativeString *)(obj+0x38),spellId);sf_assign_native((NativeString *)(obj+0x58),spellId);*(float *)(obj+0x78)=pos[0];*(float *)(obj+0x7c)=pos[1];*(float *)(obj+0x80)=pos[2];((void (*)(void *,const SfPtr *,const SfPtr *,const void *,int,unsigned char,unsigned char))(host+SF_CASTSPELL_INFLICT_RVA))(obj,target,caster,(char *)spell+0x50,2,0,1);((void (*)(void *))(host+SF_NATIVE_STRING_DTOR_RVA))(obj+0x58);((void (*)(void *))(host+SF_NATIVE_STRING_DTOR_RVA))(obj+0x38);
}
static void *sf_make_trampoline(unsigned char *target,size_t stolen){
 unsigned char *t=(unsigned char *)VirtualAlloc(0,stolen+14,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!t)return 0;memcpy(t,target,stolen);
 unsigned char *j=t+stolen;j[0]=0xff;j[1]=0x25;j[2]=j[3]=j[4]=j[5]=0;*(uintptr_t *)(j+6)=(uintptr_t)(target+stolen);FlushInstructionCache(GetCurrentProcess(),t,stolen+14);return t;
}
static int sf_patch_jump(unsigned char *target,size_t stolen,void *hook){
 if(stolen<14)return 0;DWORD old=0;if(!VirtualProtect(target,stolen,PAGE_EXECUTE_READWRITE,&old))return 0;memset(target,0x90,stolen);target[0]=0xff;target[1]=0x25;target[2]=target[3]=target[4]=target[5]=0;*(uintptr_t *)(target+6)=(uintptr_t)hook;DWORD tmp=0;VirtualProtect(target,stolen,old,&tmp);FlushInstructionCache(GetCurrentProcess(),target,stolen);return 1;
}
static void sf_log_cast(const char *prefix,const char *spell,int count,int spread,int speed){if(!sfVerboseRuntimeLog)return;char line[320];_snprintf(line,sizeof(line),"%s spell=%s projectiles=%d spread=%d speed=%d",prefix,spell?spell:"?",count,spread,speed);log_line(line);}

static void sf_destroy_cast_copy(void *cast){
 /* MSVC processCast(Cast by value) destroys these four strings at 0x4116cc..0x4116ee. */
 const unsigned offsets[4]={0x88,0x68,0x30,0x08};
 for(int i=0;i<4;i++)((void (*)(void*))(host+SF_NATIVE_STRING_DTOR_RVA))((char*)cast+offsets[i]);
}
#include "cast_hand_sync.h"

/* Shared cosmetic Cast sender; NetSync owns the event codec and playback.
   Restore all native bytes so a pending gameplay cast is never replaced. */
BTW_MODULE_API int BTWSkills_SendAnimationVisual(const void *actor,const char *text,unsigned length){
 if(!sfNetReplication||!actor||!readable(actor,sizeof(SfPtr))||!text||!length||length>=40u||!readable(text,length+1u))return 0;
 unsigned end=0;while(end<=length&&text[end])end++;if(end!=length)return 0;
 SfPtr local;if(!sf_world_player_ptr(&local)||!btw_cast_hand_actor_equal(&local,actor))return 0;
 void *player=sf_local_player();if(!player)return 0;
 SfCastLayout *cast=(SfCastLayout*)((char*)player+SF_LOCAL_CAST_OFFSET);if(!readable(cast,sizeof(*cast)))return 0;
 SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
 cast->target.isPlayer=0;cast->target.refNum=SF_TAG_CONFIG;cast->target.mpNum=sf_net_pack_adv(1,100,0,0,0,0,100);
 cast->type=0;cast->spellId=borrowed(text);cast->isHit=cast->hasProjectile=cast->pressed=cast->success=0;cast->instant=1;cast->shouldSend=0;
 int ok=sf_send_cast_packet(player);memcpy(cast,&saved,sizeof(saved));return ok;
}

static int sf_apply_remote_bolt183(void *mgr,unsigned char *state,const NativeString *spell,
 const float start[3],const float direction[3],int speed,int homing,int ric,int split,int chain,const char *secondary){
 if(!readable(state,0x100))return 0;
 int id=*(int*)(state+0x1c);
 void *node=*(void**)state,*physics=*(void**)((char*)mgr+0x18);
 if(!node||!physics)return 0;
 void *proj=((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,id);
 if(!proj)return 0;
 ((void(*)(void*,const float*))(host+SF_PROJECTILE_SETPOS_RVA))(proj,start);
 sf_set_node_position(node,start);sf_set_node_direction(node,direction);
 sf_scale_last_magic_speed(mgr,speed);
 /* A received origin is already absolute. The local muzzle/torso rebuild
    applies only to locally released first-generation lightning. */
 SfBoltMeta *meta=sf_meta_register(id,homing,ric,split,chain,speed,secondary,1,0,0);
 if(meta&&sf_lightning_spell(sf_native_string_data(spell))){
  meta->instantShock=1;
  float actual[3],end[3];
  for(int i=0;i<3;i++)end[i]=start[i]+direction[i]*SF22_BEAM_RANGE;
  sf_lightning_resolve(mgr,state,end,actual);
 }
 return meta!=0;
}
static int sf_spawn_remote_magic_visual(void *mgr,const NativeString *spell,const void *caster,
 const float start[3],const float dirIn[3],int speed,int homing,int ric,int split,int chain,const char *secondary){
 if(!mgr||!spell||!caster||!start||!dirIn||!sfMagicOriginal)return 0;
 float dir[3]={dirIn[0],dirIn[1],dirIn[2]};
 if(!sf_norm3(dir))return 0;
 unsigned char *before=sf_last_magic_state(mgr);
 int oldId=before?*(int*)(before+0x1c):-1;
 sfMagicDepth++;sfMagicOriginal(mgr,spell,caster,dir);sfMagicDepth--;
 unsigned char *state=sf_last_magic_state(mgr);
 if(!state||!sf_new_projectile_id182(oldId,*(int*)(state+0x1c)))return 0;
 return sf_apply_remote_bolt183(mgr,state,spell,start,dir,speed,homing,ric,split,chain,secondary);
}
static int boss_anim83(void*,const NativeString*,const void*,int,unsigned char,float,const NativeString*,const NativeString*,float,size_t,unsigned char);
static int boss_magic83(void*,const NativeString*,const void*,const float*);

static int sf_arrow_config_pending182(void *caster){
 ULONGLONG now=GetTickCount64();
 for(unsigned i=0;i<SF_REMOTE_CFG_MAX;i++)
  if(sfArcherConfig[i].used&&sfArcherConfig[i].casterRef==caster&&now-sfArcherConfig[i].stamp<=3000)return 1;
 return 0;
}
static void sf_launch_arrow_replica182(void *mgr,const void *caster,const SfArcherTemplate *t,const SfPendingArrow182 *event){
 const float *p=event->pose;
 double q[4]={p[3],p[4],p[5],p[6]};
 float speed=t->baseSpeed*((float)event->speed/100.f);
 if(!(speed>0.f&&speed<1000000.f)||!t->projectile.mRef||!t->bow.mRef)return;
 sfProjectileDepth++;
 unsigned char *state=sf_arrow_native_launch87(mgr,caster,&t->projectile,p,q,&t->bow,speed,t->attackStrength);
 sfProjectileDepth--;
 if(state)sf_register_last_arrow(mgr,event->homing,event->ricochet,event->split,event->chain,event->speed,
    event->secondary,1,0,0,&t->projectile,&t->bow,t->baseSpeed,t->attackStrength);
}
static void sf_queue_arrow_replica182(const SfPendingArrow182 *event){
 SfPendingArrow182 *oldest=&sfPendingArrows182[0];
 for(unsigned i=0;i<sizeof(sfPendingArrows182)/sizeof(sfPendingArrows182[0]);i++){
  SfPendingArrow182 *entry=sfPendingArrows182+i;
  if(!entry->casterRef||event->stamp-entry->stamp>3000){*entry=*event;return;}
  if(entry->stamp<oldest->stamp)oldest=entry;
 }
 *oldest=*event;
}
static void sf_drain_arrow_replicas182(void *mgr,const void *caster){
 SfArcherTemplate *t=sf_archer_template_get(caster);
 if(!t)return;
 ULONGLONG now=GetTickCount64();
 for(unsigned i=0;i<sizeof(sfPendingArrows182)/sizeof(sfPendingArrows182[0]);i++){
  SfPendingArrow182 *entry=sfPendingArrows182+i;
  if(!entry->casterRef)continue;
  if(now-entry->stamp<=3000){
   if(entry->casterRef!=t->casterRef)continue;
   sf_launch_arrow_replica182(mgr,caster,t,entry);
  }
  entry->casterRef=0;
 }
}
static void sf_processcast_hook(void *cast,const void *caster){
 if(cast&&readable(cast,sizeof(SfCastLayout))&&((SfCastLayout*)cast)->type==0)BTWBoss_ReceiveCast83(caster,sf_native_string_data(&((SfCastLayout*)cast)->spellId));
 if(!sfProcessCastOriginal)return;if(!cast||!readable(cast,0xd0)){sfProcessCastOriginal(cast,caster);return;}
 unsigned tag=*(unsigned *)((char *)cast+SF_CAST_TARGET_REFNUM),packed=*(unsigned *)((char *)cast+SF_CAST_TARGET_MPNUM);
 /* Consume every H30-looking SFC7 descriptor before decoding the gameplay
    packing marker.  A malformed cosmetic packet must never fall through to
    the ordinary processCast damage path. */
 if(tag==SF_TAG_CONFIG){
  const SfCastLayout *visual=(const SfCastLayout*)cast;
  const char *text=sf_native_string_data(&visual->spellId);
  int clean=visual->type==0&&!visual->target.isPlayer&&!visual->isHit&&!visual->hasProjectile&&!visual->pressed&&!visual->success&&visual->instant;
  if(BTWNetSync_ReceiveAnimationVisual(caster,text,(unsigned)visual->spellId.size,clean&&!btw_cast_hand_is_local(caster))){sf_destroy_cast_copy(cast);return;}
  if(btw_cast_hand_receive(visual,caster)){sf_destroy_cast_copy(cast);return;}
 }
 int netCount=0,netSpeed=0,h=0,r=0,sp=0,ch=0,cs=100;int marked=(*(unsigned char *)((char *)cast+SF_CAST_TARGET_ISPLAYER)==0&&sf_net_unpack_adv(packed,&netCount,&netSpeed,&h,&r,&sp,&ch,&cs));
 if(marked&&(tag==SF_TAG_CONFIG||tag==SF_TAG_ARCHER||tag==SF_TAG_PARENT||tag==SF_TAG_EXTRA||tag==SF_TAG_ARCHER_CHILD))sf_resolve_projectile_manager();
 if(marked&&tag==SF_TAG_CONFIG){const char *meta=sf_native_string_data((NativeString *)((char *)cast+SF_CAST_SPELLID)),*secondary="";int spread=0;sf_unpack_config_text(meta,&spread,&secondary);sf_remote_cfg_set(caster,spread,secondary,cs);if(sfVerboseRuntimeLog){char line[280];_snprintf(line,sizeof(line),"SPELLFORGE NET RX SFC7: count=%d spread=%d speed=%d castspeed=%d secondary=%s",netCount,spread,netSpeed,cs,secondary&&secondary[0]?secondary:"<none>");log_line(line);}sf_destroy_cast_copy(cast);return;}
 if(marked&&tag==SF_TAG_ARCHER){const char *meta=sf_native_string_data((NativeString *)((char *)cast+SF_CAST_SPELLID)),*secondary="";int spread=0,drop=0;sf_unpack_archer_text(meta,&spread,&drop,&secondary);sf_archer_cfg_set(caster,netCount,spread,netSpeed,h,r,sp,ch,drop,secondary);if(sfVerboseRuntimeLog){char line[300];_snprintf(line,sizeof(line),"SPELLFORGE ARCHER NET RX SFA7: count=%d spread=%d speed=%d homing=%d ric=%d split=%d chain=%d",netCount,spread,netSpeed,h,r,sp,ch);log_line(line);}sf_destroy_cast_copy(cast);return;}
 if(marked&&tag==SF_TAG_ARCHER_CHILD){
  const SfCastLayout *child=cast;
  void *mgr=sf_resolve_projectile_manager(),*key=sf_caster_key(caster);
  if(mgr&&key&&sfLaunchProjectileOriginal&&child->hasProjectile&&child->type==0&&
     !child->pressed&&!child->success&&sf_valid_projectile_origin182(child->projectileOrigin)){
   SfPendingArrow182 event={.casterRef=key,.stamp=GetTickCount64(),.speed=netSpeed,.homing=h,.ricochet=r,.split=sp,.chain=ch};
   memcpy(event.pose,child->projectileOrigin,sizeof(event.pose));
   sf_copy_text(event.secondary,sizeof(event.secondary),sf_native_string_data(&child->spellId));
   SfArcherTemplate *t=sf_archer_template_get(caster);
   if(t&&!sf_arrow_config_pending182(key))sf_launch_arrow_replica182(mgr,caster,t,&event);
   else sf_queue_arrow_replica182(&event);
  }
  sf_destroy_cast_copy(cast);return;
 }
 if(marked&&tag==SF_TAG_PARENT){
  const SfCastLayout *release=cast;
  if(release->type||release->pressed||!release->success||!release->hasProjectile||
     !sf_valid_projectile_origin182(release->projectileOrigin)){sf_destroy_cast_copy(cast);return;}
  void *mgr=sf_resolve_projectile_manager();
  const char *id=sf_native_string_data(&release->spellId);
  if(!mgr||!sfMagicOriginal||!id||!id[0]){sfProcessCastOriginal(cast,caster);return;}
  char spellId[192],secondary[192];
  SfRemoteConfig *cfg=sf_remote_cfg_get(caster);
  int spread=cfg?cfg->spread:0;
  sf_copy_text(secondary,sizeof(secondary),cfg?cfg->secondary:"");
  sf_copy_text(spellId,sizeof(spellId),id);
  float origin[7],base[3];
  memcpy(origin,release->projectileOrigin,sizeof(origin));sf_forward_from_origin(origin,base);
  unsigned char *before=sf_last_magic_state(mgr);
  int previous=before?*(int*)(before+0x1c):-1;
  /* Native processCast owns the primary projectile and the Cast strings.
     Do the real release before applying the extra volley visuals. */
  sfMagicDepth++;sfProcessCastOriginal(cast,caster);sfMagicDepth--;
  if(mgr!=sf_resolve_projectile_manager())return;
  NativeString spell=borrowed(spellId);
  unsigned char *primary=sf_last_magic_state(mgr);
  int made;
  if(primary&&sf_new_projectile_id182(previous,*(int*)(primary+0x1c))){
   made=sf_apply_remote_bolt183(mgr,primary,&spell,origin,base,netSpeed,h,r,sp,ch,secondary);
  }else made=sf_spawn_remote_magic_visual(mgr,&spell,caster,origin,base,netSpeed,h,r,sp,ch,secondary);
  if(!made)return;
  int parent=(netCount-1)/2;
  float parentAngle=sf_spread_angle_deg(parent,netCount,spread);
  for(int i=0;i<netCount;i++){
   if(i==parent)continue;
   float angle=(sf_spread_angle_deg(i,netCount,spread)-parentAngle)*.01745329251994329577f,dir[3];
   sf_rotate_xy(base,sf_cos_poly(angle),sf_sin_poly(angle),dir);
   sf_spawn_remote_magic_visual(mgr,&spell,caster,origin,dir,netSpeed,h,r,sp,ch,secondary);
  }
  if(sf_lightning_spell(spellId))sf_process_hits_hook(mgr);
  return;
 }
 int synthetic=(marked&&tag==SF_TAG_EXTRA&&*(unsigned char *)((char *)cast+SF_CAST_TYPE)==0&&*(unsigned char *)((char *)cast+SF_CAST_HASPROJECTILE));
 if(!synthetic){sfProcessCastOriginal(cast,caster);return;}
 void *netMgr=sf_resolve_projectile_manager();if(!netMgr||!sfMagicOriginal){log_line("SPELLFORGE NET RX SFX7 DROP: World ProjectileManager unavailable.");sf_destroy_cast_copy(cast);return;}
 if(packed&SF22_NET_INSTANT_BIT){sf_receive_lightning_segment(netMgr,(const SfCastLayout*)cast,(const SfPtr*)caster,h,r,sp,ch,netSpeed);sf_destroy_cast_copy(cast);return;}
 if(!sf_valid_projectile_origin182(((const SfCastLayout*)cast)->projectileOrigin)){sf_destroy_cast_copy(cast);return;}
 NativeString *spell=(NativeString *)((char *)cast+SF_CAST_SPELLID);const char *id=sf_native_string_data(spell);SfRemoteConfig *cfg=sf_remote_cfg_get(caster);const char *secondary=cfg?cfg->secondary:"";float *po=(float *)((char*)cast+SF_CAST_PROJECTILE_ORIGIN),start[3]={po[0],po[1],po[2]},dir[3];sf_forward_from_origin(po,dir);
 int made=sf_spawn_remote_magic_visual(netMgr,spell,caster,start,dir,netSpeed,h,r,sp,ch,secondary);if(sf_lightning_spell(id))sf_process_hits_hook(netMgr);if(sfVerboseRuntimeLog){char line[200];_snprintf(line,sizeof(line),"SPELLFORGE NET RX SFX7 CHILD: spell=%s visual=%d",id?id:"?",made);log_line(line);}sf_destroy_cast_copy(cast);
}

static int sf_send_spellforge_network(void *localPlayer,void *raw,const float origins[SF_MAX_BOLTS][7],int count,int parent,int speed,const char *spell){
 if(!sfNetReplication||!localPlayer||!raw||count<1||count>SF_MAX_BOLTS||parent<0||parent>=count)return 0;
 SfCastLayout *cast=(SfCastLayout*)raw;
 if(cast->type||cast->pressed||!cast->success||!cast->hasProjectile)return 0;
 /* One real cast plus one pose for each confirmed additional bolt. A second
    client must not infer their trajectories from a possibly stale spread. */
 unsigned packed=sf_net_pack_adv(1,speed,sfHoming,sfRicochet,sfSplit,sfChain,sfCastSpeed);
 if(!sfCastStartConfigSent||sfSecondarySpell[0])sf_send_config_packet(localPlayer,cast,sfSpread,sfSecondarySpell,packed);
 sfCastStartConfigSent=0;
 int parentSent=sf_send_magic_pose185(localPlayer,cast,spell,origins[parent],SF_TAG_PARENT,packed);
 if(!parentSent)return 0; /* Native shouldSend remains set after a failed send. */
 cast->shouldSend=0;
 for(int i=0;i<count;i++)if(i!=parent)sf_send_magic_pose185(localPlayer,cast,spell,origins[i],SF_TAG_EXTRA,packed);
 return parentSent;
}

static int sf_drop_last_magic(void *mgr,void *localCast,const float *fallback){
 if(!sfDropTop||!mgr||!localCast||!readable((char *)mgr+0x28,16)||!readable((char *)mgr+0x18,8))return 0;unsigned char *begin=*(unsigned char **)((char *)mgr+0x28),*end=*(unsigned char **)((char *)mgr+0x30);if(!begin||!end||end-begin<0x100||((uintptr_t)(end-begin)%0x100))return 0;unsigned char *state=end-0x100;void *node=*(void **)state;int projectileId=*(int *)(state+0x1c);void *physics=*(void **)((char *)mgr+0x18);if(!node||!physics||!readable(node,0x130))return 0;
 float *po=(float *)((char *)localCast+SF_CAST_PROJECTILE_ORIGIN);if(!readable(po,7*sizeof(float)))return 0;float ox=po[0],oy=po[1],oz=po[2],qx=po[3],qy=po[4],qz=po[5],qw=po[6];float dx=2.f*(qx*qy-qw*qz),dy=1.f-2.f*(qx*qx+qz*qz),dz=2.f*(qy*qz+qw*qx);float tx,ty,tz;float f2=fallback?fallback[0]*fallback[0]+fallback[1]*fallback[1]+fallback[2]*fallback[2]:0.f;if(fallback&&f2>1.f){tx=ox+fallback[0];ty=oy+fallback[1];tz=oz+fallback[2];}else{tx=ox+dx*1200.f;ty=oy+dy*1200.f;tz=oz+dz*1200.f;}float np[3]={tx,ty,tz+650.f};void *proj=((void *(*)(void *,int))(host+SF_GET_PROJECTILE_RVA))(physics,projectileId);if(!proj||!readable(proj,0x100)||!sf_valid_projectile_position182(np))return 0;((void (*)(void *,const float *))(host+SF_PROJECTILE_SETPOS_RVA))(proj,np);sf_set_node_position(node,np);const float down[3]={0,0,-1};sf_set_node_direction(node,down);po[0]=np[0];po[1]=np[1];po[2]=np[2];po[3]=-0.70710677f;po[4]=0.f;po[5]=0.f;po[6]=0.70710677f;return 1;
}

static void sf_magicbolt_hook(void *mgr,const NativeString *spellId,const void *caster,const float *fallback){
 if(!sfMagicOriginal)return;
 if(!sf_bind_projectile_manager182(mgr)){sfMagicOriginal(mgr,spellId,caster,fallback);return;}
 if(sfMagicDepth){sfMagicOriginal(mgr,spellId,caster,fallback);return;}
 if(boss_magic83(mgr,spellId,caster,fallback))return;
 /* SFP7 remote volleys are expanded explicitly in sf_processcast_hook.
    Basic instant shock also covers ordinary player casts; skill modifiers
    retain the existing local Mage/Alchemist server-derived gate below. */
 void *localCast=((void *(*)(const void *))(host+0x40fb20))(caster),*localPlayer=sf_local_player();const char *spell=sf_native_string_data(spellId);
 if(!localCast||!localPlayer||localCast!=(char *)localPlayer+SF_LOCAL_CAST_OFFSET||!sf_magic_class_local()||!sfServerReady||!sfEnabled||!spell||!sfSelectedSpell[0]||_stricmp(spell,sfSelectedSpell)){
  unsigned char *previous=sf_last_magic_state(mgr);int oldId=previous?*(int*)(previous+0x1c):-1;
  sfMagicDepth++;sfMagicOriginal(mgr,spellId,caster,fallback);sfMagicDepth--;
  unsigned char *state=sf_last_magic_state(mgr);int isLocalPlayer=localPlayer&&localCast==(char*)localPlayer+SF_LOCAL_CAST_OFFSET;
  int isRemotePlayer=!isLocalPlayer&&caster&&readable(caster,sizeof(SfPtr))&&((unsigned char(*)(const SfPtr*))(host+0x3df000))((const SfPtr*)caster);
  if((isLocalPlayer||isRemotePlayer)&&state&&*(int*)(state+0x1c)!=oldId&&sf_lightning_spell(spell)){
   sf_lightning_anchor_initial(mgr,state,(const SfPtr*)caster,isLocalPlayer?localCast:0,0.f);
   SfBoltMeta *meta=sf_meta_register(*(int*)(state+0x1c),0,0,0,0,100,"",0,0,isLocalPlayer);if(meta){meta->instantShock=1;float actual[3];sf_lightning_resolve(mgr,state,0,actual);sf_process_hits_hook(mgr);}
  }
  return;
 }
 int count=sfProjectiles;if(count<1)count=1;if(count>sfMaxProjectiles)count=sfMaxProjectiles;if(count>SF_MAX_BOLTS)count=SF_MAX_BOLTS;int spread=sfSpread;if(spread<0)spread=0;if(spread>SF_SPREAD_MAX)spread=SF_SPREAD_MAX;int speed=sfSpeed;if(!sf_speed_valid((unsigned)speed))speed=100;
 void *ref=((void *(*)(const void *))(host+0x2ad490))(caster);float *pos=ref?((float *(*)(void *))(host+0x24d560))(ref):0;float baseYaw=0;int canSpread=pos&&readable(pos,24);if(canSpread)baseYaw=pos[5];
 int instant=sf_lightning_spell(spell);int instantIds[SF_MAX_BOLTS];for(int i=0;i<SF_MAX_BOLTS;i++)instantIds[i]=-1;
 float origins[SF_MAX_BOLTS][7];const float deg2rad=0.01745329251994329577f;
 int launched=0,poseCount=0;
 for(int i=0;i<count;i++){
  float angle=sf_spread_angle_deg(i,count,spread);if(canSpread)pos[5]=baseYaw+angle*deg2rad;
  unsigned char *oldState=sf_last_magic_state(mgr);int oldPid=oldState?*(int*)(oldState+0x1c):-1;
  sfMagicDepth++;sfMagicOriginal(mgr,spellId,caster,fallback);sfMagicDepth--;
  unsigned char *state=sf_last_magic_state(mgr);
  if(!state||!sf_new_projectile_id182(oldPid,*(int*)(state+0x1c)))continue;
  sf_scale_last_magic_speed(mgr,speed);
  if(sfDropTop&&!instant)sf_drop_last_magic(mgr,localCast,fallback);
  sf_register_last_magic(mgr,sfHoming,sfRicochet,sfSplit,sfChain,speed,sfSecondarySpell,0,0,1);
  if(instant){
   int pid=*(int*)(state+0x1c);SfBoltMeta *meta=sf_meta_find(pid);
   if(meta){meta->instantShock=1;instantIds[i]=pid;}
   sf_lightning_anchor_initial(mgr,state,(const SfPtr*)caster,localCast,angle);
  }
  const float *nativePose=((const SfCastLayout*)localCast)->projectileOrigin;
  if(sf_magic_pose185(mgr,state,origins[poseCount]))poseCount++;
  else if(sf_valid_projectile_origin182(nativePose))memcpy(origins[poseCount++],nativePose,sizeof(origins[0]));
  launched++;
 }
 if(canSpread)pos[5]=baseYaw;
 if(!launched){((SfCastLayout*)localCast)->hasProjectile=0;return;}
 if(poseCount){
  int parent=(poseCount-1)/2;SfCastLayout *cast=localCast;
  memcpy(cast->projectileOrigin,origins[parent],sizeof(cast->projectileOrigin));cast->hasProjectile=1;
  if(sfNetReplication)sf_send_spellforge_network(localPlayer,cast,origins,poseCount,parent,speed,spell);
 }
 if(instant){
  for(int i=0;i<count;i++){unsigned char *b=*(unsigned char**)((char*)mgr+0x28),*e=*(unsigned char**)((char*)mgr+0x30);if(!b||!e||e<b)break;for(unsigned char *state=b;state+0x100<=e;state+=0x100)if(*(int*)(state+0x1c)==instantIds[i]){float actual[3];sf_lightning_resolve(mgr,state,0,actual);break;}}
  sf_process_hits_hook(mgr);
 }
 sf_log_cast("SPELLFORGE RUNTIME: real MagicBolt",spell,launched,spread,speed);
}


static int sf_spawn_arrow_from_point(void *mgr,const SfPtr *caster,const float start[3],const float dirIn[3],const SfArrowMeta *parent,int ric,int split,int chain,void *lastTargetRef){
 if(!mgr||!caster||!caster->mRef||!start||!dirIn||!parent||!parent->projectile.mRef||!parent->bow.mRef||!sfLaunchProjectileOriginal)return 0;float dir[3]={dirIn[0],dirIn[1],dirIn[2]};if(!sf_norm3(dir))return 0;double q[4];sf_quat_from_forward(dir,q);unsigned char *before=sf_last_arrow_state(mgr);int oldId=before?*(int *)(before+0x1c):-1;float launchSpeed=parent->baseSpeed*((float)parent->speed/100.f);sfProjectileDepth++;sf_arrow_native_launch87(mgr,caster,&parent->projectile,start,q,&parent->bow,launchSpeed,parent->attackStrength);sfProjectileDepth--;unsigned char *st=sf_last_arrow_state(mgr);if(!st||!readable(st,0xb0))return 0;int pid=*(int *)(st+0x1c);if(pid==oldId)return 0;int gen=parent->generation+1;SfArrowMeta *cm=sf_arrow_meta_register(pid,parent->homing,ric,split,chain,parent->speed,parent->secondary,gen,lastTargetRef,parent->authority,&parent->projectile,&parent->bow,parent->baseSpeed,parent->attackStrength);if(cm&&parent->authority&&!BTWBoss_Level83(caster))sf_send_arrow_child(start,dir,cm,ric,split,chain);return cm!=0;
}
#ifdef BTW_CORE_PRIVATE
int BTWCombat_ThrowAngle44(const void *,const void *,const double [4],float,float,double [4]);
static void sf_launch_unmodified_profile44(void *mgr,const SfPtr *actor,const SfPtr *projectile,
 const float *pos,const double *orient,const SfPtr *bow,float speed,float strength){
 double adjusted[4];
 if(projectile->mRef==bow->mRef&&BTWCombat_ThrowAngle44(actor,projectile,orient,speed,strength,adjusted))
  orient=adjusted;
 sf_arrow_native_launch87(mgr,actor,projectile,pos,orient,bow,speed,strength);
}
#else
#define sf_launch_unmodified_profile44 sf_arrow_native_launch87
#endif
static void sf_launchprojectile_hook(void *mgr,const void *actorV,const void *projectileV,const float *pos,const double *orient,const void *bowV,float speed,float attackStrength){
 if(!sfLaunchProjectileOriginal)return;if(!sf_bind_projectile_manager182(mgr)){sfLaunchProjectileOriginal(mgr,actorV,projectileV,pos,orient,bowV,speed,attackStrength);return;}if(sfProjectileDepth){sf_arrow_native_launch87(mgr,actorV,projectileV,pos,orient,bowV,speed,attackStrength);return;}const SfPtr *actor=(const SfPtr*)actorV,*projectile=(const SfPtr*)projectileV,*bow=(const SfPtr*)bowV;
 /* Native releaseArrow passes the same live WEAP ref as projectile and bow
    for type-11 knives/stars; bows/bolts use distinct projectile/bow refs. */
 int type11=projectile&&bow&&projectile->mRef==bow->mRef;
 if(!mgr||!actor||!projectile||!bow||!pos||!orient||!readable(actor,sizeof(*actor))||!readable(projectile,sizeof(*projectile))||!readable(bow,sizeof(*bow))||!readable(pos,12)||!readable(orient,32)||!actor->mRef||!projectile->mRef||!bow->mRef||(!type11&&projectile->mRef==bow->mRef)){sf_arrow_native_launch87(mgr,actorV,projectileV,pos,orient,bowV,speed,attackStrength);return;}
 int isLocal=0,count=1,spread=0,pct=100,homing=0,ric=0,split=0,chain=0,dropTop=0;const char *secondary="";SfArcherConfig remoteCfg;memset(&remoteCfg,0,sizeof(remoteCfg));void *lp=sf_local_player(),*localCast=((void *(*)(const void *))(host+0x40fb20))(actorV);
 if(lp&&localCast==(char*)lp+SF_LOCAL_CAST_OFFSET){
  isLocal=1;
  if(type11&&equipment_class()==8){
   if(!sf_thrown_profile205(&count,&pct,&homing,&ric,&split,&chain)){
    sf_launch_unmodified_profile44(mgr,actor,projectile,pos,orient,bow,speed,attackStrength);return;
   }
  }else{
   if((type11?!sf_thrown_class_local():!sf_archer_class_local())||!sfServerReady||!sfEnabled){sf_launch_unmodified_profile44(mgr,actor,projectile,pos,orient,bow,speed,attackStrength);return;}
   if(type11&&currentClass==7&&!equipment_rank_v(7,21)){
    sf_launch_unmodified_profile44(mgr,actor,projectile,pos,orient,bow,speed,attackStrength);return;
   }
   count=sfProjectiles;if(count<1)count=1;if(count>sfMaxProjectiles)count=sfMaxProjectiles;if(count>SF_MAX_BOLTS)count=SF_MAX_BOLTS;spread=sfSpread;if(spread<0)spread=0;if(spread>SF_SPREAD_MAX)spread=SF_SPREAD_MAX;pct=sf_speed_valid((unsigned)sfSpeed)?sfSpeed:100;homing=sfHoming;ric=sfRicochet;split=sfSplit;chain=sfChain;dropTop=sfDropTop;secondary=sfSecondarySpell;
  }
 }else if(BTWBoss_Level83(actorV)){
  int l=BTWBoss_Level83(actorV);isLocal=localCast!=0;count=(int)boss_volley83(l);spread=4*l;pct=100+20*l;homing=l>=5;ric=(int)boss_tier3_83(l);split=chain=ric;dropTop=l>=8;
 }else{
  if(!sf_archer_cfg_take(actorV,&remoteCfg)){sf_arrow_native_launch87(mgr,actorV,projectileV,pos,orient,bowV,speed,attackStrength);return;}count=remoteCfg.count;spread=remoteCfg.spread;pct=remoteCfg.speed;homing=remoteCfg.homing;ric=remoteCfg.ricochet;split=remoteCfg.split;chain=remoteCfg.chain;dropTop=remoteCfg.dropTop;secondary=remoteCfg.secondary;
 }
 const float scaledSpeed=speed*((float)pct/100.f);
#ifdef BTW_CORE_PRIVATE
 double adjusted[4];
 if(isLocal&&type11&&!dropTop&&BTWCombat_ThrowAngle44(actor,projectile,orient,scaledSpeed,attackStrength,adjusted))
  orient=adjusted;
#endif
 double qx=orient[0],qy=orient[1],qz=orient[2],qw=orient[3];float base[3]={(float)(2.0*(qx*qy-qw*qz)),(float)(1.0-2.0*(qx*qx+qz*qz)),(float)(2.0*(qy*qz+qw*qx))};if(!sf_norm3(base)){sf_arrow_native_launch87(mgr,actorV,projectileV,pos,orient,bowV,speed,attackStrength);return;}const float deg2rad=0.01745329251994329577f;int made=0;
 int chargeThrown=type11&&isLocal&&lp&&localCast==(char*)lp+SF_LOCAL_CAST_OFFSET;
 sfProjectileDepth++;
 for(int i=0;i<count;i++){
  if(i&&chargeThrown&&(!made||!BTWCombat_ThrownExtra205(actor,projectile,0)))break;
  float a=sf_spread_angle_deg(i,count,spread)*deg2rad,c=sf_cos_poly(a),sn=sf_sin_poly(a),dir[3];sf_rotate_xy(base,c,sn,dir);
  float start[3]={pos[0],pos[1],pos[2]},launchDir[3]={dir[0],dir[1],dir[2]};
  if(dropTop){start[0]+=dir[0]*1200.f;start[1]+=dir[1]*1200.f;start[2]+=dir[2]*1200.f+650.f;launchDir[0]=0.f;launchDir[1]=0.f;launchDir[2]=-1.f;}
  double oq[4];sf_quat_from_forward(launchDir,oq);
  if(sf_arrow_native_launch87(mgr,actorV,projectileV,start,oq,bowV,scaledSpeed,attackStrength)){
   if(i&&chargeThrown)BTWCombat_ThrownExtra205(actor,projectile,1);
   if(sf_register_last_arrow(mgr,homing,ric,split,chain,pct,secondary,0,0,isLocal,projectile,bow,speed,attackStrength))made++;
  }
 }
 sfProjectileDepth--;
 if(made){
  if(sfNetReplication&&lp&&localCast==(char*)lp+SF_LOCAL_CAST_OFFSET)
   sf_send_archer_config_packet(lp,(SfCastLayout*)localCast,made,spread,pct,homing,ric,split,chain,dropTop,secondary);
  sf_archer_template_set(actor,projectile,bow,speed,attackStrength);
  if(!isLocal)sf_drain_arrow_replicas182(mgr,actor);
 }
 {char line[320];_snprintf(line,sizeof(line),"SPELLFORGE %s %s LOCAL-DRAW: projectiles=%d/%d spread=%d speed=%d homing=%d ric=%d split=%d chain=%d",type11?"THROWN":"ARCHER",isLocal?"LOCAL":"REMOTE",made,count,spread,pct,homing,ric,split,chain);log_line(line);}
}
/* Stock cleanup is part of the simulation: remove scene and physics
 * together, flag the vector entry, then let native processHits erase it. */
static int sf_cleanup_projectile182(void *mgr,void *physics,unsigned char *state,int id,int magic){
 static const unsigned char magicSig[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x8b,0xfa};
 static const unsigned char arrowSig[]={0xff,0x90,0xc8,0x01,0x00,0x00,0x8b,0x57,0xfc,0x49,0x8b,0x4f,0x18,0xe8,0xd4,0xd8,0x00,0x00,0xc6,0x47,0x50,0x01};
 if(magic){
  if(memcmp(host+0x30cbd0u,magicSig,sizeof(magicSig)))return 0;
  ((void(*)(void*,void*))(host+0x30cbd0u))(mgr,state);
  return 1;
 }
 if(memcmp(host+0x3108fau,arrowSig,sizeof(arrowSig)))return 0;
 void *parent=*(void**)mgr,*node=*(void**)state;
 if(!readable(parent,8)||!readable(node,8))return 0;
 void **vtable=*(void***)parent;
 if(!readable(vtable+0x1c8/8,8))return 0;
 ((unsigned char(*)(void*,void*))vtable[0x1c8/8])(parent,node);
 ((void(*)(void*,int))(host+0x31e1e0u))(physics,id);
 state[0x70]=1;
 return 1;
}
static void sf_projectile_motion182(void *mgr,float duration,int magic){
 if(!(duration>0.f&&duration<=1.f)||!sf_bind_projectile_manager182(mgr))return;
 float *elapsed=&sfMotionTime182[magic];
 *elapsed+=duration;if(*elapsed<.25f)return;
 float step=*elapsed;*elapsed=0.f;
 unsigned count=magic?SF_META_MAX:SF_ARROW_META_MAX;
 unsigned first=0;
 while(first<count&&!(magic?sfBoltMeta[first].used:sfArrowMeta[first].used))first++;
 if(first==count)return;
 void *physics=sfProjectilePhysics182;
 unsigned stride=magic?0x100u:0xb0u;
 unsigned char **vec=(unsigned char**)((char*)mgr+(magic?0x28u:0x40u));
 unsigned char *begin=vec[0],*end=vec[1];
 if(!begin||begin==end){
  if(magic)memset(sfBoltMeta,0,sizeof(sfBoltMeta));else memset(sfArrowMeta,0,sizeof(sfArrowMeta));
  return;
 }
 size_t size=(size_t)((uintptr_t)end-(uintptr_t)begin);
 if(size%stride||size/stride>8192||!readable(begin,size))return;
 /* An ordinary collision is still handled below by the stock impact path.
  * Only a known transformed projectile is eligible for stall retirement. */
 for(unsigned char *state=begin;state<end;state+=stride){
  int id=*(int*)(state+0x1c);
  SfBoltMeta *bolt=magic?sf_meta_find(id):0;
  SfArrowMeta *arrow=magic?0:sf_arrow_meta_find(id);
  SfProjectileMotion182 *track=bolt?&bolt->motion:arrow?&arrow->motion:0;
  if(!track)continue;
  int retire=state[0x70]!=0;
  if(!retire){
   void *proj=((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,id);
   if(!proj)retire=sf_cleanup_projectile182(mgr,physics,state,id,magic);
   else if(readable(proj,0x8b)&&*((unsigned char*)proj+0x8a)){
    float pos[3];
    ((void(*)(void*,float*))(host+SF_PROJECTILE_GETPOS_RVA))(proj,pos);
    retire=sf_projectile_stalled182(track,pos,step)&&sf_cleanup_projectile182(mgr,physics,state,id,magic);
   }
  }
  if(retire){if(bolt)memset(bolt,0,sizeof(*bolt));else memset(arrow,0,sizeof(*arrow));}
 }
 /* Native distance cleanup, death, or an overfull simultaneous hit batch
  * can erase a state before the extension sees it. No stale lookup keys. */
 for(unsigned i=first;i<count;i++){
  SfBoltMeta *bolt=magic?sfBoltMeta+i:0;
  SfArrowMeta *arrow=magic?0:sfArrowMeta+i;
  if(!(bolt?bolt->used:arrow->used))continue;
  int id=bolt?bolt->projectileId:arrow->projectileId;
  if(((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,id))continue;
  if(bolt)memset(bolt,0,sizeof(*bolt));else memset(arrow,0,sizeof(*arrow));
 }
}
static void sf_move_projectile_hook(void *mgr,float duration){
 BTWCombat_ArrowTime91(duration);
 if(!sfMoveProjectileOriginal)return;sf_projectile_motion182(mgr,duration,0);if(!mgr||!sf_any_arrow_homing()){sfMoveProjectileOriginal(mgr,duration);return;}unsigned char *b=*(unsigned char **)((char*)mgr+0x40),*e=*(unsigned char **)((char*)mgr+0x48);void *physics=*(void **)((char*)mgr+0x18);if(!b||!e||e<b||!physics){sfMoveProjectileOriginal(mgr,duration);return;}SfPtr *actors=0,*actorsEnd=0;float center[3]={0,0,0};int need=0,haveCenter=0;
 for(unsigned char *st=b;st+0xb0<=e;st+=0xb0){if(*(unsigned char*)(st+0x70))continue;SfArrowMeta *m=sf_arrow_meta_find(*(int*)(st+0x1c));if(!m||!m->homing)continue;need=1;if(!haveCenter){void *proj=((void *(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,*(int*)(st+0x1c));if(proj&&readable((char*)proj+0x8a,1)&&*(unsigned char*)((char*)proj+0x8a)){((void (*)(void*,float*))(host+SF_PROJECTILE_GETPOS_RVA))(proj,center);haveCenter=1;}}}
 if(need&&haveCenter)sf_collect_actors(center,5000.f,&actors,&actorsEnd,0);
 for(unsigned char *st=b;st+0xb0<=e;st+=0xb0){if(*(unsigned char*)(st+0x70))continue;int pid=*(int*)(st+0x1c);SfArrowMeta *m=sf_arrow_meta_find(pid);if(!m||!m->homing)continue;void *proj=((void *(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,pid);if(!proj||!readable((char*)proj+0x8a,1)||!*(unsigned char*)((char*)proj+0x8a))continue;float pos[3];((void (*)(void*,float*))(host+SF_PROJECTILE_GETPOS_RVA))(proj,pos);float *vel=(float*)(st+0x98),mag=sf_len3(vel);if(mag<.001f)continue;float fwd[3]={vel[0]/mag,vel[1]/mag,vel[2]/mag};SfPtr *caster=(SfPtr*)(st+0x20);
  if(m->targetLocked){int live=0;for(SfPtr *it=actors;it&&it<actorsEnd;it++)if(it->mRef==m->homingTarget.mRef){m->homingTarget=*it;live=1;break;}if(!live){m->targetLocked=0;memset(&m->homingTarget,0,sizeof(m->homingTarget));}}
  if((!m->targetLocked||!m->homingTarget.mRef)&&actors){float best=2400.f*2400.f;SfPtr bestPtr={0};for(SfPtr *it=actors;it<actorsEnd;it++){if(!it->mRef||it->mRef==caster->mRef||it->mRef==m->lastTargetRef||(BTWBoss_Level83(caster)&&BTWBoss_Level83(it)))continue;float tp[3];if(!sf_ptr_position(it,tp))continue;float d[3]={tp[0]-pos[0],tp[1]-pos[1],tp[2]-pos[2]},d2=sf_dot3(d,d);if(d2<64.f*64.f||d2>=best)continue;float n=sf_sqrtf(d2),nd[3]={d[0]/n,d[1]/n,d[2]/n};if(sf_dot3(nd,fwd)<.05f)continue;best=d2;bestPtr=*it;}if(bestPtr.mRef){m->homingTarget=bestPtr;m->targetLocked=1;}}
  if(m->targetLocked&&m->homingTarget.mRef){float tp[3];if(sf_ptr_position(&m->homingTarget,tp)){float desired[3]={tp[0]-pos[0],tp[1]-pos[1],tp[2]-pos[2]};if(sf_norm3(desired)){float t=duration*5.f;if(t>.35f)t=.35f;if(t<.02f)t=.02f;float steer[3]={fwd[0]*(1.f-t)+desired[0]*t,fwd[1]*(1.f-t)+desired[1]*t,fwd[2]*(1.f-t)+desired[2]*t};if(sf_norm3(steer)){vel[0]=steer[0]*mag;vel[1]=steer[1]*mag;vel[2]=steer[2]*mag;}}}else{m->targetLocked=0;memset(&m->homingTarget,0,sizeof(m->homingTarget));}}
 }
 sfMoveProjectileOriginal(mgr,duration);
}

static void sf_recover_projectile_frame185(void){
 /* World::doPhysics starts its new projectile update before processHits.
    Engine::frame catches native exceptions. A previous aborted callback
    must not permanently mute processHits (which moves the rendered nodes). */
 sfHitsDepth=sfMagicDepth=sfProjectileDepth=0;sf22EventRemaining=0;
 DWORD owner=__atomic_load_n(&sf22SweepOwnerThread,__ATOMIC_ACQUIRE);
 if(owner&&owner==GetCurrentThreadId()){
  sf22SweepCaptureNow=0;
  __atomic_store_n(&sf22SweepOwnerThread,0,__ATOMIC_RELEASE);
 }
}
static void sf_move_magic_hook(void *mgr,float duration){
 sf_recover_projectile_frame185();
 if(!sfMoveMagicOriginal)return;sf_projectile_motion182(mgr,duration,1);if(!mgr||!sf_any_homing()){sfMoveMagicOriginal(mgr,duration);return;}unsigned char *b=*(unsigned char **)((char *)mgr+0x28),*e=*(unsigned char **)((char *)mgr+0x30);void *physics=*(void **)((char *)mgr+0x18);if(!b||!e||e<b||!physics){sfMoveMagicOriginal(mgr,duration);return;}
 int needActors=0;float center[3]={0,0,0};int haveCenter=0;for(unsigned char *st=b;st+0x100<=e;st+=0x100){SfBoltMeta *m=sf_meta_find(*(int *)(st+0x1c));if(!m||!m->homing||*(unsigned char *)(st+0x70))continue;needActors=1;if(!haveCenter){void *proj=((void *(*)(void *,int))(host+SF_GET_PROJECTILE_RVA))(physics,*(int *)(st+0x1c));if(proj&&readable((char *)proj+0x8a,1)&&*(unsigned char *)((char *)proj+0x8a)){((void (*)(void *,float *))(host+SF_PROJECTILE_GETPOS_RVA))(proj,center);haveCenter=1;}}}
 SfPtr *actors=0,*actorsEnd=0;if(needActors&&haveCenter)sf_collect_actors(center,5000.f,&actors,&actorsEnd,0);
 for(unsigned char *st=b;st+0x100<=e;st+=0x100){if(*(unsigned char *)(st+0x70))continue;int pid=*(int *)(st+0x1c);SfBoltMeta *m=sf_meta_find(pid);if(!m||!m->homing)continue;void *node=*(void **)st;if(!node||!readable(node,0x128))continue;void *proj=((void *(*)(void *,int))(host+SF_GET_PROJECTILE_RVA))(physics,pid);if(!proj||!readable((char *)proj+0x8a,1)||!*(unsigned char *)((char *)proj+0x8a))continue;float pos[3];((void (*)(void *,float *))(host+SF_PROJECTILE_GETPOS_RVA))(proj,pos);float fwd[3];sf_forward_from_node(node,fwd);SfPtr *caster=(SfPtr *)(st+0x20);
  /* Reacquire from this frame's actor list before dereferencing a cached target. */
  if(m->targetLocked){int live=0;for(SfPtr *it=actors;it&&it<actorsEnd;it++)if(it->mRef==m->homingTarget.mRef){m->homingTarget=*it;live=1;break;}if(!live){m->targetLocked=0;memset(&m->homingTarget,0,sizeof(m->homingTarget));}}
  if((!m->targetLocked||!m->homingTarget.mRef)&&actors){float best=2400.f*2400.f;SfPtr bestPtr={0};for(SfPtr *it=actors;it<actorsEnd;it++){if(!it->mRef||it->mRef==caster->mRef||it->mRef==m->lastTargetRef||(BTWBoss_Level83(caster)&&BTWBoss_Level83(it)))continue;float tp[3];if(!sf_ptr_position(it,tp))continue;float d[3]={tp[0]-pos[0],tp[1]-pos[1],tp[2]-pos[2]},d2=sf_dot3(d,d);if(d2<64.f*64.f||d2>=best)continue;float n=sf_sqrtf(d2);float nd[3]={d[0]/n,d[1]/n,d[2]/n};if(sf_dot3(nd,fwd)<.05f)continue;best=d2;bestPtr=*it;}if(bestPtr.mRef){m->homingTarget=bestPtr;m->targetLocked=1;}}
  if(m->targetLocked&&m->homingTarget.mRef){float tp[3];if(sf_ptr_position(&m->homingTarget,tp)){float desired[3]={tp[0]-pos[0],tp[1]-pos[1],tp[2]-pos[2]};if(sf_norm3(desired)){float t=duration*5.f;if(t>.35f)t=.35f;if(t<.02f)t=.02f;float steer[3]={fwd[0]*(1.f-t)+desired[0]*t,fwd[1]*(1.f-t)+desired[1]*t,fwd[2]*(1.f-t)+desired[2]*t};sf_norm3(steer);sf_set_node_direction(node,steer);}}else{m->targetLocked=0;memset(&m->homingTarget,0,sizeof(m->homingTarget));}}
 }
 sfMoveMagicOriginal(mgr,duration);
}
static void sf_process_hits_hook(void *mgr){
 if(sfHitsDepth)return;if(!sfProcessHitsOriginal)return;if(!mgr||!readable((char*)mgr+0x50,8)){sfProcessHitsOriginal(mgr);return;}void *physics=*(void **)((char*)mgr+0x18);if(!physics){sfProcessHitsOriginal(mgr);return;}sfHitsDepth=1;
 SfArrowHitEvent *ae=sfArrowHitEvents;int aec=0;unsigned char *ab=*(unsigned char **)((char*)mgr+0x40),*aend=*(unsigned char **)((char*)mgr+0x48);
 if(ab&&aend&&aend>=ab){for(unsigned char *st=ab;st+0xb0<=aend&&aec<64;st+=0xb0){if(*(unsigned char*)(st+0x70))continue;int pid=*(int*)(st+0x1c);SfArrowMeta *m=sf_arrow_meta_find(pid);if(!m)continue;void *proj=((void *(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,pid);if(!proj||!readable((char*)proj+0x110,1)||*(unsigned char*)((char*)proj+0x8a))continue;SfArrowHitEvent *ev=&ae[aec++];memset(ev,0,sizeof(*ev));ev->projectileId=pid;ev->meta=*m;ev->caster=*(SfPtr*)(st+0x20);ev->target=*(SfPtr*)((char*)proj+0xa8);((void (*)(void*,float*))(host+SF_PROJECTILE_GETPOS_RVA))(proj,ev->pos);ev->normal[0]=*(float*)((char*)proj+0xf0);ev->normal[1]=*(float*)((char*)proj+0xf4);ev->normal[2]=*(float*)((char*)proj+0xf8);float *v=(float*)(st+0x98);ev->dir[0]=v[0];ev->dir[1]=v[1];ev->dir[2]=v[2];if(!sf_norm3(ev->dir)){ev->dir[0]=0;ev->dir[1]=1;ev->dir[2]=0;}sf_arrow_meta_remove(pid);}}
 SfHitEvent *events=sfHitEvents;int ec=0;unsigned char *b=*(unsigned char **)((char*)mgr+0x28),*e=*(unsigned char **)((char*)mgr+0x30);
 if(b&&e&&e>=b){for(unsigned char *st=b;st+0x100<=e&&ec<64;st+=0x100){if(*(unsigned char *)(st+0x70))continue;int pid=*(int *)(st+0x1c);SfBoltMeta *m=sf_meta_find(pid);if(!m)continue;void *proj=((void *(*)(void *,int))(host+SF_GET_PROJECTILE_RVA))(physics,pid);if(!proj||!readable((char *)proj+0x110,1)||*(unsigned char *)((char *)proj+0x8a))continue;SfHitEvent *ev=&events[ec++];memset(ev,0,sizeof(*ev));ev->projectileId=pid;ev->meta=*m;ev->caster=*(SfPtr *)(st+0x20);ev->target=*(SfPtr *)((char *)proj+0xa8);((void (*)(void *,float *))(host+SF_PROJECTILE_GETPOS_RVA))(proj,ev->pos);ev->normal[0]=*(float *)((char *)proj+0xf0);ev->normal[1]=*(float *)((char *)proj+0xf4);ev->normal[2]=*(float *)((char *)proj+0xf8);if(ev->meta.instantShock)for(int k=0;k<3;k++)ev->normal[k]=(float)*(double*)((char*)proj+0xf0+k*8);void *node=*(void **)st;if(node&&readable(node,0x128))sf_forward_from_node(node,ev->dir);else{ev->dir[1]=1.f;}const char *sid=sf_native_string_data((NativeString *)(st+0x78));sf_copy_text(ev->spell,sizeof(ev->spell),sid?sid:"");sf_meta_remove(pid);}}
 int arrowBudget=24;for(int i=0;i<aec;i++){SfArrowHitEvent *ev=&ae[i];if(!ev->caster.mRef)continue;if(ev->meta.authority&&ev->target.mRef&&ev->meta.secondary[0])sf_secondary_inflict(ev->meta.secondary,&ev->caster,&ev->target,ev->pos);
  if((ev->meta.authority||BTWBoss_Level83(&ev->caster))&&ev->target.mRef&&ev->meta.chain>0&&ev->meta.split==0&&ev->meta.generation<6&&arrowBudget>0){SfPtr next={0};if(sf_pick_target(ev->pos,0,&ev->caster,ev->target.mRef,1400.f,&next)){float tp[3];if(sf_ptr_position(&next,tp)){float d[3]={tp[0]-ev->pos[0],tp[1]-ev->pos[1],tp[2]-ev->pos[2]};if(sf_norm3(d)){float st[3]={ev->pos[0]+d[0]*40.f,ev->pos[1]+d[1]*40.f,ev->pos[2]+d[2]*40.f};if(sf_spawn_arrow_from_point(mgr,&ev->caster,st,d,&ev->meta,ev->meta.ricochet,0,ev->meta.chain-1,ev->target.mRef))arrowBudget--;}}}}
  if((ev->meta.authority||BTWBoss_Level83(&ev->caster))&&ev->meta.split>0&&(ev->target.mRef||ev->meta.ricochet==0)&&ev->meta.generation<4&&arrowBudget>0){int children=ev->meta.split+1;for(int k=0;k<children&&arrowBudget>0;k++){float c=1.f,sn=0.f;if(children==2){c=.978148f;sn=k==0?-.207912f:.207912f;}else if(children==3){if(k==0){c=.961262f;sn=-.275637f;}else if(k==2){c=.961262f;sn=.275637f;}}else{if(k==0){c=.913545f;sn=-.406737f;}else if(k==1){c=.990268f;sn=-.139173f;}else if(k==2){c=.990268f;sn=.139173f;}else{c=.913545f;sn=.406737f;}}float d[3];sf_rotate_xy(ev->dir,c,sn,d);float st[3]={ev->pos[0]+d[0]*36.f,ev->pos[1]+d[1]*36.f,ev->pos[2]+d[2]*36.f};if(sf_spawn_arrow_from_point(mgr,&ev->caster,st,d,&ev->meta,ev->meta.ricochet,0,ev->meta.chain,ev->target.mRef))arrowBudget--;}}
  if((ev->meta.authority||BTWBoss_Level83(&ev->caster))&&!ev->target.mRef&&ev->meta.ricochet>0&&ev->meta.generation<6&&arrowBudget>0){float n[3]={ev->normal[0],ev->normal[1],ev->normal[2]};if(sf_norm3(n)){float dp=sf_dot3(ev->dir,n),d[3]={ev->dir[0]-2.f*dp*n[0],ev->dir[1]-2.f*dp*n[1],ev->dir[2]-2.f*dp*n[2]};if(sf_norm3(d)){float st[3]={ev->pos[0]+d[0]*42.f,ev->pos[1]+d[1]*42.f,ev->pos[2]+d[2]*42.f};if(sf_spawn_arrow_from_point(mgr,&ev->caster,st,d,&ev->meta,ev->meta.ricochet-1,ev->meta.split,ev->meta.chain,0))arrowBudget--;}}}
 }
 sf22EventRemaining=64-ec;int budget=24;for(int i=0;i<ec;i++){SfHitEvent *ev=&events[i];if(!ev->spell[0]||!ev->caster.mRef)continue;if(ev->meta.instantShock&&ev->target.mRef)sf22_visit(ev->meta.visited,&ev->meta.visitedCount,ev->target.mRef);if(ev->meta.authority&&ev->target.mRef&&ev->meta.secondary[0])sf_secondary_inflict(ev->meta.secondary,&ev->caster,&ev->target,ev->pos);
  if((ev->meta.authority||BTWBoss_Level83(&ev->caster))&&ev->target.mRef&&(!ev->meta.instantShock||sf_lightning_actor_stats(&ev->target))&&ev->meta.chain>0&&ev->meta.split==0&&ev->meta.generation<6&&budget>0){SfPtr next={0};if((ev->meta.instantShock?sf_pick_lightning_target(ev->pos,&ev->caster,&ev->meta,&next):sf_pick_target(ev->pos,0,&ev->caster,ev->target.mRef,1400.f,&next))){float tp[3];if((ev->meta.instantShock?sf_lightning_target_position(&next,tp):sf_ptr_position(&next,tp))){float d[3]={tp[0]-ev->pos[0],tp[1]-ev->pos[1],tp[2]-ev->pos[2]};if(sf_norm3(d)){float gap=ev->meta.instantShock?2.f:40.f;float st[3]={ev->pos[0]+d[0]*gap,ev->pos[1]+d[1]*gap,ev->pos[2]+d[2]*gap};if(sf_spawn_magic_from_point(mgr,ev->spell,&ev->caster,st,d,ev->meta.speed,&ev->meta,ev->meta.ricochet,0,ev->meta.chain-1,ev->target.mRef))budget--;}}}}
  if((ev->meta.authority||BTWBoss_Level83(&ev->caster))&&ev->meta.split>0&&(ev->target.mRef||ev->meta.ricochet==0)&&ev->meta.generation<4&&budget>0){int children=ev->meta.split+1;for(int k=0;k<children&&budget>0;k++){float c=1.f,sn=0.f;if(children==2){c=.978148f;sn=k==0?-.207912f:.207912f;}else if(children==3){if(k==0){c=.961262f;sn=-.275637f;}else if(k==2){c=.961262f;sn=.275637f;}}else{if(k==0){c=.913545f;sn=-.406737f;}else if(k==1){c=.990268f;sn=-.139173f;}else if(k==2){c=.990268f;sn=.139173f;}else{c=.913545f;sn=.406737f;}}float d[3];sf_rotate_xy(ev->dir,c,sn,d);float st[3]={ev->pos[0]+d[0]*36.f,ev->pos[1]+d[1]*36.f,ev->pos[2]+d[2]*36.f};if(sf_spawn_magic_from_point(mgr,ev->spell,&ev->caster,st,d,ev->meta.speed,&ev->meta,ev->meta.ricochet,0,ev->meta.chain,ev->target.mRef))budget--;}}
  if((ev->meta.authority||BTWBoss_Level83(&ev->caster))&&!ev->target.mRef&&ev->meta.ricochet>0&&ev->meta.generation<6&&budget>0){float n[3]={ev->normal[0],ev->normal[1],ev->normal[2]};if(sf_norm3(n)){float dp=sf_dot3(ev->dir,n),d[3]={ev->dir[0]-2.f*dp*n[0],ev->dir[1]-2.f*dp*n[1],ev->dir[2]-2.f*dp*n[2]};if(sf_norm3(d)){float st[3]={ev->pos[0]+d[0]*42.f,ev->pos[1]+d[1]*42.f,ev->pos[2]+d[2]*42.f};if(sf_spawn_magic_from_point(mgr,ev->spell,&ev->caster,st,d,ev->meta.speed,&ev->meta,ev->meta.ricochet-1,ev->meta.split,ev->meta.chain,0))budget--;}}}
  if(ev->meta.instantShock)sf_lightning_capture(mgr,events,&ec);
 }
 sfProcessHitsOriginal(mgr);sfHitsDepth=0;sf22EventRemaining=0;
}


static int sf_spellforge_class_supported(int zeroBased){return zeroBased==1||zeroBased==6||zeroBased==7;}
static const char *sf_spellforge_skill_name(int zeroBased){return zeroBased==1?"Spellforge":zeroBased==6?"Spellforge стрелка":zeroBased==7?"Spellforge убийцы":"";}
static int sf_mana_percent(int count){
 if(count<1)count=1;if(count>SF_MAX_BOLTS)count=SF_MAX_BOLTS;int extra=(count-1)*50;
 if(currentClass==2){
  extra+=levels[1][0]*10; /* spread */
  extra+=levels[1][1]*10; /* cast speed */
  extra+=sfRicochet*20+sfSplit*25+sfChain*25;
  if(sfDropTop)extra+=20;if(sfHoming)extra+=20;
  extra+=levels[1][7]*10; /* projectile speed */
  if(sfSecondarySpell[0])extra+=50;
  int save=levels[1][9];if(save<0)save=0;if(save>10)save=10;
  for(int i=0;i<save;i++)extra=(extra*70+99)/100; /* -30% of remaining surcharge per level */
 }else if(currentClass==9){
  extra+=levels[8][11]*10; /* alchemist cast speed */
  if(sfHoming)extra+=20; /* alchemist homing at rank V */
 }
 if(extra<0)extra=0;return 100+extra;
}

/* Mana-only scaling is applied around World::startSpellCast.  The ESM spell cost is restored
   before CastSpell::cast runs, so fatigue keeps vanilla/base cost while magicka check and
   deduction use 100% + 50% for every additional projectile. */
static unsigned char sf_startspell_hook(void *world,const void *actor){
 int boss84=BTWBoss_StartSpell84(actor);if(boss84>=0)return(unsigned char)boss84;
 if(!sfStartSpellCastOriginal)return 0;if(sfManaDepth)return sfStartSpellCastOriginal(world,actor);void *localCast=((void *(*)(const void *))(host+0x40fb20))(actor),*localPlayer=sf_local_player();int isSf=localCast&&localPlayer&&localCast==(char *)localPlayer+SF_LOCAL_CAST_OFFSET&&sf_magic_class_local()&&sfServerReady&&sfEnabled&&sfSelectedSpell[0];int count=sfProjectiles;if(count<1)count=1;if(count>sfMaxProjectiles)count=sfMaxProjectiles;if(count>SF_MAX_BOLTS)count=SF_MAX_BOLTS;unsigned char ok=0;
 if(!isSf){ok=sfStartSpellCastOriginal(world,actor);}else{NativeString key=borrowed(sfSelectedSpell);void *spell=((void *(*)(void *,const NativeString *))(host+0x2dc130))((char *)world+0x768,&key);if(!spell||!readable(spell,0x30)||*(int *)spell!=0){ok=sfStartSpellCastOriginal(world,actor);}else{const char *id=sf_native_string_data((NativeString *)((char *)spell+0x10));MEMORY_BASIC_INFORMATION mi;if(!id||_stricmp(id,sfSelectedSpell)||!VirtualQuery((char *)spell+4,&mi,sizeof(mi))||mi.State!=MEM_COMMIT||(mi.Protect&(PAGE_NOACCESS|PAGE_GUARD|PAGE_READONLY))){ok=sfStartSpellCastOriginal(world,actor);}else{int *cost=(int *)((char *)spell+4),base=*cost;if(base<=0){ok=sfStartSpellCastOriginal(world,actor);}else{int manaPct=sf_mana_percent(count);long long num=(long long)base*(long long)manaPct;int scaled=(int)((num+99)/100);if(scaled<base)scaled=base;*cost=scaled;sfManaDepth++;ok=sfStartSpellCastOriginal(world,actor);sfManaDepth--;*cost=base;if(sfVerboseRuntimeLog){char line[256];_snprintf(line,sizeof(line),"SPELLFORGE MANA: spell=%s projectiles=%d base=%d charged=%d multiplier=%d%% result=%d",id,count,base,scaled,sf_mana_percent(count),(int)ok);log_line(line);}}}}}
 if(ok&&isSf){
  sfCastStartConfigSent=0;int speed=sfSpeed;if(!sf_speed_valid((unsigned)speed))speed=100;int spread=sfSpread;if(spread<0)spread=0;if(spread>SF_SPREAD_MAX)spread=SF_SPREAD_MAX;
  if(sfNetReplication&&localPlayer&&localCast){unsigned packed=sf_net_pack_adv(count,speed,sfHoming,sfRicochet,sfSplit,sfChain,sfCastSpeed);sfCastStartConfigSent=sf_send_config_packet(localPlayer,(SfCastLayout*)localCast,spread,sfSecondarySpell,packed);if(sfVerboseRuntimeLog){char line[224];_snprintf(line,sizeof(line),"SPELLFORGE NET TX RC8 CONFIG@START: sent=%d count=%d spread=%d speed=%d castspeed=%d",sfCastStartConfigSent,count,spread,speed,sfCastSpeed);log_line(line);}}
  if(sfCastSpeed>100){sfExpectSpellcastAnim=1;sfExpectSpellcastUntil=GetTickCount64()+1500;}
 }else if(isSf)sfCastStartConfigSent=0;return ok;
}
/* Combat owns weapon tempo when its chained observer is active (including
 * async hand phases). Spellforge applies the fallback only by itself. */
unsigned int BTWCombat_GetStatusFlags(void);
int BTWSkills_MeleeTempoNode(int classId){
 return classId>=1&&classId<=CLASS_COUNT?meleeTempoNodes[classId-1]:0;
}
static void sf_animplay_hook(void *anim,const NativeString *group,const void *priority,int blendMask,unsigned char autodisable,float speedmult,const NativeString *start,const NativeString *stop,float startpoint,size_t loops,unsigned char loopfallback){
 if(!sfAnimPlayOriginal)return;
 /* H30 dispatch enters through this patched address. Consume its context
    before any ordinary cast-speed or pose observer can rewrite the event. */
 if(btw_cast_hand_direct_override(anim,group,priority,blendMask,autodisable,speedmult,start,stop,startpoint,loops,loopfallback))return;
 sf_consume_try_dispatch(anim);ULONGLONG now=GetTickCount64();const char *g=sf_native_string_data(group);
 int local=sf_anim_is_local_player(anim);
 if(sfExpectSpellcastAnim&&now>sfExpectSpellcastUntil)sfExpectSpellcastAnim=0;
 if(g&&!strcmp(g,"spellcast")){
  if(local&&sfExpectSpellcastAnim){speedmult*=((float)sfCastSpeed/100.f);sfExpectSpellcastAnim=0;}
  if(!local&&anim&&readable((char*)anim+0xe0u,sizeof(SfPtr))){
   SfRemoteConfig*c=sf_remote_cfg_get((char*)anim+0xe0u);
   if(c&&now-c->stamp<=3000u&&c->castSpeed125>100){speedmult*=((float)c->castSpeed125/100.f);c->castSpeed125=0;}
  }
 }
 if(g&&local){int lvl=0,match=0;
  if(!(BTWCombat_GetStatusFlags()&0x20u)){
   int meleeNode=BTWSkills_MeleeTempoNode(currentClass);
   if(meleeNode){
    const char *key=sf_native_string_data(start);
    lvl=levels[currentClass-1][meleeNode-1];
    match=key&&(strstr(key,"chop ")==key||strstr(key,"slash ")==key||strstr(key,"thrust ")==key);
   }
   else if(currentClass==7){lvl=levels[6][1];match=strstr(g,"shoot")!=0||strstr(g,"bow")!=0||strstr(g,"crossbow")!=0;}
   else if(currentClass==8){lvl=levels[7][1];match=strstr(g,"attack")!=0||strstr(g,"shoot")!=0;}
   if(match&&lvl>0){if(lvl>10)lvl=10;speedmult*=((float)(100+8*lvl)/100.f);}
  }
  /* Animation affects only the learned movement speed. Visibility is driven
     independently by CreatureStats::getStance, never by another actor's clip. */
  if(currentClass==8){
   int sl=levels[7][13];if(sl>10)sl=10;
   if(sl>0&&sf_sneak_motion_group(g))speedmult*=((float)(100+5*sl)/100.f);
  }
 }
 if(boss_anim83(anim,group,priority,blendMask,autodisable,speedmult,start,stop,startpoint,loops,loopfallback))return;
 sfAnimPlayOriginal(anim,group,priority,blendMask,autodisable,speedmult,start,stop,startpoint,loops,loopfallback);
}

static int sf_install_mana_hook(void){
 unsigned char *target=host+SF_START_SPELL_CAST_RVA;static const unsigned char prologue[16]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE MANA REFUSED: World::startSpellCast prologue mismatch.");return 0;}void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr){log_line("SPELLFORGE MANA REFUSED: trampoline allocation failed.");return 0;}memcpy(&sfStartSpellCastOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void *)&sf_startspell_hook)){log_line("SPELLFORGE MANA REFUSED: startSpellCast patch failed.");return 0;}sfManaHookReady=1;log_line("PROJECTILE MANA READY: all learned projectile modifiers add surcharge; node 10 reduces only the surcharge by 30% per level.");return 1;
}

static int sf_install_anim_hook(void){
 unsigned char *target=host+SF_ANIM_PLAY_RVA;static const unsigned char prologue[18]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xd8};if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE CAST SPEED REFUSED: Animation::play prologue mismatch.");return 0;}void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr)return 0;memcpy(&sfAnimPlayOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void *)&sf_animplay_hook))return 0;sfAnimHookReady=1;log_line("COMBAT SPEED READY: spellcast and class attack animation multipliers enabled.");return 1;
}
static int sf_install_magic_hook(void){
 unsigned char *target=host+SF_MAGIC_BOLT_RVA;static const unsigned char prologue[15]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE RUNTIME REFUSED: launchMagicBolt prologue mismatch.");return 0;}
 void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr){log_line("SPELLFORGE RUNTIME REFUSED: trampoline allocation failed.");return 0;}memcpy(&sfMagicOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void *)&sf_magicbolt_hook)){log_line("SPELLFORGE RUNTIME REFUSED: launchMagicBolt patch failed.");return 0;}sfMagicHookReady=1;log_line("SPELLFORGE RUNTIME READY: ProjectileManager::launchMagicBolt hooked; projectiles/spread/speed are live.");return 1;
}
static int sf_install_projectile_hook(void){
 unsigned char *target=host+SF_LAUNCH_PROJECTILE_RVA;static const unsigned char prologue[15]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE ARCHER REFUSED: ProjectileManager::launchProjectile prologue mismatch.");return 0;}void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr){log_line("SPELLFORGE ARCHER REFUSED: launchProjectile trampoline allocation failed.");return 0;}memcpy(&sfLaunchProjectileOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void*)&sf_launchprojectile_hook)){log_line("SPELLFORGE ARCHER REFUSED: launchProjectile patch failed.");return 0;}sfProjectileHookReady=1;log_line("SPELLFORGE ARCHER READY: arrows/bolts use physical Spellforge runtime; thrown weapons excluded.");return 1;
}
static int sf_install_move_projectile_hook(void){
 unsigned char *target=host+SF_MOVE_PROJECTILE_RVA;static const unsigned char prologue[18]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE ARCHER HOMING REFUSED: moveProjectiles prologue mismatch.");return 0;}void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr)return 0;memcpy(&sfMoveProjectileOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void*)&sf_move_projectile_hook))return 0;sfMoveProjectileHookReady=1;log_line("SPELLFORGE ARCHER HOMING READY: physical projectile velocity steering enabled.");return 1;
}
static int sf_install_processcast_hook(void){
 unsigned char *target=host+SF_PROCESS_CAST_RVA;static const unsigned char prologue[16]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE NET REFUSED: MechanicsHelper::processCast prologue mismatch.");return 0;}
 void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr){log_line("SPELLFORGE NET REFUSED: processCast trampoline allocation failed.");return 0;}memcpy(&sfProcessCastOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void *)&sf_processcast_hook)){log_line("SPELLFORGE NET REFUSED: processCast patch failed.");return 0;}sfProcessHookReady=1;log_line("SPELLFORGE NET READY: SFC7 config-at-cast-start + one SFP7 release event; SFX7 reserved for dynamic children.");return 1;
}
static int sf_install_move_hook(void){
 unsigned char *target=host+SF_MOVE_MAGIC_RVA;static const unsigned char prologue[14]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55};if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE HOMING REFUSED: moveMagicBolts prologue mismatch.");return 0;}void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr)return 0;memcpy(&sfMoveMagicOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void *)&sf_move_magic_hook))return 0;sfMoveHookReady=1;log_line("SPELLFORGE HOMING READY: moveMagicBolts steering hook enabled.");return 1;
}
static int sf_install_hits_hook(void){
 unsigned char *target=host+SF_PROCESS_HITS_RVA;static const unsigned char prologue[15]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48,0x89,0x78,0x20};if(!readable(target,sizeof(prologue))||memcmp(target,prologue,sizeof(prologue))){log_line("SPELLFORGE HIT RUNTIME REFUSED: processHits prologue mismatch.");return 0;}void *tr=sf_make_trampoline(target,sizeof(prologue));if(!tr)return 0;memcpy(&sfProcessHitsOriginal,&tr,sizeof(tr));if(!sf_patch_jump(target,sizeof(prologue),(void *)&sf_process_hits_hook))return 0;sfHitsHookReady=1;log_line("SPELLFORGE HIT RUNTIME READY: ricochet/split/chain/secondary-effect hook enabled.");return 1;
}

enum {PEND_NONE=0,PEND_LEARN=1,PEND_MASTERY=2,PEND_COMMON=3,PEND_QUOTE=4,PEND_BUY=5,PEND_SYNC=6,PEND_RESET=7,PEND_POINT=8};
static int action_kind(const char *action){if(!strcmp(action,"activate"))return PEND_SYNC;if(!strcmp(action,"learn"))return PEND_LEARN;if(!strcmp(action,"mastery"))return PEND_MASTERY;if(!strcmp(action,"common"))return PEND_COMMON;if(!strcmp(action,"quote"))return PEND_QUOTE;if(!strcmp(action,"buy"))return PEND_BUY;if(!strcmp(action,"sync"))return PEND_SYNC;if(!strcmp(action,"reset"))return PEND_RESET;if(!strcmp(action,"point"))return PEND_POINT;return PEND_NONE;}
static void request(const char *action,int a,int b){if(waiting&&GetTickCount64()-lastRequest<8000)return;if(nonce>=2000000000)nonce=1;else ++nonce;char command[160],line[220];_snprintf(command,sizeof(command),"/btwskills %s %d %d %d",action,nonce,a,b);_snprintf(line,sizeof(line),"UI request: %s nonce=%d a=%d b=%d",action,nonce,a,b);log_line(line);if(send_command(command)){waiting=nonce;pendingAction=action_kind(action);if(pendingAction==PEND_LEARN||pendingAction==PEND_MASTERY||pendingAction==PEND_COMMON)learnNonce=nonce;lastRequest=GetTickCount64();if(widget_callable(statusText))caption(statusText,"Ожидание ответа сервера…");}else{log_line("ERROR: native command send failed");if(widget_callable(statusText))caption(statusText,"Нет соединения с сервером");}}

static int costs_enough(const int cost[RESOURCE_COUNT]){for(int i=0;i<RESOURCE_COUNT;i++)if(resources[i]<cost[i])return 0;return 1;}
static void append_costs(char *buf,size_t cap,const int cost[RESOURCE_COUNT]){for(int i=0;i<RESOURCE_COUNT;i++){size_t n=strlen(buf);if(n+32>=cap)break;_snprintf(buf+n,cap-n,"\n%s: %d / %d",resourceNames[i],cost[i],resources[i]);}}
static void mastery_spell_id(int c,int level,char *out,size_t cap){if(c<0||c>=CLASS_COUNT||level<1||level>10){out[0]=0;return;}if(level==1&&!masteryRomanAtOne[c])_snprintf(out,cap,"%s",masteryStems[c]);else _snprintf(out,cap,"%s_%s",masteryStems[c],roman[level-1]);}
static void common_spell_id(int k,int level,char *out,size_t cap){if(k==0)_snprintf(out,cap,"trade_tier_%d",level);else if(k==1)_snprintf(out,cap,"O_house_%s",roman[level-1]);else if(k==2)_snprintf(out,cap,"O_houseSize_I");else out[0]=0;}

static void restore_ability_window(void){
 /* Embedded Spellforge panel closes whenever the Skills UI is invalidated. */
 sfActive=0;sfTabActive=0;if(sfPane&&widget_alive(sfPane))widget_visible(sfPane,0);if(sfTabButton&&widget_alive(sfTabButton))widget_visible(sfTabButton,0);
}

static void invalidate_gui_refs(void){
#ifdef BTW_CORE_PRIVATE
 sfAdrenaline44=0;sfAdrenalineValue44=-2;
#endif
 signPoll136=0;memset(&liveSign136,0,sizeof(liveSign136));signId[0]=signDesc[0]=0;signKind136=0;
 signScannedSpells194=0;
 sf_disable_stealth();
 restore_ability_window();
 if(widget_alive(pane))widget_visible(pane,0);
 descCache164[0]=0;
 pane=pointsText=descriptionPanel=description=statusText=pointButton=pointIcon=backButton=backIcon=resetButton=0;
 treePanel110=commonPanel110=classTitle110=commonTitle110=detailTitle110=masteryName110=0;
 captionCount110=0;
 sfPane=sfTitle=sfBasicPage=sfAdvancedPage=sfChooserPage=sfSpellLabel=sfSpellValue=sfLearnedText=sfPrimaryChanceBar=sfSecondaryChanceBar=sfStatus=sfProjLabel=sfSpreadLabel=sfSpeedLabel=sfSizeLabel=sfBack=0;sfProjMinus=sfProjPlus=sfProjValue=sfSpreadMinus=sfSpreadPlus=sfSpreadValue=0;sfSpeedMinus=sfSpeedPlus=sfSpeedValue=sfSizeMinus=sfSizePlus=sfSizeValue=sfReset=sfTabButton=sfTabIcon=sfPageButton=0;sfHomingButton=sfRicLabel=sfRicMinus=sfRicPlus=sfRicValue=sfSplitLabel=sfSplitMinus=sfSplitPlus=sfSplitValue=sfChainLabel=sfChainMinus=sfChainPlus=sfChainValue=sfCastLabel=sfCastMinus=sfCastPlus=sfCastValue=sfDropButton=0;for(int _i=0;_i<6;_i++)sfSpellChoice[_i]=0;sfSpellPrev=sfSpellNext=sfSpellBack=0;sfNativeBar=0;sfHandRightChanceBar=sfHandLeftChanceBar=0;sfTabActive=sfTabPressed=0;sfBaseSelected=-1;memset(&sfTabRect,0,sizeof(sfTabRect));memset(&sfNativeBarRect,0,sizeof(sfNativeBarRect));
 sfHandsPage=sfHandRightButton=sfHandLeftButton=sfHandRightClear=sfHandLeftClear=sfHandClose=sfHandHint=0;
 sfHandEnabled=sfHandToken=sfHandProtocol=sfHandPage=sfHandCount=sfHandTarget=0;sfHandPages=1;
 sfHandRight[0]=sfHandLeft[0]=sfHandRightName[0]=sfHandLeftName[0]=0;memset(sfHandIds,0,sizeof(sfHandIds));memset(sfHandNames,0,sizeof(sfHandNames));
 masteryNode=masteryFrame=masteryMaxFrame=masteryImage=masteryBadge=masteryText=0;
 memset(classButton,0,sizeof(classButton));memset(node,0,sizeof(node));memset(nodeFrame,0,sizeof(nodeFrame));memset(nodeIcon,0,sizeof(nodeIcon));memset(nodeBadge,0,sizeof(nodeBadge));memset(nodeText,0,sizeof(nodeText));
 memset(commonNode,0,sizeof(commonNode));memset(commonFrame,0,sizeof(commonFrame));memset(commonIcon,0,sizeof(commonIcon));memset(commonBadge,0,sizeof(commonBadge));memset(commonText,0,sizeof(commonText));memset(lines,0,sizeof(lines));memset(auraRunes,0,sizeof(auraRunes));memset(auraSlots,0,sizeof(auraSlots));
 pressedWidget=0;pressedKind=pressedValue=0;lineCount=0;iconClass=masteryClass=-1;pointTextureState=-1;for(int i=0;i<SKILL_COUNT;i++)frameState[i]=-1;for(int i=0;i<COMMON_COUNT;i++)commonFrameState[i]=-1;
 learnNonce=lastPlayedNonce=0;active=skillsPressed162=0;selectedNode=-1;selectedCommon=-1;selectedMastery=0;lastHoverKind=-1;lastHoverValue=-999;lastSelected=-1;serverReady=0;waiting=0;ack=0;quoteToken=0;pointPending=0;pendingAction=0;resetArmUntil=0;lastDraw=lastStatePoll=lastAuraDraw=lastSync=lastRequest=0;
 sfServerReady=0;sfProtocol=0;sfEnabled=0;sfProjectiles=sfMaxProjectiles=1;sfSpread=0;sfSpeed=sfSize=100;sfLearned=sfRevision=sfSerial=sfStatusCode=0;sfHoming=sfRicochet=sfSplit=sfChain=sfDropTop=0;sfCastSpeed=100;sfSpellPage=0;sfSpellPages=1;sfSpellCount=0;sfPage=0;sfSecondarySpell[0]=sfPrimaryName[0]=sfSecondaryName[0]=0;for(int _i=0;_i<6;_i++){sfSpellChoices[_i][0]=0;sfSpellChoiceIds[_i][0]=0;}sfTargetCount=0;sfServerSpellPage=0;sfServerSpellPages=1;sfChooserScanning=0;sfScanNextPage=0;sfWaiting=0;sfPendingProjectiles=sfPendingSpread=sfPendingSpeed=-1;sfLastPoll=sfLastRequest=0;sfSelectedSpell[0]=0;sfNativeRight[0]=0;sfPressedWidget=0;sfPressedKind=0;sfGuiCreateState=0;
 sfStealthState=0;sfStealthSequence=0;sfStealthServerState=-1;sfStealthServerRevision=-1;sfStealthServerKnown=0;sfStealthFxState=0;
}

static void poll_state(void){
 if(GetTickCount64()-lastStatePoll<200)return;lastStatePoll=GetTickCount64();
 int protocol=0,n=0,status=0,rev=0;if(!global("btw_sk_protocol",&protocol)||protocol!=6||!global("btw_sk_nonce",&n)||!global("btw_sk_status",&status)||!global("btw_sk_revision",&rev))return;
 if(waiting&&n!=waiting)return;
 int newSignRevision133=0,newTradePay135=0;global("btw_sk_signrev",&newSignRevision133);global("btw_sk_tradepay",&newTradePay135);
 int signChanged136=newSignRevision133!=signRevision133;
 if(serverReady&&n==ack&&rev==revision&&status==stateStatus&&newSignRevision133==signRevision133&&newTradePay135==tradePay135)return;
 int uiVersion=0;if(!global("btw_sk_ui",&uiVersion)||uiVersion!=11){if(widget_callable(statusText))caption(statusText,"Нужен серверный Lua из комплекта RC12.82.");return;}
 int newPoints=0,newPurch=0,newClasses=0,newCurrent=0;if(!global("btw_sk_points",&newPoints)||!global("btw_sk_purchases",&newPurch)||!global("btw_sk_classes",&newClasses)||!global("btw_sk_current",&newCurrent))return;
 if(newPoints<0||newPurch<0||newClasses<0||newClasses>1023||newCurrent<0||newCurrent>9||status<0||status>28)return;
 int newMasks[CLASS_COUNT]={0},newMastery[CLASS_COUNT]={0},newActive[CLASS_COUNT]={0},newLevels[CLASS_COUNT][SKILL_COUNT];
 for(int c=0;c<CLASS_COUNT;c++){
  /* Build the learned mask from exact small per-node levels: no dependence
     on a 31-bit aggregate being carried by a TES3 global without rounding. */
  if(!global_key("btw_sk_m%d",c+1,-1,&newMastery[c])||newMastery[c]<0||newMastery[c]>10)return;
  int activeHigh=0;
  if(!global_key("btw_sk_a%d",c+1,-1,&newActive[c])||newActive[c]<0||newActive[c]>16777215||
     !global_key("btw_sk_ah%d",c+1,-1,&activeHigh)||activeHigh<0||activeHigh>127)return;
  newActive[c]|=activeHigh<<24;
  for(int j=0;j<SKILL_COUNT;j++){if(!global_key("btw_sk_l%d_%d",c+1,j+1,&newLevels[c][j])||newLevels[c][j]<0||newLevels[c][j]>999)return;if(newLevels[c][j]>0)newMasks[c]|=1<<j;}
 }
 int newRes[RESOURCE_COUNT],newPointCost[RESOURCE_COUNT],newReset[RESOURCE_COUNT];
 for(int i=0;i<RESOURCE_COUNT;i++){if(!global_key("btw_sk_r%d",i+1,-1,&newRes[i])||!global_key("btw_sk_pk%d",i+1,-1,&newPointCost[i])||!global_key("btw_sk_rr%d",i+1,-1,&newReset[i]))return;}
 for(int c=0;c<CLASS_COUNT;c++)for(int i=0;i<RESOURCE_COUNT;i++)if(!global_key("btw_sk_mk%d_%d",c+1,i+1,&masteryCost[c][i]))return;
 for(int j=0;j<SKILL_COUNT;j++)for(int i=0;i<RESOURCE_COUNT;i++)if(!global_key("btw_sk_sk%d_%d",j+1,i+1,&skillCost[j][i]))return;
 int newCommon[COMMON_COUNT]={0};for(int k=0;k<COMMON_COUNT;k++){if(!global_key("btw_sk_g%d",k+1,-1,&newCommon[k]))return;for(int i=0;i<RESOURCE_COUNT;i++)if(!global_key("btw_sk_gk%d_%d",k+1,i+1,&commonCost[k][i]))return;}
 int q=0,qp=0;global("btw_sk_quote",&q);global("btw_sk_quoteprice",&qp);
 tradePay135=newTradePay135;signRevision133=newSignRevision133;signKind136=0;global("btw_sk_signkind",&signKind136);read_packed_text("si",signId,sizeof(signId),72);read_packed_text("sd",signDesc,sizeof(signDesc),180);
 int wasReady=serverReady,matched=waiting&&n==waiting,matchedAction=matched?pendingAction:PEND_NONE,oldStatus=stateStatus,oldRevision=revision;
 points=newPoints;purchases=newPurch;classesMask=newClasses;currentClass=newCurrent;stateStatus=status;revision=rev;quoteToken=q;quotePrice=qp;
 memcpy(masks,newMasks,sizeof(masks));memcpy(masteryLevels,newMastery,sizeof(masteryLevels));memcpy(activeMasks,newActive,sizeof(activeMasks));memcpy(levels,newLevels,sizeof(levels));memcpy(resources,newRes,sizeof(resources));memcpy(pointCost,newPointCost,sizeof(pointCost));memcpy(resetCost,newReset,sizeof(resetCost));memcpy(commonLevels,newCommon,sizeof(commonLevels));
 serverReady=1;if(!wasReady&&currentClass>0)selectedClass=currentClass-1;if(selectedClass<0||selectedClass>=CLASS_COUNT)selectedClass=currentClass>0?currentClass-1:0;
 if(matched){waiting=0;pendingAction=PEND_NONE;}
 if(n!=ack||oldStatus!=stateStatus||oldRevision!=revision){ack=n;const char *statusTextValue=(stateStatus==25&&selectedCommon==0)?"Недостаточно Дрейков для Дара торговли.":(stateStatus>=0&&stateStatus<29)?statusNames[stateStatus]:"Ответ сервера получен.";if(widget_callable(statusText))caption(statusText,statusTextValue);char line[200];_snprintf(line,sizeof(line),"State nonce=%d status=%d class=%d points=%d rev=%d",n,stateStatus,currentClass,points,revision);log_line(line);
  if((stateStatus==13||stateStatus==18||stateStatus==20)&&n==learnNonce&&n!=lastPlayedNonce){lastPlayedNonce=n;play_learn();}
  else if(stateStatus==10||stateStatus==11||stateStatus==12||stateStatus==14||stateStatus==16||stateStatus==17||stateStatus==19||stateStatus==21||stateStatus==22||stateStatus==23||stateStatus==24||stateStatus==25||stateStatus==26)play_deny();
 }
 if(pointPending&&matched&&matchedAction==PEND_QUOTE){if(stateStatus==1&&quoteToken>0){int token=quoteToken;pointPending=0;request("buy",token,0);}else pointPending=0;}
 lastDraw=0;lastHoverKind=-1;
 if(signChanged136&&active&&selectedCommon==3)describe_common(3);
}

static int learned(int n){return serverReady&&(masks[selectedClass]&(1<<n));}
static int class_is_current(void){return currentClass>0&&selectedClass==currentClass-1;}
static int sf_weaving_known(int c){int n=sf_weaving_node(c);return serverReady&&c==currentClass-1&&n>=0&&levels[c][n]>=5;}
static const char *skill_block_reason(int n){
 if(n>=0&&n<SKILL_COUNT&&skillDisabled[selectedClass][n])return "Умение отключено в этой сборке; изучение недоступно.";
 if(!serverReady)return "Синхронизация с сервером…";
 if(n<0||n>=skillCounts[selectedClass])return "Этот слот не используется данным классом.";
 if(stateStatus==27)return "Подтвердите предыдущее действие во всплывающем окне.";
 if(waiting)return "Ожидание ответа сервера…";
 if(!class_is_current())return "Этот класс не является классом персонажа.";
 int l=levels[selectedClass][n],mx=skillMaxLevels[selectedClass][n];
 if(mx<=0)return "Этот слот не используется данным классом.";
 if(l>=mx)return "Умение уже максимального уровня.";
 if(points<skillPointCosts[selectedClass][n])return skillPointCosts[selectedClass][n]==5?"Нужно 5 свободных очков навыков.":"Нужно 1 свободное очко навыков.";
 return 0;
}
static const char *mastery_block_reason(void){
 if(!serverReady)return "Синхронизация с сервером…";
 if(stateStatus==27)return "Подтвердите предыдущее действие во всплывающем окне.";
 if(waiting)return "Ожидание ответа сервера…";
 int l=masteryLevels[selectedClass];
 if(currentClass>0&&!class_is_current())return "Мастерство можно повышать только у своего класса.";
 /* Post-reset state: no mastery exists at all. Any selected mastery I may become the new class. */
 if(currentClass==0&&l>0)return "Обнаружено старое мастерство без выбранного класса — выполните синхронизацию.";
 if(l>=10)return "Мастерство уже X уровня.";
 if(points<1)return l==0?"Для выбора мастерства I нужно 1 свободное очко навыков.":"Нужно 1 свободное очко навыков.";
 return 0;
}
static const char *common_block_reason(int k){if(!serverReady)return "Синхронизация с сервером…";if(stateStatus==27)return "Подтвердите предыдущее действие во всплывающем окне.";if(waiting)return "Ожидание ответа сервера…";if(k==2)return "Умение убрано из меню.";if(k==8&&currentClass==9)return "Для Алхимика изучается Высшая алхимия в его классовой ветви.";if(k==3)return "Мировой знак нельзя улучшать из меню.";if(commonLevels[k]>=commonMax[k])return "Навык уже максимального уровня.";if(k==0){if(tradePay135!=135)return "Обновите серверный btwSkills.lua для Дара торговли.";return commonCost[0][0]>0&&resources[0]>=commonCost[0][0]?0:"Недостаточно Дрейков.";}if(points<1)return "Недостаточно очков навыков.";return 0;}
static int node_available(int n){return skill_block_reason(n)==0;}
static int mastery_available(void){return mastery_block_reason()==0;}
static int common_available(int k){return common_block_reason(k)==0;}
static int point_available(void){return serverReady&&!waiting&&stateStatus!=27&&costs_enough(pointCost);}
static int is_active_skill(int n){return (activeMasks[selectedClass]&(1<<n))!=0;}
static int is_book_skill(int n){return (skillBookOnly[selectedClass]&(1u<<n))!=0;}

static void wrap(char *s,int columns){int col=0;char *space=0;int atSpace=0;for(char *p=s;*p;p++){if(*p=='\n'){col=0;space=0;continue;}if(*p==' '){space=p;atSpace=col;}if(((unsigned char)*p&0xc0)!=0x80)col++;if(col>columns&&space){*space='\n';col-=atSpace+1;space=0;}}}
#define APPEND(B,C,...) do{size_t _n=strlen(B);if(_n+8<(C)){int _w=_snprintf((B)+_n,(C)-_n,__VA_ARGS__);if(_w<0||(size_t)_w>=(C)-_n)(B)[_n]=0;}}while(0)
#include "mastery_description207.h"
static void set_description_text207(const char *buf,int localize){
 if(!widget_callable(description)||!strcmp(descCache164,buf))return;
 size_t len=strlen(buf);if(len>=sizeof(descCache164))return;
 memcpy(descCache164,buf,len+1);
 if(localize&&masteryCaption207){
  NativeString text=borrowed(buf);
  for(unsigned i=0;i<captionCount110;i++)if(captionCache110[i].w==description){captionCache110[i].valid=0;break;}
  masteryCaption207(description,&text); /* TextBox replacement calls EditBox::setCaption virtually. */
 }else if(descriptionWide211&&len<3200){
  wchar_t wide[3200];
  if(MultiByteToWideChar(CP_UTF8,8u,buf,-1,wide,3200)>0){
   unsigned char text[256] __attribute__((aligned(16)))={0};
   for(unsigned i=0;i<captionCount110;i++)if(captionCache110[i].w==description){captionCache110[i].valid=0;break;}
   descriptionWide211(text,wide);edit_caption(description,text);ustring_dtor(text);
  }else caption(description,buf);
 }else caption(description,buf);
 if(descScroll164)descScroll164(description,0);
 widget_visible(description,1);
}
static void set_description(const char *buf){set_description_text207(buf,0);}
static void describe_point(void){char buf[1200]={0};_snprintf(buf,sizeof(buf),"Купить 1 очко навыков\n\nКнопка расходует реальные ресурсы персонажа. Формула: S = 10 + округление(0,45 × (5p + 2p²)), где p — уже купленные очки. Дрейки = 10000×S, остальные ресурсы = S.\n\nСтоимость следующего очка:");append_costs(buf,sizeof(buf),pointCost);APPEND(buf,sizeof(buf),"\n\n%s",point_available()?"Доступно — нажмите иконку.":"Недоступно — не хватает ресурсов или сервер ещё синхронизируется.");set_description(buf);}
static void describe_class(int c){char buf[1000]={0};int ml=masteryLevels[c];_snprintf(buf,sizeof(buf),"%s\n\nМастерство: %s\nУровень мастерства: %d/10\n\n%s",classes[c],masteryNames[c],ml,(currentClass==c+1)?"Это текущий класс персонажа.":(currentClass==0?"Класс ещё не выбран. Изучение I уровня мастерства выбирает этот класс.":"Класс можно просматривать, но развивать его навыки другим классом нельзя."));set_description(buf);}
static int cb_spell_abi(void);
static int sf_install_spellbook_runtime(void);
static int mastery_spell_record207(const char *id,MasterySpell207 *out){
 /* Same guarded Store<Spell>::search as combat, with no ownership/type filter. */
 if(!cb_spell_abi())return 0;
 void *world=current_world();
 if(!world)return 0;
 NativeString key=borrowed(id);
 const unsigned char *spell=((void*(*)(void*,const NativeString*))(host+0x2f55b0))((char*)world+0x768,&key);
 if(!readable(spell,0x68))return 0;
 const char *actual=sf_native_string_data((const NativeString *)(spell+0x10));
 if(!actual||_stricmp(actual,id))return 0;
 int type=*(const int *)spell;
 if(type<0||type>5)return 0;
 const SfEffectList *fx=(const SfEffectList *)(spell+0x50);
 uintptr_t begin=(uintptr_t)fx->begin,end=(uintptr_t)fx->end;
 if(end<begin||(uintptr_t)fx->capacity<end||(end-begin)%sizeof(SfEnam)||
    end-begin>64u*sizeof(SfEnam)||(end>begin&&!readable(fx->begin,end-begin)))return 0;
 const char *name=sf_native_string_data((const NativeString *)(spell+0x30));
 *out=(MasterySpell207){type,*(const int *)(spell+4),*(const unsigned *)(spell+8),
    name,fx->begin,(end-begin)/sizeof(SfEnam)};
 return 1;
}
static void describe_mastery(void){
 char buf[sizeof(descCache164)]={0},id[64];
 int c=selectedClass,l=masteryLevels[c];
 _snprintf(buf,sizeof(buf),"%s\n%s, %d/10",classes[c],masteryNames[c],l);
 for(int next=0;next<=(l<10);next++){
  int rank=l+next;
  APPEND(buf,sizeof(buf),"\n\n%s (%d)",next?"Следующий уровень":"Сейчас",rank);
  if(!rank){APPEND(buf,sizeof(buf),"\nНе изучено");continue;}
  MasterySpell207 spell;
  mastery_spell_id(c,rank,id,sizeof(id));
  if(mastery_spell_record207(id,&spell))mastery_description207(buf,sizeof(buf),id,&spell);
  else APPEND(buf,sizeof(buf),"\nНет данных об эффектах этого ранга.");
 }
 const char *why=mastery_block_reason();
 if(l<10&&why)APPEND(buf,sizeof(buf),"\n\n%s",why);
 set_description_text207(buf,1);
}
int BTWSkills_IsGUIThread212(void){
 return uiThread!=0&&GetCurrentThreadId()==uiThread;
}
static int preview_desc134(char*,size_t,int,int,int,int);
static int preview_kind(int,int);

static void describe_node(int n){
 char buf[3200]={0};
 if(n<0||n>=skillCounts[selectedClass]){set_description("Пустой слот.");return;}
 const int c=selectedClass,rank=levels[c][n],max=skillMaxLevels[c][n];
 _snprintf(buf,sizeof(buf),"%s, %d/%d\n%s",skillNames[c][n],rank,max,skillDescriptions[c][n]);
 preview_desc134(buf,sizeof(buf),c,n,rank,max);
 if(skillBookCast211[c]&(1u<<n))APPEND(buf,sizeof(buf),"\n\nПрименение из книги заклинаний.");
 else if(is_active_skill(n)&&rank)APPEND(buf,sizeof(buf),"\n\nНажмите иконку для применения. Ранг повышается через цифру уровня.");
 const char *why=rank<max?skill_block_reason(n):0;
 if(why)APPEND(buf,sizeof(buf),"\n\n%s",why);
 set_description(buf);
}

static void describe_common(int k){
 char buf[3000]={0};
 int rank=commonLevels[k];
 if(rank<0||rank>commonMax[k])rank=0;
 _snprintf(buf,sizeof(buf),"%s\n",commonNames[k]);
 if(k==3){
  if(sign_use_live136())APPEND(buf,sizeof(buf),"%s, ступень %d/5\nУлучшается в мире игры.",liveSign136.label,liveSign136.rank);
  else if(signKind136==1&&signId[0])APPEND(buf,sizeof(buf),"Знак рождения: %s",signId);
  else if(signId[0])APPEND(buf,sizeof(buf),"%s",signDesc[0]?signDesc:signId);
  set_description(buf);return;
 }
 static const char *const purpose[]={
  "Увеличивает число лотов на аукционе. Ранги покупаются за Дрейки.",
  "Увеличивает размер дома игрока.","Открывает торговлю в доме.","",
  "Даёт шанс полностью избежать урона при попадании.",
  "Вложите 3 очка, чтобы автоматически выбирать сильнейший тип удара для каждого оружия.",
  "Повышает шанс выпадения сфер.","Повышает шанс выпадения свитков и обрывков.",
  "Увеличивает число одновременно действующих зелий. Для Алхимика действует его классовый навык."
 };
 APPEND(buf,sizeof(buf),"%s",purpose[k]);
 static const int lots[]={1,3,4,5,6,7,8,9,9,11,12};
 for(int next=0;next<=(rank<commonMax[k]);next++){
  int lv=rank+next;
  APPEND(buf,sizeof(buf),"\n\n%s (%d): ",next?"Следующий уровень":"Сейчас",lv);
  switch(k){
   case 0:
    APPEND(buf,sizeof(buf),"%d лотов",lots[lv]);
    if(next&&tradePay135==135&&commonCost[0][0]>0)APPEND(buf,sizeof(buf),", %d Дрейков",commonCost[0][0]);
    break;
   case 4:{
    unsigned chance=lv?300u+(unsigned)((lv-1)*3700+4)/9u:0;
    APPEND(buf,sizeof(buf),"%u,%02u%% шанс",chance/100,chance%100);
    break;
   }
   case 5: if(lv==3)APPEND(buf,sizeof(buf),"Действует");else APPEND(buf,sizeof(buf),"До открытия %d очк.",3-lv);break;
   case 6: APPEND(buf,sizeof(buf),"+%d п. п. к шансу",5*lv);break;
   case 7: APPEND(buf,sizeof(buf),"+%d п. п. к шансу",2*lv);break;
   case 8: APPEND(buf,sizeof(buf),"%d одновременных зелий",lv+1);break;
   default: APPEND(buf,sizeof(buf),"%d/%d",lv,commonMax[k]);break;
  }
 }
 const char *why=rank<commonMax[k]?common_block_reason(k):0;
 if(why)APPEND(buf,sizeof(buf),"\n\n%s",why);
 set_description(buf);
}
static void describe_reset(void){char buf[1400]={0};_snprintf(buf,sizeof(buf),"Сброс навыков\n\nВозвращает свободные очки, вложенные в навыки и уровни мастерства выше I. Класс не меняется: мастерство I всегда сохраняется. Мировые Знаки и Созвездия не затрагиваются.\n\nСтоимость сброса:");append_costs(buf,sizeof(buf),resetCost);APPEND(buf,sizeof(buf),"\n\nПосле подтверждения мастерство останется на уровне I.");set_description(buf);}
static void describe_current(void){if(selectedMastery)describe_mastery();else if(selectedCommon>=0)describe_common(selectedCommon);else if(selectedNode>=0)describe_node(selectedNode);else describe_class(selectedClass);}

static void add_line_segment(int x,int y,int w,int h){if(lineCount>=LINE_COUNT)return;if(w<2)w=2;if(h<2)h=2;set_coord(lines[lineCount],x,y,w,h);widget_visible(lines[lineCount],1);lineCount++;}
static void connect_rects(Rect a,Rect b){int ax=a.x+a.w/2,ay=a.y+a.h/2,bx=b.x+b.w/2,by=b.y+b.h/2;int mx=(ax+bx)/2;add_line_segment(mini(ax,mx),ay,absi(mx-ax)+2,2);add_line_segment(mx,mini(ay,by),2,absi(by-ay)+2);add_line_segment(mini(mx,bx),by,absi(bx-mx)+2,2);}

static void set_strip_frame(void *w,int frame){if(!w||!image_coord)return;Rect r={frame*64,0,64,64};image_coord(w,&r);}
static void place_aura(Rect tree,Rect mastery){
 for(int i=0;i<AURA_COUNT;i++){
  Rect slot=btw_skills_rune166(tree,mastery,i);
  if(!memcmp(auraSlots+i,&slot,sizeof(slot)))continue;
  auraSlots[i]=slot;rect_set(auraRunes[i],slot);
 }
}
static void animate_aura(void){
 ULONGLONG now=GetTickCount64();
 if(lastAuraDraw&&now-lastAuraDraw<80)return;
 lastAuraDraw=now;
 for(int i=0;i<AURA_COUNT;i++){
  unsigned phase=(unsigned)((now/80+i*19)%48);
  float wave=(phase<24?phase:48-phase)/24.f;
  widget_alpha(auraRunes[i],.17f+.50f*wave*wave);
 }
}

static int sf_request(const char *action,int value){
 if(sfWaiting&&GetTickCount64()-sfLastRequest<5000)return 0;
 if(sfNonce>=2000000000)sfNonce=1;else ++sfNonce;
 char command[160],line[220];
 if(!strcmp(action,"handright")||!strcmp(action,"handleft"))_snprintf(command,sizeof(command),"/btwspellforge %s %d %d %d",action,sfNonce,value,sfHandToken);
 else _snprintf(command,sizeof(command),"/btwspellforge %s %d %d",action,sfNonce,value);
 _snprintf(line,sizeof(line),"Spellforge request: %s nonce=%d value=%d",action,sfNonce,value);log_line(line);
 if(send_command(command)){sfWaiting=sfNonce;sfLastRequest=GetTickCount64();if(sfStatus)caption(sfStatus,"Синхронизация…");return 1;}
 if(sfStatus)caption(sfStatus,"Нет соединения с сервером");return 0;
}

static void sf_poll_state(void){
 if(GetTickCount64()-sfLastPoll<200)return;sfLastPoll=GetTickCount64();
 int protocol=0,nonceValue=0,serial=0,status=0,rev=0,en=0,proj=1,maxproj=1,spread=0,speed=100,size=100,learnedCount=0;
 int homing=0,ric=0,split=0,chain=0,castspeed=100,droptop=0,spellpage=0,spellpages=1,spellcount=0;
 sf_consume_poll();
 int remoteStealth=-1,remoteStealthRevision=-1;
 int haveRemoteStealth=global("btw_sf_stealth",&remoteStealth)&&global("btw_sf_stealthrev",&remoteStealthRevision)&&
  remoteStealth>=0&&remoteStealth<=1&&remoteStealthRevision>=0;
 int stealthAck=0;
 if(haveRemoteStealth&&global("btw_sf_stealthseq",&stealthAck)&&stealthAck>0)sf_stealth_acknowledge(remoteStealth,(unsigned)stealthAck);
 if(!global("btw_sf_protocol",&protocol)){sf_brutal_clear225();return;}
 sf_brutal_sync225(protocol);
 if(protocol!=9||!global("btw_sf_nonce",&nonceValue)||!global("btw_sf_serial",&serial)||!global("btw_sf_status",&status)||!global("btw_sf_revision",&rev))return;
 /* Learning changes the authoritative profile independently of the open
    spell picker. Apply a newer rank without consuming the picker's reply. */
 if(sfWaiting&&nonceValue!=sfWaiting&&(!sfServerReady||rev<=sfRevision))return;
 if(!global("btw_sf_enabled",&en)||!global("btw_sf_projectiles",&proj)||!global("btw_sf_maxprojectiles",&maxproj)||!global("btw_sf_spread",&spread)||!global("btw_sf_speed",&speed)||!global("btw_sf_size",&size)||!global("btw_sf_learned",&learnedCount))return;
 if(protocol>=2){if(!global("btw_sf_homing",&homing)||!global("btw_sf_ricochet",&ric)||!global("btw_sf_split",&split)||!global("btw_sf_chain",&chain)||!global("btw_sf_castspeed",&castspeed)||!global("btw_sf_droptop",&droptop)||!global("btw_sf_spellpage",&spellpage)||!global("btw_sf_spellpages",&spellpages)||!global("btw_sf_spellcount",&spellcount))return;}
 if(proj<1||proj>10||maxproj<1||maxproj>10||spread<0||spread>SF_SPREAD_MAX||speed<100||speed>300||((speed-100)%20)||size!=100||learnedCount<0||learnedCount>10||homing<0||homing>1||ric<0||ric>3||split<0||split>3||chain<0||chain>3||castspeed<100||castspeed>180||((castspeed-100)%8)||droptop<0||droptop>1)return;
 int hp=0,he=0,hpage=0,hpages=1,hcount=0,htoken=0,hrchance=100,hlchance=100;
 if(global("btw_sf_handprotocol",&hp)&&hp==1&&global("btw_sf_handenabled",&he)&&global("btw_sf_handpage",&hpage)&&global("btw_sf_handpages",&hpages)&&global("btw_sf_handcount",&hcount)&&global("btw_sf_handtoken",&htoken)&&global("btw_sf_handrightchance",&hrchance)&&global("btw_sf_handleftchance",&hlchance)&&htoken>0&&htoken<=10000000&&he>=0&&he<=1&&hpage>=0&&hpages>=1&&hpage<hpages&&hcount>=0&&hcount<=100000&&hpages==(hcount?((hcount+5)/6):1)&&hrchance>=0&&hrchance<=100&&hlchance>=0&&hlchance<=100){}else{hp=he=hpage=hcount=0;hpages=1;hrchance=hlchance=100;}
 if(!hp)sfHandEnabled=0;
 if(sfServerReady&&serial==sfSerial&&rev==sfRevision&&status==sfStatusCode&&htoken==sfHandToken&&
    (!haveRemoteStealth||(!sfStealthServerKnown||remoteStealth==sfStealthServerState)&&remoteStealthRevision==sfStealthServerRevision)){
  if(sfWaiting&&nonceValue==sfWaiting){sfWaiting=0;sfPendingProjectiles=sfPendingSpread=sfPendingSpeed=-1;}return;
 }
 if(haveRemoteStealth&&( !sfStealthServerKnown||remoteStealth!=sfStealthServerState||remoteStealthRevision!=sfStealthServerRevision)){
  sfStealthServerKnown=1;sfStealthServerState=remoteStealth;sfStealthServerRevision=remoteStealthRevision;
  /* Server acknowledgement never overwrites the current local crouch edge. */
 }
 sfServerReady=1;sfProtocol=protocol;sfEnabled=en!=0;sfProjectiles=proj;sfMaxProjectiles=maxproj;sfSpread=spread;sfSpeed=speed;sfSize=size;sfLearned=learnedCount;sfRevision=rev;sfSerial=serial;sfStatusCode=status;sfHoming=homing;sfRicochet=ric;sfSplit=split;sfChain=chain;sfCastSpeed=castspeed;sfDropTop=droptop;sfServerSpellPage=spellpage;sfServerSpellPages=spellpages;sfSpellCount=spellcount;read_sf_text(sfSelectedSpell,sizeof(sfSelectedSpell));if(protocol>=2){read_sf_packed("secondary",sfSecondarySpell,sizeof(sfSecondarySpell));for(int _i=0;_i<6;_i++){char _p[12];_snprintf(_p,sizeof(_p),"sp%d",_i+1);read_sf_packed(_p,sfSpellChoices[_i],sizeof(sfSpellChoices[_i]));_snprintf(_p,sizeof(_p),"spid%d",_i+1);read_sf_packed(_p,sfSpellChoiceIds[_i],sizeof(sfSpellChoiceIds[_i]));}}
 if(!cb_spell_display_name(sfSelectedSpell,sfPrimaryName,sizeof(sfPrimaryName)))sf_copy_text(sfPrimaryName,sizeof(sfPrimaryName),sfSelectedSpell);
 if(!cb_spell_display_name(sfSecondarySpell,sfSecondaryName,sizeof(sfSecondaryName)))sf_copy_text(sfSecondaryName,sizeof(sfSecondaryName),sfSecondarySpell);
 sfHandToken=htoken;sfHandProtocol=hp;sfHandEnabled=he;sfHandPage=hpage;sfHandPages=hpages;sfHandCount=hcount;sfHandRightChance=hrchance;sfHandLeftChance=hlchance;
 sfHandRight[0]=sfHandLeft[0]=sfHandRightName[0]=sfHandLeftName[0]=0;
 memset(sfHandIds,0,sizeof(sfHandIds));memset(sfHandNames,0,sizeof(sfHandNames));
 if(hp&&he){
  read_sf_packed("handright",sfHandRight,sizeof(sfHandRight));read_sf_packed("handleft",sfHandLeft,sizeof(sfHandLeft));
  if(!cb_spell_display_name(sfHandRight,sfHandRightName,sizeof(sfHandRightName)))sf_copy_text(sfHandRightName,sizeof(sfHandRightName),sfHandRight);
  if(!cb_spell_display_name(sfHandLeft,sfHandLeftName,sizeof(sfHandLeftName)))sf_copy_text(sfHandLeftName,sizeof(sfHandLeftName),sfHandLeft);
  for(int i=0;i<6;i++){char key[16];_snprintf(key,sizeof(key),"hpid%d",i+1);read_sf_packed(key,sfHandIds[i],sizeof(sfHandIds[i]));
   if(!cb_spell_display_name(sfHandIds[i],sfHandNames[i],sizeof(sfHandNames[i])))sfHandIds[i][0]=0;
  }
 }
 /* The right assignment is the native Morrowind spell slot.  Apply it as soon
    as the server acknowledges the hand choice, so the stock cast path, spell
    chance and first HUD SpellWidget all observe the same ID. */
 if(!sfHandEnabled)sfNativeRight[0]=0;
 else if(_stricmp(sfNativeRight,sfHandRight)!=0){
  sf_copy_text(sfNativeRight,sizeof(sfNativeRight),sfHandRight);
  if(!cb_spell_set_native_selection(sfHandRight)&&sfHandRight[0])log_line("SPELLFORGE: native right-hand selection was rejected by the live spell ABI.");
 }
 if(sfChooserScanning&&spellpage==sfScanNextPage){sf_target_cache_ingest_page(spellpage);if(spellpage+1<spellpages){sfScanNextPage=spellpage+1;}else{sfChooserScanning=0;sfSpellPage=0;sfSpellPages=sfTargetCount?((sfTargetCount+5)/6):1;}}
 {char line[320];_snprintf(line,sizeof(line),"SPELLFORGE STATE: protocol=%d status=%d enabled=%d projectiles=%d/%d spread=%d speed=%d castspeed=%d droptop=%d chain=%d rev=%d",sfProtocol,sfStatusCode,sfEnabled,sfProjectiles,sfMaxProjectiles,sfSpread,sfSpeed,sfCastSpeed,sfDropTop,sfChain,sfRevision);log_line(line);}
 if(sfWaiting&&nonceValue==sfWaiting){sfWaiting=0;sfPendingProjectiles=sfPendingSpread=sfPendingSpeed=-1;}
}

static void sf_show(void *w,int yes){if(w&&widget_alive(w))widget_visible(w,yes?1:0);}
#ifdef BTW_CORE_PRIVATE
static void sf_adrenaline_draw44(void){
 if(!sfAdrenaline44||!widget_alive(sfAdrenaline44))return;
 int points=BTWCombat_Adrenaline44();
 if(points==sfAdrenalineValue44)return;
 sfAdrenalineValue44=points;
 widget_visible(sfAdrenaline44,points>=0);
 if(points>=0){
  char line[120];
  _snprintf(line,sizeof(line),"Адреналин %d%%%s",points,points==100?" · Тяжёлый удар готов":"");
  line[sizeof(line)-1]=0;caption(sfAdrenaline44,line);
 }
}
#endif
static void create_spellforge_gui(void){
 if(sfGuiCreateState!=0)return;if(!pane||!widget_alive(pane))return;sfGuiCreateState=-1;
 sfPane=make(0,"Widget","MW_Dialog","BTWSpellforgePanel",0,0,286,365);if(!sfPane||!widget_alive(sfPane)){sfPane=0;log_line("ERROR: Spellforge overlay root creation failed; retry suppressed until Skills GUI is rebuilt.");return;}widget_visible(sfPane,0);
 sfTitle=make(sfPane,"TextBox","NormalText","BTWSpellforgeTitle",12,8,250,28);font_height(sfTitle,19);caption(sfTitle,"Количество снарядов");tint(sfTitle,&COL_SF);
 sfBasicPage=make(sfPane,"Widget","","BTWSpellforgeBasicPage",0,0,286,365);
 sfAdvancedPage=make(sfPane,"Widget","","BTWSpellforgeAdvancedPage",0,0,286,365);
 sfChooserPage=make(sfPane,"Widget","","BTWSpellforgeChooserPage",0,0,286,365);
 if(!sfBasicPage||!sfAdvancedPage||!sfChooserPage||!widget_alive(sfBasicPage)||!widget_alive(sfAdvancedPage)||!widget_alive(sfChooserPage)){sfGuiCreateState=-1;widget_visible(sfPane,0);log_line("ERROR: Spellforge page-container creation failed; retry suppressed until Skills GUI is rebuilt.");return;}
 sfSpellLabel=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeSpellLabel",12,40,250,20);font_height(sfSpellLabel,13);caption(sfSpellLabel,"Основное и второе заклинание");
 sfSpellValue=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeSpellValue",12,61,250,42);font_height(sfSpellValue,14);text_align(sfSpellValue,10);
 sfLearnedText=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeLearned",12,106,250,34);font_height(sfLearnedText,12);text_align(sfLearnedText,10);
#ifdef BTW_CORE_PRIVATE
 sfAdrenaline44=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeAdrenaline",12,145,250,20);
 if(sfAdrenaline44&&widget_alive(sfAdrenaline44)){
  font_height(sfAdrenaline44,12);widget_visible(sfAdrenaline44,0);sfAdrenalineValue44=-2;
  sf_adrenaline_draw44();
 }
#endif
 sfPrimaryChanceBar=sfSecondaryChanceBar=0;
 sfProjLabel=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeProjLabel",12,178,92,26);font_height(sfProjLabel,14);caption(sfProjLabel,"Количество");
 sfSpreadLabel=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeSpreadLabel",12,218,92,26);font_height(sfSpreadLabel,14);caption(sfSpreadLabel,"Разброс");
 sfSpeedLabel=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeSpeedLabel",12,258,92,26);font_height(sfSpeedLabel,14);caption(sfSpeedLabel,"Скорость");
 sfProjMinus=make(sfBasicPage,"Button","MW_Button","BTWSpellforgeProjMinus",105,175,34,30);caption(sfProjMinus,"-");sfProjValue=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeProjValue",143,179,72,24);font_height(sfProjValue,14);text_align(sfProjValue,0);sfProjPlus=make(sfBasicPage,"Button","MW_Button","BTWSpellforgeProjPlus",220,175,34,30);caption(sfProjPlus,"+");
 sfSpreadMinus=make(sfBasicPage,"Button","MW_Button","BTWSpellforgeSpreadMinus",105,215,34,30);caption(sfSpreadMinus,"-");sfSpreadValue=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeSpreadValue",143,219,72,24);font_height(sfSpreadValue,14);text_align(sfSpreadValue,0);sfSpreadPlus=make(sfBasicPage,"Button","MW_Button","BTWSpellforgeSpreadPlus",220,215,34,30);caption(sfSpreadPlus,"+");
 sfSpeedMinus=make(sfBasicPage,"Button","MW_Button","BTWSpellforgeSpeedMinus",105,255,34,30);caption(sfSpeedMinus,"-");sfSpeedValue=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeSpeedValue",143,259,72,24);font_height(sfSpeedValue,14);text_align(sfSpeedValue,0);sfSpeedPlus=make(sfBasicPage,"Button","MW_Button","BTWSpellforgeSpeedPlus",220,255,34,30);caption(sfSpeedPlus,"+");
 sfReset=make(sfBasicPage,"Button","MW_Button","BTWSpellforgeReset",12,300,94,28);caption(sfReset,"Сброс");font_height(sfReset,13);sfStatus=make(sfBasicPage,"TextBox","NormalText","BTWSpellforgeStatus",114,295,150,42);font_height(sfStatus,11);text_align(sfStatus,10);sfPageButton=0;
 /* Advanced page. */
 sfHomingButton=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeHoming",12,52,242,28);caption(sfHomingButton,"Самонаведение: ВЫКЛ");
 sfRicLabel=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeRicLabel",12,93,110,22);caption(sfRicLabel,"Рикошет");sfRicMinus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeRicMinus",132,89,32,28);caption(sfRicMinus,"-");sfRicValue=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeRicValue",168,93,48,22);text_align(sfRicValue,0);sfRicPlus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeRicPlus",220,89,32,28);caption(sfRicPlus,"+");
 sfSplitLabel=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeSplitLabel",12,130,110,22);caption(sfSplitLabel,"Разделение");sfSplitMinus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeSplitMinus",132,126,32,28);caption(sfSplitMinus,"-");sfSplitValue=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeSplitValue",168,130,48,22);text_align(sfSplitValue,0);sfSplitPlus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeSplitPlus",220,126,32,28);caption(sfSplitPlus,"+");
 sfChainLabel=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeChainLabel",12,167,110,22);caption(sfChainLabel,"По цепи");sfChainMinus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeChainMinus",132,163,32,28);caption(sfChainMinus,"-");sfChainValue=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeChainValue",168,167,48,22);text_align(sfChainValue,0);sfChainPlus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeChainPlus",220,163,32,28);caption(sfChainPlus,"+");
 sfCastLabel=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeCastLabel",12,204,110,22);caption(sfCastLabel,"Скорость каста");sfCastMinus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeCastMinus",132,200,32,28);caption(sfCastMinus,"-");sfCastValue=make(sfAdvancedPage,"TextBox","NormalText","BTWSpellforgeCastValue",168,204,48,22);text_align(sfCastValue,0);sfCastPlus=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeCastPlus",220,200,32,28);caption(sfCastPlus,"+");
 sfDropButton=make(sfAdvancedPage,"Button","MW_Button","BTWSpellforgeDropTop",132,237,122,28);caption(sfDropButton,"Сверху: ВЫКЛ");
 /* Spell selector page, 6 server-authoritative known spell IDs per page. */
 for(int i=0;i<6;i++){char nm[40];_snprintf(nm,sizeof(nm),"BTWSpellforgeChoice%d",i+1);sfSpellChoice[i]=make(sfChooserPage,"Button","MW_Button",nm,12,48+i*42,242,34);font_height(sfSpellChoice[i],11);caption(sfSpellChoice[i],"-");}
 sfSpellPrev=make(sfChooserPage,"Button","MW_Button","BTWSpellforgeSpellPrev",12,310,70,30);caption(sfSpellPrev,"<");sfSpellBack=make(sfChooserPage,"Button","MW_Button","BTWSpellforgeSpellBack",88,310,90,30);caption(sfSpellBack,"Назад");sfSpellNext=make(sfChooserPage,"Button","MW_Button","BTWSpellforgeSpellNext",184,310,70,30);caption(sfSpellNext,">");
 sfHandsPage=make(sfPane,"Widget","","BTWWeavingHands",0,0,286,365);
 if(!sfHandsPage||!widget_alive(sfHandsPage)){widget_visible(sfPane,0);return;}
 sfHandRightButton=make(sfHandsPage,"Button","MW_Button","BTWWeavingRight",12,46,190,56);font_height(sfHandRightButton,12);sfHandRightChanceBar=0;
 sfHandRightClear=make(sfHandsPage,"Button","MW_Button","BTWWeavingRightClear",208,46,46,56);caption(sfHandRightClear,"Сброс");font_height(sfHandRightClear,10);
 sfHandLeftButton=make(sfHandsPage,"Button","MW_Button","BTWWeavingLeft",12,110,190,56);font_height(sfHandLeftButton,12);sfHandLeftChanceBar=0;
 sfHandLeftClear=make(sfHandsPage,"Button","MW_Button","BTWWeavingLeftClear",208,110,46,56);caption(sfHandLeftClear,"Сброс");font_height(sfHandLeftClear,10);
 sfHandHint=make(sfHandsPage,"EditBox","MW_TextBoxEdit","BTWWeavingHint",12,190,242,69);edit_readonly(sfHandHint,1);edit_multiline(sfHandHint,1);edit_wrap(sfHandHint,1);edit_font(sfHandHint,12);
 sfHandClose=make(sfHandsPage,"Button","MW_Button","BTWWeavingClose",12,310,242,30);caption(sfHandClose,"Закрыть");
 /* Canonical 2.0.3/2.0.7 toggle: root Widget + ImageBox. Do not replace with MW_Button. */
 sfTabButton=make(0,"Widget","","BTWSpellforgeToggle",0,0,32,32);if(!sfTabButton||!widget_alive(sfTabButton)){widget_visible(sfPane,0);sfTabButton=0;log_line("ERROR: Spellforge triangle creation failed; retry suppressed until Skills GUI is rebuilt.");return;}sfTabIcon=make(sfTabButton,"ImageBox","ImageBox","BTWSpellforgeToggleIcon",4,4,24,24);if(sfTabIcon)image(sfTabIcon,"textures/btw_skills/spellforge_triangle_left.png");widget_visible(sfTabButton,0);
 widget_visible(sfBasicPage,1);widget_visible(sfAdvancedPage,0);widget_visible(sfChooserPage,0);widget_visible(sfHandsPage,0);
 sfGuiCreateState=1;log_line("SPELL WEAVING RC12.24.1: independent right/left assignments; legacy effect controls removed.");
}
static void sf_page_visibility(void){
 sf_show(sfBasicPage,sfPage==0);sf_show(sfAdvancedPage,sfPage==1);
 sf_show(sfChooserPage,sfPage==4);sf_show(sfHandsPage,sfPage==3);
 sf_show(sfPageButton,0);
}
static void spellforge_layout(void *wm,int opening){
 (void)wm;(void)opening;
 if(sfTabButton&&widget_alive(sfTabButton))widget_visible(sfTabButton,0);
 if(!active||!sfTabActive||!sf_weaving_known(selectedClass)||sfPage<0||sfPage>4){if(sfPane&&widget_alive(sfPane))widget_visible(sfPane,0);return;}
 if(sfGuiCreateState==0)create_spellforge_gui();if(!sfPane||!widget_alive(sfPane)||sfGuiCreateState!=1)return;
 int vw=view_width(gui_instance()),vh=view_height(gui_instance());int dw=380,dh=414;if(dh>vh-50)dh=vh-50;set_coord(sfPane,(vw-dw)/2,(vh-dh)/2,dw,dh);
 set_coord(sfTitle,18,10,344,30);font_height(sfTitle,19);
 set_coord(sfChooserPage,0,0,dw,dh);set_coord(sfHandsPage,0,0,dw,dh);
 for(int i=0;i<6;i++)set_coord(sfSpellChoice[i],18,52+i*46,344,38);
 set_coord(sfSpellPrev,18,dh-48,76,30);set_coord(sfSpellBack,102,dh-48,176,30);set_coord(sfSpellNext,286,dh-48,76,30);
 set_coord(sfHandRightButton,18,54,264,64);set_coord(sfHandRightClear,290,54,72,64);set_coord(sfHandLeftButton,18,132,264,64);set_coord(sfHandLeftClear,290,132,72,64);
 set_coord(sfHandHint,18,214,344,dh-278);set_coord(sfHandClose,18,dh-48,344,30);
 sf_page_visibility();char ttl[384];int ready=sfHandProtocol==1&&sfHandEnabled&&!sfWaiting;
 if(sfPage==3){
  caption(sfTitle,"Сплетение заклинаний");
  _snprintf(ttl,sizeof(ttl),"Правая рука · ЛКМ\n%s",sfHandRightName[0]?sfHandRightName:sfHandRight[0]?"Недоступно":"Из меню магии");caption(sfHandRightButton,ttl);
  _snprintf(ttl,sizeof(ttl),"Левая рука · ПКМ\n%s",sfHandLeftName[0]?sfHandLeftName:sfHandLeft[0]?"Недоступно":"Из меню магии");caption(sfHandLeftButton,ttl);
  widget_enabled(sfHandRightButton,ready);widget_enabled(sfHandLeftButton,ready);widget_enabled(sfHandRightClear,ready&&sfHandRight[0]);widget_enabled(sfHandLeftClear,ready&&sfHandLeft[0]);
  char hint[640];_snprintf(hint,sizeof(hint),"Второе Spellforge: %s\n%s",sfSecondaryName[0]?sfSecondaryName:sfSecondarySpell[0]?sfSecondarySpell:"не выбрано",sfWaiting?"Сохранение и синхронизация…":sfHandProtocol!=1?"Требуется обновление серверной части RC12.24.":!sfHandEnabled?"Изучите умение и обновите состояние навыков.":sfStatusCode==9?"Не удалось сохранить выбор. Прежние назначения сохранены.":sfStatusCode==2?"Список изменился. Откройте выбор ещё раз.":"Выберите заклинание для каждой руки. Удерживайте ЛКМ и ПКМ для независимого каста. Сброс: заклинание из меню магии.");
  caption(sfHandHint,hint);

 }else if(sfPage==4){
  _snprintf(ttl,sizeof(ttl),"%s · %d/%d",sfHandTarget?"Левая рука":"Правая рука",sfHandPage+1,sfHandPages);caption(sfTitle,ttl);
  for(int i=0;i<6;i++){int yes=ready&&sfHandIds[i][0];caption(sfSpellChoice[i],sfHandNames[i][0]?sfHandNames[i]:"—");widget_enabled(sfSpellChoice[i],yes);}
  widget_enabled(sfSpellPrev,ready&&sfHandPage>0);widget_enabled(sfSpellNext,ready&&sfHandPage+1<sfHandPages);caption(sfSpellBack,"Назад");
 }else if(sfPage==0){
  caption(sfTitle,"");
  _snprintf(ttl,sizeof(ttl),"Основное: %s\nВторое: %s",sfPrimaryName[0]?sfPrimaryName:sfSelectedSpell[0]?sfSelectedSpell:"не выбрано",sfSecondaryName[0]?sfSecondaryName:sfSecondarySpell[0]?sfSecondarySpell:"не выбрано");caption(sfSpellValue,ttl);
  caption(sfLearnedText,"Иконки и шанс каста — в основном HUD.");

 }else{
  if(sfChooserScanning)_snprintf(ttl,sizeof(ttl),"Выбор заклинания: поиск %d/%d",sfServerSpellPage+1,sfServerSpellPages);else _snprintf(ttl,sizeof(ttl),"Выбор заклинания · %d/%d",sfSpellPage+1,sfSpellPages);caption(sfTitle,ttl);
  for(int i=0;i<6;i++){int idx=sfSpellPage*6+i,yes=!sfChooserScanning&&!sfWaiting&&idx<sfTargetCount&&sfTargetNames[idx][0];caption(sfSpellChoice[i],yes?sfTargetNames[idx]:(sfChooserScanning?"Поиск заклинаний…":"—"));widget_enabled(sfSpellChoice[i],yes);}
  widget_enabled(sfSpellPrev,!sfChooserScanning&&!sfWaiting&&sfSpellPage>0);widget_enabled(sfSpellNext,!sfChooserScanning&&!sfWaiting&&sfSpellPage+1<sfSpellPages);caption(sfSpellBack,"Назад");
 }
 widget_visible(sfPane,1);
}


static void create_gui(void){
 for(int i=0;i<SKILL_COUNT;i++)iconLoaded110[i]=-1;
 pane=make(0,"Widget","MW_Dialog","BTWSkillsPane",0,0,1000,620);
 treePanel110=make(pane,"Widget","MW_Box","BTWSkillsTreeWindow110",158,54,500,390);
 commonPanel110=make(pane,"Widget","MW_Box","BTWSkillsCommonWindow110",158,454,500,80);
 classTitle110=make(pane,"TextBox","NormalText","BTWSkillsClassTitle110",18,62,122,24);caption(classTitle110,"Классы");font_height(classTitle110,16);tint(classTitle110,&COL_GOLD);
 commonTitle110=make(pane,"TextBox","NormalText","BTWSkillsCommonTitle110",170,458,470,22);caption(commonTitle110,"Общие навыки");font_height(commonTitle110,14);tint(commonTitle110,&COL_GOLD);
 masteryName110=make(pane,"TextBox","NormalText","BTWSkillsMasteryName110",250,66,250,48);font_height(masteryName110,15);tint(masteryName110,&COL_GOLD);
 pointsText=make(pane,"TextBox","NormalText","BTWSkillsPoints",205,10,145,26);font_height(pointsText,16);
 pointButton=make(pane,"Button","MW_Button","BTWSkillsPointButton",350,5,44,44);caption(pointButton,"");pointIcon=make(pointButton,"ImageBox","ImageBox","BTWSkillsPointIcon",3,3,38,38);
 backButton=make(pane,"Button","MW_Button","BTWSkillsBack",808,6,38,36);caption(backButton,"");backIcon=make(backButton,"ImageBox","ImageBox","BTWSkillsBackIcon",9,4,30,30);image(backIcon,"textures/tx_menubook_prev_idle.dds");
 resetButton=make(pane,"Button","MW_Button","BTWSkillsReset",718,500,112,30);caption(resetButton,"Сброс навыков");font_height(resetButton,14);
 for(int i=0;i<LINE_COUNT;i++){char name[32];_snprintf(name,sizeof(name),"BTWSkillsLine%d",i);lines[i]=make(pane,"Widget","MW_HLine",name,0,0,1,1);widget_visible(lines[i],0);widget_alpha(lines[i],.48f);}
 for(int i=0;i<AURA_COUNT;i++){char name[32];_snprintf(name,sizeof(name),"BTWSkillsAura%d",i);auraRunes[i]=make(pane,"ImageBox","ImageBox",name,0,0,16,16);image(auraRunes[i],"textures/btw_skills/daedric_strip.png");set_strip_frame(auraRunes[i],i%12);if(auraRunes[i]&&skillsProperty162){NativeString k=borrowed("NeedMouse"),v=borrowed("false");skillsProperty162(auraRunes[i],&k,&v);}widget_alpha(auraRunes[i],.25f);}
 for(int i=0;i<CLASS_COUNT;i++){char name[32];_snprintf(name,sizeof(name),"BTWSkillsClass%d",i+1);classButton[i]=make(pane,"Button","MW_Button",name,710,58+i*44,135,43);caption(classButton[i],classes[i]);font_height(classButton[i],15);}
 for(int i=0;i<SKILL_COUNT;i++){
  char name[40];_snprintf(name,sizeof(name),"BTWSkillsNode%d",i+1);node[i]=make(pane,"Widget","",name,40,90,52,52);
  _snprintf(name,sizeof(name),"BTWSkillsIcon%d",i+1);nodeIcon[i]=make(node[i],"ImageBox","ImageBox",name,10,10,32,32);
  _snprintf(name,sizeof(name),"BTWSkillsFrame%d",i+1);nodeFrame[i]=make(node[i],"ImageBox","ImageBox",name,0,0,52,52);frameState[i]=-1;
  _snprintf(name,sizeof(name),"BTWSkillsBadge%d",i+1);nodeBadge[i]=make(node[i],"Widget","BlackBG",name,35,35,17,17);
  _snprintf(name,sizeof(name),"BTWSkillsNodeText%d",i+1);nodeText[i]=make(nodeBadge[i],"TextBox","NormalText",name,0,0,17,17);font_height(nodeText[i],10);text_align(nodeText[i],4);
 }
 masteryNode=make(pane,"Widget","","BTWSkillsMasteryNode",200,180,150,150);masteryImage=make(masteryNode,"ImageBox","ImageBox","BTWSkillsMasteryImage",20,20,110,110);masteryFrame=make(masteryNode,"ImageBox","ImageBox","BTWSkillsMasteryFrame",0,0,150,150);image(masteryFrame,"textures/btw_skills/round_selected.png");masteryMaxFrame=make(masteryNode,"ImageBox","ImageBox","BTWSkillsMasteryMaxFrame",0,0,150,150);image(masteryMaxFrame,"textures/btw_skills/round_mastery_max.png");widget_visible(masteryFrame,0);widget_visible(masteryMaxFrame,0);masteryBadge=make(masteryNode,"Widget","BlackBG","BTWSkillsMasteryBadge",103,126,47,24);masteryText=make(masteryBadge,"TextBox","NormalText","BTWSkillsMasteryText",0,0,47,24);font_height(masteryText,12);text_align(masteryText,0);
 for(int k=0;k<COMMON_COUNT;k++){char name[40],path[96];_snprintf(name,sizeof(name),"BTWSkillsCommon%d",k+1);commonNode[k]=make(pane,"Widget","",name,20,70,46,46);_snprintf(name,sizeof(name),"BTWSkillsCommonIcon%d",k+1);commonIcon[k]=make(commonNode[k],"ImageBox","ImageBox",name,9,9,28,28);_snprintf(name,sizeof(name),"BTWSkillsCommonFrame%d",k+1);commonFrame[k]=make(commonNode[k],"ImageBox","ImageBox",name,0,0,46,46);image(commonFrame[k],"textures/btw_skills/square.png");image(commonIcon[k],commonIconPath110[k]);_snprintf(name,sizeof(name),"BTWSkillsCommonBadge%d",k+1);commonBadge[k]=make(commonNode[k],"Widget","BlackBG",name,29,31,17,15);_snprintf(name,sizeof(name),"BTWSkillsCommonText%d",k+1);commonText[k]=make(commonBadge[k],"TextBox","NormalText",name,0,0,17,15);font_height(commonText[k],9);text_align(commonText[k],4);}
 descriptionPanel=make(pane,"Widget","MW_Box","BTWSkillsDescriptionPanel",700,54,244,480);
 detailTitle110=make(pane,"TextBox","NormalText","BTWSkillsDetailTitle110",712,62,220,24);caption(detailTitle110,"Описание умения");font_height(detailTitle110,16);tint(detailTitle110,&COL_GOLD);
 description=make(pane,"EditBox","MW_TextBoxEdit","BTWSkillsDescription",509,70,202,350);edit_readonly(description,1);edit_multiline(description,1);edit_wrap(description,1);edit_colour(description,&COL_NORMAL);edit_font(description,14);edit_align(description,10);
 if(descVBar164)descVBar164(description,1);
 if(descLimit164)descLimit164(description,sizeof(descCache164)-1);
 statusText=make(pane,"TextBox","NormalText","BTWSkillsStatus",509,422,202,68);font_height(statusText,13);text_align(statusText,10);
 caption(description,"Наведите курсор на умение, мастерство, общий навык или класс — здесь появится описание и требования.");caption(statusText,"Готово.");
 if(!widget_alive(pane)){invalidate_gui_refs();log_line("ERROR: Skills root widget creation failed.");return;}widget_visible(pane,0);log_line("BTWSkills 2.2.0 Skills widgets created; Spellforge Advanced runtime enabled.");
}


#include "gui_cfg170.h"
#include "vampirism_asset212.h"

static Rect skills_geometry174(int vw,int vh){
 int w=mini(vw-32,1100),h=mini(vh-82,670);
 const GuiCfgWindow170 *window=&guiCfg170.windows[GUI_SPELLFORGE];
 if(window->ready)
  return gui_cfg_fitted170(window->desired,vw,vh,mini(760,w),mini(520,h));
 return (Rect){(vw-w)/2,(vh-h)/2+18,w,h};
}

static void layout(void *wm){
 (void)wm;
 if(pane&&!widget_alive(pane)){invalidate_gui_refs();active=1;}
 if(!pane)create_gui();
 if(!widget_alive(pane))return;
 int vw=view_width(gui_instance()),vh=view_height(gui_instance());
 if(vw<640||vh<480){widget_visible(pane,0);return;}
 Rect next=skills_geometry174(vw,vh);
 int w=next.w,h=next.h;
 if(!gui_cfg_equal170(next,paneRect))lastDraw=0;
 paneRect=next;
 widget_visible(pane,1);
 ULONGLONG now=GetTickCount64();
 if(lastDraw&&now-lastDraw<500){animate_aura();return;}
 lastDraw=now;rect_set(pane,paneRect);
 BtwSkillsLayout110 base=btw_skills_layout110(w,h);
 int count=0;
 for(int n=0;n<skillCounts[selectedClass];n++)if(!skillHidden81[selectedClass][n])count++;
 static Rect cells164[SKILL_COUNT],commonCells[8];
 static BtwSkillsLayout110 previous,fitLayout;
 static int cachedCount=-1,fit164;
 if(count!=cachedCount||memcmp(&previous,&base,sizeof(base))){
  cachedCount=count;previous=fitLayout=base;
  fit164=btw_skills_layout166(&fitLayout,count,cells164,commonCells);
 }
 BtwSkillsLayout110 u=fitLayout;
 place_aura(u.tree,u.mastery);

 rect_set(treePanel110,u.tree);rect_set(commonPanel110,u.common);rect_set(descriptionPanel,u.details);
 char buf[256];_snprintf(buf,sizeof(buf),"Очки: %d",serverReady?points:0);caption(pointsText,buf);set_coord(pointsText,w-310,14,160,26);
 pointRect=(Rect){w-132,6,44,42};rect_set(pointButton,pointRect);set_coord(pointIcon,4,3,35,35);int pa=point_available(),ps=(pressedWidget==pointButton&&pressedKind==5)?2:(pa?1:0);if(pointTextureState!=ps){image(pointIcon,ps==2?"textures/btw_skills/learn_point_pressed.png":ps==1?"textures/btw_skills/learn_point_enabled.png":"textures/btw_skills/learn_point_disabled.png");pointTextureState=ps;}
 backRect=(Rect){w-72,8,48,38};rect_set(backButton,backRect);set_coord(backIcon,9,4,30,30);
 set_coord(classTitle110,u.classes.x+8,u.classes.y+7,u.classes.w-16,24);
 int ch=(u.classes.h-76)/CLASS_COUNT;if(ch>46)ch=46;
 for(int c=0;c<CLASS_COUNT;c++){classRect[c]=(Rect){u.classes.x+6,u.classes.y+36+c*ch,u.classes.w-12,ch-3};rect_set(classButton[c],classRect[c]);caption(classButton[c],classes[c]);font_height(classButton[c],w<760?12:14);tint(classButton[c],currentClass==c+1?&COL_CURRENT:selectedClass==c?&COL_SELECTED:&COL_DIM);widget_alpha(classButton[c],selectedClass==c?1.f:.85f);button_selected(classButton[c],selectedClass==c);}
 resetRect=(Rect){u.classes.x+6,u.classes.y+u.classes.h-34,u.classes.w-12,28};rect_set(resetButton,resetRect);caption(resetButton,"Сброс навыков");font_height(resetButton,w<760?11:13);widget_alpha(resetButton,currentClass>0?1.f:.55f);
 set_coord(detailTitle110,u.details.x+10,u.details.y+7,u.details.w-20,24);set_coord(description,u.details.x+10,u.details.y+36,u.details.w-20,u.details.h-112);set_coord(statusText,u.details.x+10,u.details.y+u.details.h-68,u.details.w-20,60);widget_visible(description,1);widget_visible(statusText,1);
 masteryRect=u.mastery;rect_set(masteryNode,masteryRect);int ms=u.mastery.w;set_coord(masteryFrame,0,0,ms,ms);set_coord(masteryMaxFrame,2,2,ms-4,ms-4);set_coord(masteryImage,10,10,ms-20,ms-20);set_coord(masteryBadge,ms-36,ms-18,36,18);set_coord(masteryText,0,0,36,18);_snprintf(buf,sizeof(buf),"%d/10",masteryLevels[selectedClass]);caption(masteryText,buf);if(masteryText)text_colour133(masteryText,rank_colour133(masteryLevels[selectedClass]>0,masteryLevels[selectedClass],10));widget_visible(masteryFrame,masteryLevels[selectedClass]>0);widget_visible(masteryMaxFrame,masteryLevels[selectedClass]>=10);if(masteryClass!=selectedClass){image(masteryImage,masteryIconPath[selectedClass]);masteryClass=selectedClass;}tint(masteryImage,masteryLevels[selectedClass]>0||mastery_available()?&COL_NORMAL:&COL_DIM);tint(masteryFrame,&COL_NORMAL);
 _snprintf(buf,sizeof(buf),"%s\n%s",classes[selectedClass],masteryNames[selectedClass]);caption(masteryName110,buf);set_coord(masteryName110,u.mastery.x+ms+12,u.mastery.y+4,u.tree.w-ms-34,ms-4);
 widget_visible(masteryName110,0);
 for(int n=0,vi=0;n<SKILL_COUNT;n++){
  int used=n<skillCounts[selectedClass]&&!skillHidden81[selectedClass][n];
  int local=used?vi++:-1;
  int shown=used&&local<fit164;
  widget_visible(node[n],shown);nodeRect[n]=shown?cells164[local]:(Rect){0,0,0,0};if(!shown)continue;
  Rect r=nodeRect[n];rect_set(node[n],r);Rect icon110=btw_orbit_icon165(r),badge110=btw_orbit_badge165(r);int size=icon110.w,ix=icon110.x-r.x;
  set_coord(nodeFrame[n],ix,0,size,size);set_coord(nodeIcon[n],ix+2,2,size-4,size-4);set_coord(nodeBadge[n],badge110.x-r.x,badge110.y-r.y,badge110.w,badge110.h);set_coord(nodeText[n],0,0,badge110.w-1,badge110.h);font_height(nodeText[n],11);
  if(iconLoaded110[n]!=selectedClass){image(nodeIcon[n],skillIconPath[selectedClass][n]);iconLoaded110[n]=selectedClass;}int f=selectedNode==n;if(frameState[n]!=f){image(nodeFrame[n],f?"textures/btw_skills/square_selected.png":"textures/btw_skills/square.png");frameState[n]=f;}
  _snprintf(buf,sizeof(buf),"%d",levels[selectedClass][n]);caption(nodeText[n],buf);int known=learned(n),available=known||node_available(n);if(nodeText[n])text_colour133(nodeText[n],known?&COL_LEARNED_SAND:&COL_DIM);tint(nodeFrame[n],available?&COL_NORMAL:&COL_DIM);tint(nodeIcon[n],known?&COL_LEARNED_SAND:available?&COL_NORMAL:&COL_DIM);widget_alpha(node[n],available?1.f:.62f);
 }iconClass=selectedClass;
 set_coord(commonTitle110,u.common.x+10,u.common.y+2,u.common.w-20,17);
 for(int k=0,vi=0;k<COMMON_COUNT;k++){int shown=k!=2&&fit164>0;widget_visible(commonNode[k],shown);commonRect[k]=shown?commonCells[vi++]:(Rect){0,0,0,0};if(!shown)continue;rect_set(commonNode[k],commonRect[k]);Rect ci=btw_orbit_icon165(commonRect[k]),cb=btw_orbit_badge165(commonRect[k]);int cx=ci.x-commonRect[k].x;set_coord(commonFrame[k],cx,0,ci.w,ci.h);set_coord(commonIcon[k],cx+2,2,ci.w-4,ci.h-4);set_coord(commonBadge[k],cb.x-commonRect[k].x,cb.y-commonRect[k].y,cb.w,cb.h);set_coord(commonText[k],0,0,cb.w-1,cb.h);font_height(commonText[k],11);int f=selectedCommon==k;if(commonFrameState[k]!=f){image(commonFrame[k],f?"textures/btw_skills/square_selected.png":"textures/btw_skills/square.png");commonFrameState[k]=f;}int rank=k==3?sign_rank_display136():commonLevels[k],known=k==3?sign_known136():rank>0;_snprintf(buf,sizeof(buf),"%d",rank);caption(commonText[k],buf);if(commonText[k])text_colour133(commonText[k],known?&COL_LEARNED_SAND:&COL_DIM);int available=known||common_available(k);tint(commonFrame[k],available?&COL_NORMAL:&COL_DIM);tint(commonIcon[k],known?&COL_LEARNED_SAND:available?&COL_NORMAL:&COL_DIM);}
 lineCount=0;for(int i=0;i<LINE_COUNT;i++)if(widget_alive(lines[i]))widget_visible(lines[i],0);
 animate_aura();
 if(waiting&&GetTickCount64()-lastRequest>8000){caption(statusText,"Сервер не ответил. Повторите действие.");waiting=0;pendingAction=PEND_NONE;pointPending=0;serverReady=0;}
}

enum {PRESS_CLASS=2,PRESS_NODE=3,PRESS_BACK=4,PRESS_POINT=5,PRESS_MASTERY=6,PRESS_COMMON=7,PRESS_RESET=8,PRESS_NODE_UPGRADE=9};
typedef struct {void *widget;int kind,value;} FocusAction;
static FocusAction focus_action(void){
 FocusAction a={0,0,0};if(sfTabActive&&sfPane&&widget_alive(sfPane))return a;
 if(input_instance&&mouse_focus){
  void *w=mouse_focus(input_instance());
  for(int depth=0;w&&depth<18;depth++){
   for(int i=0;i<CLASS_COUNT;i++)if(w==classButton[i])return (FocusAction){classButton[i],PRESS_CLASS,i};
   for(int i=0;i<SKILL_COUNT;i++){if(skillHidden81[selectedClass][i]||nodeRect[i].w<=0)continue;if(w==nodeBadge[i]&&is_active_skill(i)&&levels[selectedClass][i]>0)return (FocusAction){node[i],PRESS_NODE_UPGRADE,i};if(w==node[i])return (FocusAction){node[i],PRESS_NODE,i};}
   for(int i=0;i<COMMON_COUNT;i++)if(i!=2&&w==commonNode[i])return (FocusAction){commonNode[i],PRESS_COMMON,i};
   if(w==masteryNode)return (FocusAction){masteryNode,PRESS_MASTERY,0};if(w==backButton)return (FocusAction){backButton,PRESS_BACK,0};if(w==pointButton)return (FocusAction){pointButton,PRESS_POINT,0};if(w==resetButton)return (FocusAction){resetButton,PRESS_RESET,0};if(w==pane)break;w=widget_parent?widget_parent(w):0;
  }
 }
 /* Robust fallback: MyGUI can focus a skin subwidget that is not in our parent chain.
    Hit-test the already-laid-out Skills geometry without installing any global input hook. */
 if(input_instance&&mouse_position&&paneRect.w>0&&paneRect.h>0){
  const NativePoint *p=mouse_position(input_instance());if(!p)return a;int x=p->x-paneRect.x-4,y=p->y-paneRect.y-4;
  if(btw_hit(pointRect,x,y,0))return (FocusAction){pointButton,PRESS_POINT,0};if(btw_hit(backRect,x,y,0))return (FocusAction){backButton,PRESS_BACK,0};if(btw_hit(resetRect,x,y,0))return (FocusAction){resetButton,PRESS_RESET,0};
  for(int i=0;i<CLASS_COUNT;i++)if(btw_hit(classRect[i],x,y,0))return (FocusAction){classButton[i],PRESS_CLASS,i};
  if(btw_hit(masteryRect,x,y,1))return (FocusAction){masteryNode,PRESS_MASTERY,0};
  for(int i=0;i<COMMON_COUNT;i++)if(i!=2&&btw_hit(commonRect[i],x,y,0))return (FocusAction){commonNode[i],PRESS_COMMON,i};
  for(int i=0;i<skillCounts[selectedClass];i++)if(!skillHidden81[selectedClass][i]&&btw_hit(nodeRect[i],x,y,0)){if(is_active_skill(i)&&levels[selectedClass][i]>0&&btw_hit(btw_orbit_badge165(nodeRect[i]),x,y,0))return (FocusAction){node[i],PRESS_NODE_UPGRADE,i};return (FocusAction){node[i],PRESS_NODE,i};}
 }
 return a;
}
static int focus_inside_round(FocusAction a){if(a.kind!=PRESS_MASTERY||!mouse_position)return 1;const NativePoint *p=mouse_position(input_instance());if(!p)return 1;const Rect *r=get_coord((char *)a.widget+8);if(!r)return 1;Rect q={absolute_left((char *)a.widget+8),absolute_top((char *)a.widget+8),r->w,r->h};return btw_hit(q,p->x,p->y,1);}
static void describe_focus(FocusAction a){if(a.kind==PRESS_NODE||a.kind==PRESS_NODE_UPGRADE)describe_node(a.value);else if(a.kind==PRESS_COMMON)describe_common(a.value);else if(a.kind==PRESS_MASTERY)describe_mastery();else if(a.kind==PRESS_POINT)describe_point();else if(a.kind==PRESS_CLASS)describe_class(a.value);else if(a.kind==PRESS_RESET)describe_reset();else describe_current();}
static void hover_refresh(int force){
 if(!active||sfTabActive||!widget_callable(description))return;
 FocusAction a=focus_action();if(!a.kind)return;
 static ULONGLONG lastPreview;
 ULONGLONG now=GetTickCount64();
 int changed=a.kind!=lastHoverKind||a.value!=lastHoverValue;
 if(!force&&!changed){
  if((a.kind!=PRESS_NODE&&a.kind!=PRESS_NODE_UPGRADE)||currentClass!=selectedClass+1||
     now-lastPreview<750||!preview_kind(selectedClass,a.value))return;
 }
 if(changed){char line[96];_snprintf(line,sizeof(line),"Description updated: kind=%d value=%d",a.kind,a.value);log_line(line);}
 lastHoverKind=a.kind;lastHoverValue=a.value;lastPreview=now;describe_focus(a);
}
static void select_tab(void *wm,int i){if(!wm||i<0||i>4)return;((void (*)(void *,int))(host+0xe6ef0))(wm,i);selectedNode=-1;selectedCommon=-1;selectedMastery=0;lastDraw=0;if(i==4){serverReady=0;waiting=0;pendingAction=PEND_NONE;quoteToken=0;pointPending=0;lastStatePoll=0;if(widget_alive(pane))request("sync",0,0);}}
static void show_missing(const char *reason,const int *cost){char buf[700]={0};_snprintf(buf,sizeof(buf),"%s",reason);if(cost){APPEND(buf,sizeof(buf),"\nТребуется / есть:");append_costs(buf,sizeof(buf),cost);}if(widget_callable(statusText))caption(statusText,buf);play_deny();}
static void commit_press(void *wm,int kind,int value){switch(kind){
 case PRESS_CLASS:sfTabActive=0;sfActive=0;if(sfPane&&widget_alive(sfPane))widget_visible(sfPane,0);selectedClass=value;selectedNode=-1;selectedCommon=-1;selectedMastery=0;lastDraw=0;describe_class(value);break;
 case PRESS_NODE:{selectedNode=value;selectedCommon=-1;selectedMastery=0;lastDraw=0;describe_node(value);const char *why=skill_block_reason(value);int lv=levels[selectedClass][value];if(skillDisabled[selectedClass][value]){if(widget_callable(statusText))caption(statusText,why);break;}
   /* Mage14 / Healer21 / Alchemist21: learned spell weaving opens hand assignments. */
   if(value==sf_weaving_node(selectedClass)&&sf_weaving_known(selectedClass)&&!waiting){if(sfServerReady&&sfHandProtocol==1&&!sfHandEnabled){show_missing("Сплетение требует 5-го уровня персонажа и V уровня навыка.",0);break;}if(sfGuiCreateState==0)create_spellforge_gui();sfTabActive=1;sfActive=1;sfPage=3;sfChooserScanning=0;if(!sfWaiting)sf_request("sync",0);break;}
   if(is_active_skill(value)&&!is_book_skill(value)&&lv>0&&class_is_current()&&!waiting)request("activate",selectedClass+1,value+1);else if(lv<skillMaxLevels[selectedClass][value]&&serverReady&&!waiting&&stateStatus!=27&&class_is_current())request("learn",selectedClass+1,value+1);else if(widget_callable(statusText)&&why)caption(statusText,why);break;}
 case PRESS_NODE_UPGRADE:{selectedNode=value;selectedCommon=-1;selectedMastery=0;lastDraw=0;int lv=levels[selectedClass][value],mx=skillMaxLevels[selectedClass][value];const char *why=skill_block_reason(value);if(skillDisabled[selectedClass][value]){if(widget_callable(statusText))caption(statusText,why);break;}if(lv<mx&&serverReady&&!waiting&&stateStatus!=27&&class_is_current())request("learn",selectedClass+1,value+1);else if(widget_callable(statusText)&&why)caption(statusText,why);break;}
 case PRESS_MASTERY:{selectedMastery=1;selectedNode=-1;selectedCommon=-1;lastDraw=0;describe_mastery();const char *why=mastery_block_reason();if(!why)request("mastery",selectedClass+1,0);else if(serverReady&&!waiting&&stateStatus!=27)request("mastery",selectedClass+1,0);else show_missing(why,0);break;}
 case PRESS_COMMON:{selectedCommon=value;selectedNode=-1;selectedMastery=0;lastDraw=0;describe_common(value);const char *why=common_block_reason(value);if(value==0){if(serverReady&&!waiting&&stateStatus!=27&&tradePay135==135&&commonLevels[0]<commonMax[0]&&commonCost[0][0]>0&&commonCost[0][0]<=2000000)request("common",1,0);else show_missing(why,(tradePay135==135&&commonLevels[0]<commonMax[0]&&commonCost[0][0]>0&&resources[0]<commonCost[0][0])?commonCost[0]:0);}else if(!why||(value!=3&&serverReady&&!waiting&&stateStatus!=27))request("common",value+1,0);else show_missing(why,(value!=3&&commonLevels[value]<commonMax[value]&&!costs_enough(commonCost[value]))?commonCost[value]:0);break;}
 case PRESS_BACK:
  active=sfActive=sfTabActive=0;
  if(*(int *)((char *)wm+0x2a0)==4)select_tab(wm,lastGameTab);
  
  if(pane)widget_visible(pane,0);
  if(sfPane)widget_visible(sfPane,0);
  break;
 case PRESS_POINT:describe_point();if(!serverReady){show_missing("Синхронизация с сервером…",0);break;}if(waiting){show_missing("Ожидание ответа сервера…",0);break;}request("point",0,0);break;
 case PRESS_RESET:{describe_reset();if(!costs_enough(resetCost)){show_missing("Недостаточно ресурсов для сброса навыков.",resetCost);break;}request("reset",currentClass,0);break;}
 }}
static int sf_point_widget(void *w){if(!w||!widget_alive(w)||!visible(w)||!input_instance||!mouse_position)return 0;const NativePoint *p=mouse_position(input_instance());if(!p)return 0;const Rect *r=get_coord((char *)w+8);if(!r)return 0;Rect q={absolute_left((char *)w+8),absolute_top((char *)w+8),r->w,r->h};return btw_hit(q,p->x,p->y,0);}
static int sf_widget_kind(void *w){
 if(!w)return 0;if(w==sfTabButton)return visible(w)?SF_TOGGLE:0;if(!sfTabActive)return 0;
 if(sfPage==3){if(w==sfHandRightButton)return SF_HAND_RIGHT;if(w==sfHandLeftButton)return SF_HAND_LEFT;if(w==sfHandRightClear)return SF_HAND_CLEAR_RIGHT;if(w==sfHandLeftClear)return SF_HAND_CLEAR_LEFT;if(w==sfHandClose)return SF_HAND_CLOSE;return 0;}
 if(w==sfPageButton)return SF_PAGE;if(w==sfProjMinus)return SF_PROJ_MINUS;if(w==sfProjPlus)return SF_PROJ_PLUS;if(w==sfSpreadMinus)return SF_SPREAD_MINUS;if(w==sfSpreadPlus)return SF_SPREAD_PLUS;if(w==sfSpeedMinus)return SF_SPEED_MINUS;if(w==sfSpeedPlus)return SF_SPEED_PLUS;if(w==sfReset)return SF_RESET;
 if(w==sfHomingButton)return SF_HOMING;if(w==sfRicMinus)return SF_RIC_MINUS;if(w==sfRicPlus)return SF_RIC_PLUS;if(w==sfSplitMinus)return SF_SPLIT_MINUS;if(w==sfSplitPlus)return SF_SPLIT_PLUS;if(w==sfChainMinus)return SF_CHAIN_MINUS;if(w==sfChainPlus)return SF_CHAIN_PLUS;if(w==sfCastMinus)return SF_CAST_MINUS;if(w==sfCastPlus)return SF_CAST_PLUS;if(w==sfDropButton)return SF_DROP;
 for(int i=0;i<6;i++)if(w==sfSpellChoice[i])return SF_SPELL_1+i;if(w==sfSpellPrev)return SF_SPELL_PREV;if(w==sfSpellNext)return SF_SPELL_NEXT;if(w==sfSpellBack)return SF_SPELL_BACK;return 0;
}
static int sf_focus_kind(void){
 if(!active||!sfTabButton||!widget_alive(sfTabButton))return 0;if(input_instance&&mouse_focus){void *w=mouse_focus(input_instance());for(int d=0;w&&d<12;d++){int k=sf_widget_kind(w);if(k)return k;if(w==pane)break;w=widget_parent?widget_parent(w):0;}}
 if(sf_point_widget(sfTabButton))return SF_TOGGLE;if(sfTabActive){if(sfPage==0){void *ws[]={sfPageButton,sfProjMinus,sfProjPlus,sfSpreadMinus,sfSpreadPlus,sfSpeedMinus,sfSpeedPlus,sfReset};for(unsigned i=0;i<sizeof(ws)/sizeof(ws[0]);i++)if(sf_point_widget(ws[i]))return sf_widget_kind(ws[i]);}else if(sfPage==1){void *ws[]={sfPageButton,sfHomingButton,sfRicMinus,sfRicPlus,sfSplitMinus,sfSplitPlus,sfChainMinus,sfChainPlus,sfCastMinus,sfCastPlus,sfDropButton};for(unsigned i=0;i<sizeof(ws)/sizeof(ws[0]);i++)if(sf_point_widget(ws[i]))return sf_widget_kind(ws[i]);}else if(sfPage==3){void *ws[]={sfHandRightButton,sfHandLeftButton,sfHandRightClear,sfHandLeftClear,sfHandClose};for(unsigned i=0;i<sizeof(ws)/sizeof(ws[0]);i++)if(sf_point_widget(ws[i]))return sf_widget_kind(ws[i]);}else{for(int i=0;i<6;i++)if(sf_point_widget(sfSpellChoice[i]))return SF_SPELL_1+i;void *ws[]={sfSpellPrev,sfSpellNext,sfSpellBack};for(unsigned i=0;i<sizeof(ws)/sizeof(ws[0]);i++)if(sf_point_widget(ws[i]))return sf_widget_kind(ws[i]);}}return 0;
}
static int sf_hand_commit(int kind){
 if(sfPage!=3&&sfPage!=4)return 0;
 if(!sfTabActive)return 1;
 if(kind==SF_HAND_CLOSE){sfTabActive=sfActive=0;return 1;}
 if(kind==SF_SPELL_BACK){sfPage=3;return 1;}
 if(!sf_weaving_known(selectedClass)||sfWaiting||!sfServerReady)return 1;
 if(!sfHandEnabled||sfHandProtocol!=1)return 1;
 if(kind==SF_HAND_RIGHT||kind==SF_HAND_LEFT){sfHandTarget=kind==SF_HAND_LEFT;if(sf_request("handpage",0))sfPage=4;return 1;}
 if(kind==SF_HAND_CLEAR_RIGHT||kind==SF_HAND_CLEAR_LEFT){sf_request(kind==SF_HAND_CLEAR_RIGHT?"handright":"handleft",0);return 1;}
 if(sfPage==4){
  if(kind==SF_SPELL_PREV&&sfHandPage>0)sf_request("handpage",sfHandPage-1);
  else if(kind==SF_SPELL_NEXT&&sfHandPage+1<sfHandPages)sf_request("handpage",sfHandPage+1);
  else if(kind>=SF_SPELL_1&&kind<=SF_SPELL_6){int slot=kind-SF_SPELL_1;
   if(sfHandIds[slot][0]&&cb_spell_is_regular_id(sfHandIds[slot])&&sf_request(sfHandTarget?"handleft":"handright",sfHandPage*6+slot+1))sfPage=3;
  }
 }
 return 1;
}
static void sf_commit(void *wm,int kind){
 (void)wm;if(sf_hand_commit(kind)){lastDraw=0;return;}if(kind==SF_TOGGLE){if(!serverReady||!class_is_current()||!sf_spellforge_class_supported(selectedClass)||levels[selectedClass][8]<=0)return;sfTabActive=!sfTabActive;sfActive=sfTabActive;lastDraw=0;if(sfTabActive){sfPage=0;if(!sfWaiting){sfLastPoll=0;sf_request("sync",0);}log_line("SPELLFORGE PANEL: toggle open.");}else{widget_visible(sfPane,0);log_line("SPELLFORGE PANEL: toggle closed.");}return;}
 if(sfTabActive&&sfPage==2&&kind==SF_SPELL_BACK){sfChooserScanning=0;sfPage=3;return;}
 if(!sfTabActive||!sfServerReady||sfWaiting)return;
 if(sfPage==2){if(selectedClass!=1||!sf_weaving_known(selectedClass))return;}else if(!sfEnabled)return;
 int target=0;
 switch(kind){
  case SF_PAGE:sfPage=sfPage==0?1:0;break;
  case SF_PROJ_MINUS:if(sfProjectiles>1){target=sfProjectiles-1;if(sf_request("proj",target))sfPendingProjectiles=target;}break;case SF_PROJ_PLUS:if(sfProjectiles<sfMaxProjectiles){target=sfProjectiles+1;if(sf_request("proj",target))sfPendingProjectiles=target;}break;
  case SF_SPREAD_MINUS:if(sfSpread>0){target=sfSpread-SF_SPREAD_STEP<0?0:sfSpread-SF_SPREAD_STEP;if(sf_request("spread",target))sfPendingSpread=target;}break;case SF_SPREAD_PLUS:if(sfSpread<SF_SPREAD_MAX){target=sfSpread+SF_SPREAD_STEP>SF_SPREAD_MAX?SF_SPREAD_MAX:sfSpread+SF_SPREAD_STEP;if(sf_request("spread",target))sfPendingSpread=target;}break;
  case SF_SPEED_MINUS:if(sfSpeed>75){target=sfSpeed-5;if(sf_request("speed",target))sfPendingSpeed=target;}break;case SF_SPEED_PLUS:if(sfSpeed<150){target=sfSpeed+5;if(sf_request("speed",target))sfPendingSpeed=target;}break;
  case SF_HOMING:sf_request("homing",sfHoming?0:1);break;case SF_RIC_MINUS:if(sfRicochet>0)sf_request("ricochet",sfRicochet-1);break;case SF_RIC_PLUS:if(sfRicochet<3)sf_request("ricochet",sfRicochet+1);break;
  case SF_SPLIT_MINUS:if(sfSplit>0)sf_request("split",sfSplit-1);break;case SF_SPLIT_PLUS:if(sfSplit<3)sf_request("split",sfSplit+1);break;case SF_CHAIN_MINUS:if(sfChain>0)sf_request("chain",sfChain-1);break;case SF_CHAIN_PLUS:if(sfChain<5)sf_request("chain",sfChain+1);break;
  case SF_CAST_MINUS:if(sfCastSpeed>100)sf_request("castspeed",sfCastSpeed-10);break;case SF_CAST_PLUS:if(sfCastSpeed<200)sf_request("castspeed",sfCastSpeed+10);break;case SF_DROP:sf_request("droptop",sfDropTop?0:1);break;
  case SF_SPELL_PREV:if(!sfChooserScanning&&sfSpellPage>0)sfSpellPage--;break;case SF_SPELL_NEXT:if(!sfChooserScanning&&sfSpellPage+1<sfSpellPages)sfSpellPage++;break;case SF_SPELL_BACK:sfChooserScanning=0;sfPage=3;break;
  case SF_SPELL_1:case SF_SPELL_2:case SF_SPELL_3:case SF_SPELL_4:case SF_SPELL_5:case SF_SPELL_6:{int slot=kind-SF_SPELL_1,idx=sfSpellPage*6+slot;if(!sfChooserScanning&&idx>=0&&idx<sfTargetCount&&sfTargetServerIndex[idx]>0){if(sf_request("secondary",sfTargetServerIndex[idx]))sfPage=3;}break;}
  case SF_RESET:if(sf_request("reset",0)){sfPendingProjectiles=1;sfPendingSpread=0;sfPendingSpeed=100;}break;
 }lastDraw=0;
}

static void sf_native_input(void *wm,int eventCode){
 int kind=sf_focus_kind();
 if(eventCode==2){
  sfPressedKind=kind;sfPressedWidget=kind?mouse_focus(input_instance()):0;
  if(kind==SF_TOGGLE&&sfTabIcon)image(sfTabIcon,"textures/btw_skills/spellforge_triangle_left_pressed.png");
  return;
 }
 if(eventCode==1){
  int pressed=sfPressedKind;sfPressedKind=0;sfPressedWidget=0;
  if(sfTabIcon)image(sfTabIcon,"textures/btw_skills/spellforge_triangle_left.png");
  if(pressed&&pressed==kind)sf_commit(wm,pressed);
  return;
 }
}

static void* (*skillsFindChild163)(void*,const NativeString*);
/* OpenMW implements HBox and AutoSizedButton in the EXE. The MyGUI base
 * and its cropped-rectangle interface can therefore use either vtable. */
static int inventory_skills_live163(void *widget){
 if(!readable(widget,2*sizeof(void*)))return 0;
 void **v=widget;
 uintptr_t first=(uintptr_t)v[0]-(uintptr_t)host;
 uintptr_t second=(uintptr_t)v[1]-(uintptr_t)host;
 return (gui_ptr(v[0])||(first>=0x786000u&&first<0x93f354u))&&
        (gui_ptr(v[1])||(second>=0x786000u&&second<0x93f354u));
}
static void *inventory_skills_named174(void *root,const char *full,size_t prefix,const char *suffix){
 char key[272];
 memcpy(key,full,prefix);
 memcpy(key+prefix,suffix,strlen(suffix)+1);
 NativeString name=borrowed(key);
 return skillsFindChild163(root,&name);
}
static void *inventory_skills_widget163(void *wm,int create){
 void *root=window(wm,GUI_INVENTORY);
 if(!skillsWidgetName162||!skillsFindChild163||!inventory_skills_live163(root)||!visible(root))return 0;
 const NativeString *n=skillsWidgetName162(root);
 if(!readable(n,sizeof(*n))||n->size<5||n->size>240||n->capacity<n->size)return 0;
 const char *full=n->capacity<16?n->data.small:n->data.heap;
 size_t prefix=n->size-5;
 if(!readable(full,(size_t)n->size)||memcmp(full+prefix,"_Main",5))return 0;
 void *button=inventory_skills_named174(root,full,prefix,"BTWInventorySkills162");
 if(!inventory_skills_live163(button)){
  NativeString fallback=borrowed("BTWInventorySkillsNative");
  button=skillsFindChild163(root,&fallback);
  if(!inventory_skills_live163(button)&&create){
   void *categories=inventory_skills_named174(root,full,prefix,"Categories");
   if(inventory_skills_live163(categories)){
    button=make(categories,"AutoSizedButton","MW_Button","BTWInventorySkillsNative",0,0,60,24);
    if(inventory_skills_live163(button))caption(button,"Навыки");
   }
  }
 }
 if(!inventory_skills_live163(button))return 0;
 if(create&&!visible(button))widget_visible(button,1);
 return visible(button)?button:0;
}

#include "inventory_modules190.h"

enum { SKILLS_LAUNCH=1, SKILLS_BACK, SKILLS_MOVE, SKILLS_RESIZE };
static struct { Rect bounds; int x,y; } skillsDrag174;

static int skills_has_focus174(void *widget){
 if(!widget)return 0;
 void *focus=mouse_focus(input_instance());
 for(int depth=0;depth<20&&inventory_skills_live163(focus);depth++,focus=widget_parent(focus))
  if(focus==widget)return 1;
 return 0;
}
static int skills_hits174(void *widget,int x,int y){
 if(!skills_has_focus174(widget))return 0;
 const Rect *size=get_coord((char*)widget+8);
 if(!size)return 0;
 Rect bounds={absolute_left((char*)widget+8),absolute_top((char*)widget+8),size->w,size->h};
 return btw_hit(bounds,x,y,0);
}
static int skills_click_target174(void *wm,int x,int y){
 if(active&&widget_alive(pane)&&visible(pane)){
  if(widget_alive(backButton)&&visible(backButton)&&skills_hits174(backButton,x,y))return SKILLS_BACK;
  if(skills_has_focus174(pane)){
   int px=x-paneRect.x,py=y-paneRect.y;
   if(px>=4&&px<paneRect.w-325&&py>=4&&py<40)return SKILLS_MOVE;
   if(px>=paneRect.w-14&&px<paneRect.w&&py>=paneRect.h-14&&py<paneRect.h)return SKILLS_RESIZE;
  }
 }
 return skills_hits174(inventory_skills_widget163(wm,0),x,y)?SKILLS_LAUNCH:0;
}
static void skills_update_drag174(int action,int x,int y){
 int vw=view_width(gui_instance()),vh=view_height(gui_instance());
 if(vw<640||vh<480)return;
 Rect r=skillsDrag174.bounds;
 if(action==SKILLS_MOVE){
  r.x=gui_cfg_clamp170(r.x+x-skillsDrag174.x,0,vw-r.w);
  r.y=gui_cfg_clamp170(r.y+y-skillsDrag174.y,0,vh-r.h);
 }else{
  r.w=gui_cfg_clamp170(r.w+x-skillsDrag174.x,mini(760,r.w),vw-r.x);
  r.h=gui_cfg_clamp170(r.h+y-skillsDrag174.y,mini(520,r.h),vh-r.y);
 }
 if(!gui_cfg_equal170(r,skills_geometry174(vw,vh)))
  gui_cfg_spellforge_changed170(r,vw,vh,GetTickCount64());
}
static int skills_input174(void *wm,int pressed,int x,int y){
 int hit=skills_click_target174(wm,x,y);
 if(pressed){
  skillsPressed162=hit;
  if(hit==SKILLS_MOVE||hit==SKILLS_RESIZE){
   skillsDrag174.bounds=paneRect;skillsDrag174.x=x;skillsDrag174.y=y;
  }
  return hit!=0;
 }
 int action=skillsPressed162;
 skillsPressed162=0;
 if(action==SKILLS_MOVE||action==SKILLS_RESIZE){
  if(active)skills_update_drag174(action,x,y);
 }else if(action&&hit==action){
  if(action==SKILLS_BACK)commit_press(wm,PRESS_BACK,0);
  else if(!active)select_tab(wm,4);
 }
 return action!=0;
}
static void gui_cfg_frame170(ULONGLONG now,int force);
/* The existing MyGUI input hook and the native input callback both use the
 * actual inventory widget, including clicks on its caption. */
int BTWSkills_LaunchInput163(int pressed,int x,int y){
 if(!BTWCore_IsReady()||!enabled||(uiThread&&GetCurrentThreadId()!=uiThread)||!input_instance)return 0;
 if(is_modal(input_instance())){skillsPressed162=0;return 0;}
 void *wm=manager();
 if(!wm||((int(*)(void*))(host+0xe01b0))(wm)!=2)return 0;
 if(!pressed)gui_cfg_frame170(GetTickCount64(),0);
 return skills_input174(wm,pressed,x,y);
}
int BTWShop_HasMouseInput163(void);
static void native_input(int eventCode){
 if(is_modal&&is_modal(input_instance())){skillsPressed162=0;return;}
 void *wm=manager();if(!wm)return;
 if(!BTWShop_HasMouseInput163()&&(eventCode==1||eventCode==2)&&
    ((int(*)(void*))(host+0xe01b0))(wm)==2){
  if(eventCode==1)gui_cfg_frame170(GetTickCount64(),0);
  const NativePoint *mouse=mouse_position(input_instance());
  if(mouse&&skills_input174(wm,eventCode==2,mouse->x,mouse->y))return;
 }
 if(!active||!pane||!widget_alive(pane)||!visible(pane))return;int sfk=sf_focus_kind();if(sfk||sfPressedKind){sf_native_input(wm,eventCode);return;}FocusAction a=focus_action();hover_refresh(0);if(eventCode==2){lastDraw=0;pressedWidget=a.widget;pressedKind=a.kind;pressedValue=a.value;if(a.kind==PRESS_POINT&&widget_alive(pointIcon)){image(pointIcon,"textures/btw_skills/learn_point_pressed.png");pointTextureState=2;}return;}if(eventCode==1){void *pw=pressedWidget;int pk=pressedKind,pv=pressedValue;pressedWidget=0;pressedKind=0;if(pk==PRESS_POINT)pointTextureState=-1;if(pk&&a.widget==pw&&a.kind==pk&&a.value==pv&&focus_inside_round(a)){if(pk==PRESS_POINT)log_line("Input: point icon click accepted");if(wm)commit_press(wm,pk,pv);}lastDraw=0;hover_refresh(1);return;}if(eventCode==3)hover_refresh(1);
}

void BTWSpellforge_SetTimeVeil(unsigned durationMs);
static void poll_gladiator_time_veil(void *world)
{
    static void *lastWorld;
    static int lastSequence;
    static ULONGLONG nextPoll;
    ULONGLONG now = GetTickCount64();
    if (world != lastWorld) {
        lastWorld = world;
        nextPoll = 0;
        BTWSpellforge_SetTimeVeil(0);
    }
    if (!world || now < nextPoll)
        return;
    nextPoll = now + 150;
    int sequence, milliseconds;
    if (!global("btw_gladiator_veil_seq", &sequence)) {
        lastSequence = 0;
        BTWSpellforge_SetTimeVeil(0);
        return;
    }
    if (sequence == lastSequence || !global("btw_gladiator_veil_ms", &milliseconds))
        return;
    lastSequence = sequence;
    BTWSpellforge_SetTimeVeil(milliseconds >= 0 && milliseconds <= 12000 ?
        (unsigned)milliseconds : 0);
}

static void native_service(void);
static void CALLBACK ui_timer_proc(HWND hwnd,UINT msg,UINT_PTR id,DWORD tick){(void)hwnd;(void)msg;(void)id;(void)tick;if(enabled&&uiThread&&uiThread==GetCurrentThreadId())native_service();}

static void native_service(void){
 if(!BTWCore_IsReady()||!enabled|| (uiThread&&uiThread!=GetCurrentThreadId()) || busy)return;
 if(!uiThread)uiThread=GetCurrentThreadId();busy=1;BTWCore_Tick();
 void *world=current_world(),*wm=manager();
 sf_consume_world_changed(world);
 poll_gladiator_time_veil(world);
 if(world!=sfProjectileWorld182)sf_projectile_context182(world,sf_projectile_manager182(world));
 if(!world||!wm){sf_brutal_clear225();if(sessionWorld||ownerManager)invalidate_gui_refs();sessionWorld=ownerManager=0;busy=0;return;}
 if((sessionWorld&&sessionWorld!=world)||(ownerManager&&ownerManager!=wm))invalidate_gui_refs();sessionWorld=world;ownerManager=wm;
 /* Auth/relearn/reset replies also update hand assignments while the UI is closed. */
 poll_state();sf_poll_state();sf_stealth_poll_client();
 sign_poll136(0);
 if(sfWaiting&&GetTickCount64()-sfLastRequest>5000){sfWaiting=0;sfStatusCode=2;}
 int mode=((int (*)(void *))(host+0xe01b0))(wm);
 int inventoryModulesShown190=mode==2&&!is_modal(input_instance())&&!((unsigned char (*)(void *))(host+0xe3250))(wm);
 if(inventoryModulesShown190)inventory_skills_widget163(wm,1);
 inventory_modules190(wm,inventoryModulesShown190);
 if(is_modal(input_instance())){skillsPressed162=0;int skillsWasVisible=pane&&widget_alive(pane)&&visible(pane);int sfWasVisible=sfPane&&widget_alive(sfPane)&&visible(sfPane);if(pane&&widget_alive(pane)){widget_visible(pane,skillsWasVisible?1:0);if(skillsWasVisible)widget_alpha(pane,.38f);}if(sfPane&&widget_alive(sfPane)){widget_visible(sfPane,sfWasVisible?1:0);if(sfWasVisible)widget_alpha(sfPane,.38f);}if(sfTabButton&&widget_alive(sfTabButton))widget_visible(sfTabButton,0);pressedWidget=0;pressedKind=0;sfPressedWidget=0;sfPressedKind=0;poll_state();sf_poll_state();busy=0;return;}
 if(pane&&widget_alive(pane))widget_alpha(pane,1.f);if(sfPane&&widget_alive(sfPane))widget_alpha(sfPane,1.f);
 if(mode!=2){if(sfPane&&widget_alive(sfPane))widget_visible(sfPane,0);if(sfTabButton&&widget_alive(sfTabButton))widget_visible(sfTabButton,0);if(pane&&widget_alive(pane))widget_visible(pane,0);sfTabActive=0;sfActive=active=skillsPressed162=0;if(*(int *)((char *)wm+0x2a0)==4)*(int *)((char *)wm+0x2a0)=lastGameTab;lastSelected=-1;busy=0;return;}
 if(((unsigned char (*)(void *))(host+0xe3250))(wm)){if(sfPane&&widget_alive(sfPane))widget_visible(sfPane,0);if(sfTabButton&&widget_alive(sfTabButton))widget_visible(sfTabButton,0);if(pane&&widget_alive(pane))widget_visible(pane,0);sfTabActive=0;sfActive=active=skillsPressed162=0;busy=0;return;}
 int selected=*(int *)((char *)wm+0x2a0);if(selected<0||selected>4){if(sfPane&&widget_alive(sfPane))widget_visible(sfPane,0);if(sfTabButton&&widget_alive(sfTabButton))widget_visible(sfTabButton,0);if(pane&&widget_alive(pane))widget_visible(pane,0);sfTabActive=0;sfActive=active=0;lastSelected=selected;busy=0;return;}
 active=selected==4;
 if(!active)lastGameTab=selected;
 int openingSkills=active&&lastSelected!=4;lastSelected=selected;
 if(!active){if(pane&&widget_alive(pane))widget_visible(pane,0);if(sfPane&&widget_alive(sfPane))widget_visible(sfPane,0);if(sfTabButton&&widget_alive(sfTabButton))widget_visible(sfTabButton,0);sfActive=0;sfTabActive=0;busy=0;return;}
 if(openingSkills){serverReady=0;waiting=0;lastStatePoll=0;lastSync=GetTickCount64();request("sync",0,0);sfLastPoll=0;sf_request("sync",0);lastDraw=lastAuraDraw=0;lastHoverKind=-1;}
 poll_state();sf_poll_state();
 if(sfChooserScanning&&!sfWaiting&&sfScanNextPage>sfServerSpellPage&&sfScanNextPage<sfServerSpellPages)sf_request("spellpage",sfScanNextPage);
 if(!serverReady&&!waiting&&GetTickCount64()-lastSync>2000){lastSync=GetTickCount64();request("sync",0,0);}
 if(skillsPressed162==SKILLS_MOVE||skillsPressed162==SKILLS_RESIZE){
  const NativePoint *mouse=mouse_position(input_instance());
  if(mouse)skills_update_drag174(skillsPressed162,mouse->x,mouse->y);
 }
 if(openingSkills)sign_poll136(1);layout(wm);spellforge_layout(wm,0);hover_refresh(0);
 busy=0;
}

int BTWGuiPreference175(int key,int fallback){
 if((unsigned)key>=GUI_PREF_COUNT||!guiCfg170.prefs[key].ready)return fallback;
 return guiCfg170.prefs[key].desired;
}
void BTWSetGuiPreference175(int key,int shown){
 if((unsigned)key<GUI_PREF_COUNT&&(!uiThread||uiThread==GetCurrentThreadId()))
  gui_cfg_pref_change175(key,shown,GetTickCount64());
}

static void (*guiCoordOriginal181)(void*,void*);
static void (*guiSetBool181)(const NativeString*,const NativeString*,unsigned char);
static void (*guiSetFloat181)(const NativeString*,const NativeString*,float);
static int sig_at(unsigned rva,const unsigned char *sig,size_t n);
#include "view_distance212.h"
static int restoringMap181;

static int quick_access_mode181(void *wm){
 int mode=((int(*)(void*))(host+0xe01b0u))(wm);
 return mode==0||mode==2;
}
static void *quick_access_root175(void *wm){
 if(!wm)return 0;
 void *layout=*(void **)((char *)wm+0x190);
 void *root=readable(layout,16)?*(void **)((char *)layout+8):0;
 return inventory_skills_live163(root)?root:0;
}
static void quick_access_show181(void *wm,void *root,int shown){
 if(visible(root)==shown)return;
 if(shown){
  SfPtr player={0};
  if(!sf_world_player_ptr(&player)||!player.mCell)return;
 }
 void *layout=*(void **)((char *)wm+0x190);
 void **vtable=*(void ***)layout;
 /* WindowBase::setVisible also refreshes the assigned quick slots on open. */
 if(readable(vtable,16))((void(*)(void*,unsigned char))vtable[1])(layout,(unsigned char)shown);
}
static void quick_access_update181(void *wm){
 if(!wm||!guiCfg170.prefs[GUI_QUICK_ACCESS].ready)return;
 if(!quick_access_mode181(wm)||is_modal(input_instance()))return;
 void *root=quick_access_root175(wm);
 if(!root)return;
 int shown=guiCfg170.prefs[GUI_QUICK_ACCESS].desired;
 quick_access_show181(wm,root,shown);
}
static void quick_access_setting181(int shown){
 if(!guiSetBool181)return;
 NativeString key=borrowed("btw quick access visible"),section=borrowed("GUI");
 guiSetBool181(&key,&section,(unsigned char)shown);
}
int BTWQuickAccessF1175(int repeat){
 if(!enabled||!BTWCore_IsReady()||(uiThread&&uiThread!=GetCurrentThreadId())||!current_world())return 0;
 void *wm=manager(),*root=quick_access_root175(wm);
 if(!root||is_modal(input_instance()))return 0;
 if(!quick_access_mode181(wm))return 0;
 if(repeat)return 1;
 ULONGLONG now=GetTickCount64();
 gui_cfg_file_tick170(now,0,1);
 int shown=!BTWGuiPreference175(GUI_QUICK_ACCESS,visible(root));
 BTWSetGuiPreference175(GUI_QUICK_ACCESS,shown);
 quick_access_setting181(shown);
 quick_access_show181(wm,root,shown);
 return 1;
}

static void gui_native_window183(int id,Rect desired){
 if(!guiSetFloat181)return;
 NativeString section=borrowed("Windows");
 for(int i=0;i<4;i++){
  char name[32];_snprintf(name,sizeof(name),"%s %c",guiCfgNames170[id],"xywh"[i]);
  NativeString key=borrowed(name);
  guiSetFloat181(&key,&section,(float)*gui_cfg_component170(&desired,i)/(float)GUI_CFG_UNIT);
 }
}
static void gui_window_coord181(void *wm,void *sender){
 guiCoordOriginal181(wm,sender);
 if(!enabled||restoringMap181||(uiThread&&uiThread!=GetCurrentThreadId()))return;
 if(!inventory_skills_live163(sender))return;
 const Rect *coord=get_coord((char*)sender+8);
 if(!coord)return;
 for(int i=0;i<GUI_STOCK_WINDOW_COUNT;i++)if(sender==window(wm,i)){
  gui_cfg_coord_changed183(i,*coord,view_width(gui_instance()),view_height(gui_instance()),GetTickCount64());break;
 }
}

/* Keep the native settings cache and the active user file in agreement. */
static void gui_cfg_frame170(ULONGLONG now,int force){
 static void *lastManager;
 static int loggedBefore,quickMirrored,lastQuick;
 void *wm=manager();
 int inWorld=wm&&current_world();
 int logged=inWorld&&skills_logged183();
 if(!logged||!loggedBefore||wm!=lastManager){
  quickMirrored=0;
  if(logged){
   guiCfg170.readAt=0;
   for(int i=0;i<GUI_STOCK_WINDOW_COUNT;i++)guiCfg170.windows[i].apply=1;
  }
 }
 loggedBefore=logged;lastManager=logged?wm:0;
 if(force){gui_cfg_file_tick170(now,1,logged);return;}
 if(!inWorld)return;
 gui_cfg_file_tick170(now,0,1);
 if(!logged)return;
 if(guiCfg170.prefs[GUI_QUICK_ACCESS].ready){
  int shown=guiCfg170.prefs[GUI_QUICK_ACCESS].desired;
  if(!quickMirrored||lastQuick!=shown){quick_access_setting181(shown);lastQuick=shown;quickMirrored=1;}
 }
 int vw=view_width(gui_instance()),vh=view_height(gui_instance());
 if(vw<40||vh<40)return;
 int mode=((int(*)(void*))(host+0xe01b0u))(wm);
 int monitor=mode==2&&!((unsigned char(*)(void*))(host+0xe3250u))(wm)&&!is_modal(input_instance());
 for(int i=0;i<GUI_STOCK_WINDOW_COUNT;i++){
  GuiCfgWindow170 *saved=&guiCfg170.windows[i];
  void *widget=window(wm,i);
  if(!inventory_skills_live163(widget)){saved->widget=0;continue;}
  int seed=saved->ready&&(saved->apply||saved->widget!=widget||saved->viewWidth!=vw||saved->viewHeight!=vh);
  if(seed){
   gui_native_window183(i,saved->desired);
   restoringMap181=1;gui_cfg_restore183(i,widget,vw,vh);restoringMap181=0;
   saved->apply=0;saved->widget=widget;saved->viewWidth=vw;saved->viewHeight=vh;
  }else if(i==GUI_MAP&&guiCoordOriginal181){
   restoringMap181=1;gui_cfg_restore183(i,widget,vw,vh);restoringMap181=0;
  }
  if(!guiCoordOriginal181&&monitor&&visible(widget))gui_cfg_observe170(i,widget,vw,vh,now);
 }
}
void BTWSkills_UIFrame121(void){
 static ULONGLONG lastFrame;
 if(!enabled||!BTWCore_IsReady()||(uiThread&&uiThread!=GetCurrentThreadId()))return;
 quick_access_update181(manager());
 ULONGLONG now=GetTickCount64();if(lastFrame&&now-lastFrame<70)return;
 lastFrame=now;view_initialize212();gui_cfg_frame170(now,0);quick_access_update181(manager());native_service();
}
void BTWSkills_GuiCfgFlush170(void){
 if(!enabled||!uiThread||uiThread!=GetCurrentThreadId())return;
 gui_cfg_frame170(GetTickCount64(),1);
}

#define RESOLVE(var,name) do{FARPROC resolved=GetProcAddress(gui,name);memcpy(&var,&resolved,sizeof(var));if(!var){log_line("Missing MyGUI export: " name);return 0;}}while(0)
static int resolve_gui(HMODULE gui){RESOLVE(text_colour133,"?setTextColour@TextBox@MyGUI@@UEAAXAEBUColour@2@@Z");RESOLVE(is_modal,"?isModalAny@InputManager@MyGUI@@QEBA_NXZ");RESOLVE(edit_font,"?setFontHeight@EditBox@MyGUI@@UEAAXH@Z");RESOLVE(edit_align,"?setTextAlign@EditBox@MyGUI@@UEAAXUAlign@2@@Z");RESOLVE(edit_caption,"?setCaption@EditBox@MyGUI@@UEAAXAEBVUString@2@@Z");RESOLVE(edit_readonly,"?setEditReadOnly@EditBox@MyGUI@@QEAAX_N@Z");RESOLVE(edit_multiline,"?setEditMultiLine@EditBox@MyGUI@@QEAAX_N@Z");RESOLVE(edit_wrap,"?setEditWordWrap@EditBox@MyGUI@@QEAAX_N@Z");RESOLVE(edit_colour,"?setTextColour@EditBox@MyGUI@@UEAAXAEBUColour@2@@Z");RESOLVE(widget_alpha,"?setAlpha@Widget@MyGUI@@QEAAXM@Z");RESOLVE(widget_colour,"?setColour@Widget@MyGUI@@QEAAXAEBUColour@2@@Z");RESOLVE(progress_range,"?setProgressRange@ProgressBar@MyGUI@@QEAAX_K@Z");RESOLVE(progress_pos,"?setProgressPosition@ProgressBar@MyGUI@@QEAAX_K@Z");RESOLVE(gui_instance,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");RESOLVE(create_root,"?createWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@00@Z");RESOLVE(create_widget,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");RESOLVE(widget_visible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");RESOLVE(button_selected,"?setStateSelected@Button@MyGUI@@QEAAX_N@Z");RESOLVE(visible,"?getVisible@Widget@MyGUI@@QEBA_NXZ");RESOLVE(set_coord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");RESOLVE(font_height,"?setFontHeight@TextBox@MyGUI@@UEAAXH@Z");RESOLVE(text_align,"?setTextAlign@TextBox@MyGUI@@UEAAXUAlign@2@@Z");RESOLVE(ustring_ctor,"??0UString@MyGUI@@QEAA@PEBD@Z");RESOLVE(ustring_dtor,"??1UString@MyGUI@@QEAA@XZ");RESOLVE(text_caption,"?setCaption@TextBox@MyGUI@@UEAAXAEBVUString@2@@Z");RESOLVE(image_texture,"?setImageTexture@ImageBox@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");RESOLVE(image_coord,"?setImageCoord@ImageBox@MyGUI@@QEAAXAEBU?$TCoord@H@types@2@@Z");RESOLVE(get_coord,"?getCoord@ICroppedRectangle@MyGUI@@QEBAAEBU?$TCoord@H@types@2@XZ");RESOLVE(absolute_left,"?getAbsoluteLeft@ICroppedRectangle@MyGUI@@QEBAHXZ");RESOLVE(absolute_top,"?getAbsoluteTop@ICroppedRectangle@MyGUI@@QEBAHXZ");RESOLVE(view_width,"?getViewWidth@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");RESOLVE(view_height,"?getViewHeight@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");RESOLVE(widget_enabled,"?setEnabled@Widget@MyGUI@@UEAAX_N@Z");RESOLVE(input_instance,"?getInstance@InputManager@MyGUI@@SAAEAV12@XZ");RESOLVE(mouse_focus,"?getMouseFocusWidget@InputManager@MyGUI@@QEBAPEAVWidget@2@XZ");RESOLVE(mouse_position,"?getMousePosition@InputManager@MyGUI@@QEBAAEBU?$TPoint@H@types@2@XZ");RESOLVE(widget_parent,"?getParent@Widget@MyGUI@@QEBAPEAV12@XZ");FARPROC nameFn=GetProcAddress(gui,"?getName@Widget@MyGUI@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 FARPROC propFn=GetProcAddress(gui,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
 RESOLVE(descScroll164,"?setVScrollPosition@EditBox@MyGUI@@QEAAX_K@Z");
 RESOLVE(descLimit164,"?setMaxTextLength@EditBox@MyGUI@@QEAAX_K@Z");
 RESOLVE(descVBar164,"?setVisibleVScroll@EditBox@MyGUI@@QEAAX_N@Z");
 RESOLVE(descriptionWide211,"??0UString@MyGUI@@QEAA@PEB_W@Z");
 FARPROC masteryFn=GetProcAddress(gui,"?setCaptionWithReplacing@TextBox@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 memcpy(&masteryCaption207,&masteryFn,sizeof(masteryCaption207));
 FARPROC findFn=GetProcAddress(gui,"?findWidget@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 memcpy(&skillsFindChild163,&findFn,sizeof(findFn));memcpy(&skillsWidgetName162,&nameFn,sizeof(nameFn));memcpy(&skillsProperty162,&propFn,sizeof(propFn));return 1;}

static const unsigned char expected_exe[32]=BTW_HOST_SHA256_BYTES;
static const unsigned char expected_gui[32]={0xf9,0x61,0xea,0x0c,0x48,0x3d,0x00,0xe6,0x69,0x79,0xd4,0xb0,0xbb,0x63,0x00,0x15,0x07,0xb7,0x58,0xe8,0x6b,0xff,0x17,0x34,0x64,0x4d,0x04,0xbb,0x88,0x8c,0xef,0xd7};
static int sha256_file(HMODULE module,const unsigned char expected[32]){wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(module,path,MAX_PATH);if(!n||n>=MAX_PATH)return 0;HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);if(f==INVALID_HANDLE_VALUE)return 0;DWORD size=GetFileSize(f,0),read=0;unsigned char *data=0;int ok=0;if(size&&size<64*1024*1024&&(data=HeapAlloc(GetProcessHeap(),0,size))){if(ReadFile(f,data,size,&read,0)&&read==size){BCRYPT_ALG_HANDLE a=0;BCRYPT_HASH_HANDLE h=0;DWORD os=0,res=0;PUCHAR obj=0;unsigned char digest[32];if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,0,0)>=0&&BCryptGetProperty(a,BCRYPT_OBJECT_LENGTH,(PUCHAR)&os,sizeof(os),&res,0)>=0&&(obj=HeapAlloc(GetProcessHeap(),0,os))&&BCryptCreateHash(a,&h,obj,os,0,0,0)>=0&&BCryptHashData(h,data,size,0)>=0&&BCryptFinishHash(h,digest,32,0)>=0&&!memcmp(digest,expected,32))ok=1;if(h)BCryptDestroyHash(h);if(obj)HeapFree(GetProcessHeap(),0,obj);if(a)BCryptCloseAlgorithmProvider(a,0);}HeapFree(GetProcessHeap(),0,data);}CloseHandle(f);return ok;}

static int sig_at(unsigned int rva,const unsigned char *sig,size_t n){return readable(host+rva,n)&&!memcmp(host+rva,sig,n);}
static int supported_five_tab_exe(void){
 static const unsigned char stub1[]={0x56,0x57,0x48,0x83,0xec,0x28,0xb9,0xc8,0x00,0x00,0x00};
 static const unsigned char stub2[]={0x56,0x57,0x48,0x83,0xec,0x28,0xb9,0xc8,0x00,0x00,0x00};
 static const unsigned char selectMax[]={0x83,0xfa,0x04};
 static const unsigned char validateMax[]={0x83,0xf8,0x04};
 static const unsigned char scanCount[]={0x48,0x83,0xf9,0x05};
 static const unsigned char magicPrologue[]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char castPrologue[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char startPrologue[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char animPrologue[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xd8};
 static const unsigned char movePrologue[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55};
 static const unsigned char hitsPrologue[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48,0x89,0x78,0x20};
 return sig_at(0xa66000u,stub1,sizeof(stub1))&&sig_at(0xa66300u,stub2,sizeof(stub2))&&
        sig_at(0x0e6ef0u,selectMax,sizeof(selectMax))&&sig_at(0x0ea02eu,validateMax,sizeof(validateMax))&&
        sig_at(0x0ea05eu,scanCount,sizeof(scanCount))&&sig_at(SF_MAGIC_BOLT_RVA,magicPrologue,sizeof(magicPrologue))&&
        sig_at(SF_PROCESS_CAST_RVA,castPrologue,sizeof(castPrologue))&&sig_at(SF_START_SPELL_CAST_RVA,startPrologue,sizeof(startPrologue))&&sig_at(SF_ANIM_PLAY_RVA,animPrologue,sizeof(animPrologue))&&sig_at(SF_MOVE_MAGIC_RVA,movePrologue,sizeof(movePrologue))&&sig_at(SF_PROCESS_HITS_RVA,hitsPrologue,sizeof(hitsPrologue));
}
static void enemy_hud_install181(void);
static void gui_cfg_install181(void){
 static const unsigned char coord[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
 static const unsigned char boolean[]={0x40,0x53,0x56,0x57,0x48,0x83,0xec,0x60};
 static const unsigned char fraction[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x57,0x41,0x56};
 if(sig_at(0x4aa250u,boolean,sizeof(boolean)))guiSetBool181=(void*)(host+0x4aa250u);
 if(sig_at(0x4aa330u,fraction,sizeof(fraction)))guiSetFloat181=(void*)(host+0x4aa330u);
 view_probe212();
 if(!sig_at(0xe4250u,coord,sizeof(coord)))return;
 void *tr=sf_make_trampoline(host+0xe4250u,sizeof(coord));
 if(!tr)return;
 guiCoordOriginal181=tr;
 if(!sf_patch_jump(host+0xe4250u,sizeof(coord),(void*)gui_window_coord181)){
  guiCoordOriginal181=0;VirtualFree(tr,0,0x8000u);
 }
}
static int looks_like_six_tab_exe(void){
 static const unsigned char stub6[]={0x56,0x57,0x48,0x83,0xec,0x28,0xb9,0xf0,0x00,0x00,0x00};
 static const unsigned char select6[]={0x83,0xfa,0x05};
 static const unsigned char validate6[]={0x83,0xf8,0x05};
 static const unsigned char scan6[]={0x48,0x83,0xf9,0x06};
 return sig_at(0xa66000u,stub6,sizeof(stub6))||sig_at(0x0e6ef0u,select6,sizeof(select6))||
        sig_at(0x0ea02eu,validate6,sizeof(validate6))||sig_at(0x0ea05eu,scan6,sizeof(scan6));
}
static void log_current_exe_path(void){
 wchar_t w[MAX_PATH];char u[MAX_PATH*3],line[MAX_PATH*3+32];DWORD n=GetModuleFileNameW(0,w,MAX_PATH);if(!n||n>=MAX_PATH)return;
 if(!WideCharToMultiByte(CP_UTF8,0,w,-1,u,sizeof(u),0,0))return;_snprintf(line,sizeof(line),"EXE PATH: %s",u);log_line(line);
}

static DWORD WINAPI worker(void *unused){(void)unused;
 host=(unsigned char *)GetModuleHandleW(0);
 DWORD n=GetModuleFileNameW(0,logpath,MAX_PATH);if(!n||n>=MAX_PATH)return 0;
 wchar_t *slash=wcsrchr(logpath,L'\\');if(!slash)return 0;slash[1]=0;if(wcslen(logpath)>MAX_PATH-80)return 0;
 wchar_t baseDir[MAX_PATH];wcscpy(baseDir,logpath);
 wcscpy(dodgeSoundPath77,baseDir);wcscat(dodgeSoundPath77,L"Data Files\\sound\\btw_skills\\dodge77.wav");
 /* Diagnostics starts before INI parsing and MyGUI resolution. */
 wcscpy(logpath,L"NUL");log_line("BOOT: BTWSkills RC12.24.1 two-ring skill tree / independent hand chooser worker entered.");sfBootstrapLogged=1;
 wcscpy(iniPath,baseDir);wcscat(iniPath,L"BTWCore.ini");
 denySound=GetPrivateProfileIntW(L"UI",L"DenySound",1,iniPath)!=0;learnSound=GetPrivateProfileIntW(L"UI",L"LearnSound",1,iniPath)!=0;sfNetReplication=GetPrivateProfileIntW(L"Spellforge",L"NetworkReplication",1,iniPath)!=0;sfVerboseRuntimeLog=GetPrivateProfileIntW(L"Diagnostics",L"VerboseRuntimeLog",0,iniPath)!=0;
 for(int c=0;c<CLASS_COUNT;c++)for(int j=0;j<SKILL_COUNT;j++){wchar_t key[32],fallback[MAX_PATH],value[MAX_PATH];_snwprintf(key,32,L"%d_%d",c+1,j+1);_snwprintf(fallback,MAX_PATH,L"textures/btw_skills/dunmer64/%hs/mastery.png",iconFolders110[c]);GetPrivateProfileStringW(L"Icons",key,fallback,value,MAX_PATH,iniPath);if(!WideCharToMultiByte(CP_UTF8,0,value,-1,skillIconPath[c][j],MAX_PATH,0,0))_snprintf(skillIconPath[c][j],MAX_PATH,"textures/btw_skills/dunmer64/%s/mastery.png",iconFolders110[c]);}
 for(int c=0;c<CLASS_COUNT;c++){wchar_t key[16],fallback[MAX_PATH],value[MAX_PATH];_snwprintf(key,16,L"%d",c+1);_snwprintf(fallback,MAX_PATH,L"textures/btw_skills/dunmer64/%hs/mastery.png",iconFolders110[c]);GetPrivateProfileStringW(L"Mastery",key,fallback,value,MAX_PATH,iniPath);if(!WideCharToMultiByte(CP_UTF8,0,value,-1,masteryIconPath[c],MAX_PATH,0,0))_snprintf(masteryIconPath[c],MAX_PATH,"textures/btw_skills/dunmer64/%s/mastery.png",iconFolders110[c]);}
 for(int k=0;k<COMMON_COUNT;k++){wchar_t key[16],value[MAX_PATH];_snwprintf(key,16,L"%d",k+1);GetPrivateProfileStringW(L"CommonIcons",key,L"textures/btw_skills/dunmer64/warrior/mastery.png",value,MAX_PATH,iniPath);WideCharToMultiByte(CP_UTF8,0,value,-1,commonIconPath110[k],MAX_PATH,0,0);}
 wcscpy(denySoundPath,baseDir);wcscat(denySoundPath,L"Data Files\\sound\\btw_skills\\deny.wav");
 wcscpy(learnSoundPath,baseDir);wcscat(learnSoundPath,L"Data Files\\sound\\btw_skills\\learn.wav");
 log_line("BTWSkills RC12.24.1 starting: two-ring layout / independent hand chooser / class auras and projectiles.");
 log_current_exe_path();
 int exeHashOk=sha256_file(0,expected_exe);
 if(exeHashOk)log_line("EXE CHECK: full SHA-256 matched supported five-tab build.");
 
 else if(looks_like_six_tab_exe()){log_line("REFUSED: detected obsolete six-tab 1.9.x EXE; install the five-tab EXE from this package.");return 0;}
 else{log_line("REFUSED: EXE SHA differs and required five-tab code signatures do not match.");return 0;}
 HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");if(!gui){log_line("REFUSED: MyGUIEngine.dll is not loaded.");return 0;}
 if(!sha256_file(gui,expected_gui)){log_line("REFUSED: MyGUIEngine fingerprint mismatch.");return 0;}
 int peoff=*(int *)((char *)gui+0x3c);DWORD imageSize=*(DWORD *)((char *)gui+peoff+0x50);guiLo=(uintptr_t)gui;guiHi=guiLo+imageSize;
 if(!resolve_gui(gui)){log_line("REFUSED: required MyGUI export missing.");return 0;}
 sf_install_magic_hook();sf_install_projectile_hook();sf_install_mana_hook();sf_install_anim_hook();sf_install_move_hook();sf_install_move_projectile_hook();sf_install_hits_hook();if(sfNetReplication)sf_install_processcast_hook();else log_line("SPELLFORGE NET DISABLED by BTWSkills.ini.");
 if(!sf_install_spellbook_runtime())log_line("SPELLFORGE: spellbook binding hooks unavailable.");
 sf_install_stealth_client();sf_hud_initialize(gui);
 leech_install_icon212();
 for(int c=0;c<CLASS_COUNT;c++)memcpy(skillIconPath[c][leechSkillNode212[c]-1],leechIcon212,sizeof(leechIcon212));
 gui_cfg_install181();enemy_hud_install181();
 sf22_collision_install();
 if(BTWCore_CombatEnabled()){if(BTWCombat_Initialize())log_line("UNIFIED COMBAT READY: embedded Combat initialized after Spellforge hooks.");else log_line("UNIFIED COMBAT REFUSED/PARTIAL: see the disabled diagnostics channel for Combat preflight.");}else log_line("Combat disabled in BTWCore.ini.");
 HMODULE user32=GetModuleHandleW(L"user32.dll");if(user32){FARPROC fp=GetProcAddress(user32,"SetTimer");memcpy(&setTimerFn,&fp,sizeof(setTimerFn));}
 nonce=(int)(GetTickCount64()%1000000000);sfNonce=(nonce+17041)%1000000000;enabled=1;
 log_line("READY: BTWSkills core enabled; waiting for EXE callback and inventory GUI.");return 0;}

#include "forge_policy49.h"
BTW_MODULE_API int BTWSkills_GetForgeProfile(int*sword,int*guard){
 if(sword)*sword=0;if(guard)*guard=0;
 if(!serverReady||currentClass<1||currentClass>9)return 0;
 int c=currentClass-1,s=sweepNodes[c],g=guardNodes[c];
 if(sword&&s)*sword=forge49_level(levels[c][s-1]);
 if(guard&&g)*guard=forge49_level(levels[c][g-1]);
 return 1;
}
BTW_MODULE_API int BTWSkills_GetCurrentClassId(void){return currentClass;}
BTW_MODULE_API int BTWSkills_GetNodeLevel(int classId,int nodeId){if(classId<1||classId>CLASS_COUNT||nodeId<1||nodeId>SKILL_COUNT)return 0;return levels[classId-1][nodeId-1];}

int BTWSkills_InventoryOpen57(void){
 if(!host || !current_world())return 0;void *wm=manager();
 if(!wm)return 0;int mode=((int (*)(void *))(host+0xe01b0))(wm);
 return mode==2||mode==3;
}
int BTWAuctionGUI_Input80(int eventCode);
#include "inventory_policy136.h"
#include "native_spellforge142.h"
#include "../oblivion/oblivion_host152.h"
#include "../nameguard/nameguard_host154.h"
void BTWNameGuardNative_Attach154(BtwNameGuardHost154*);
void BTWOblivionNative_Attach152(BtwOblivionHost152*);
__declspec(dllexport) void BTWSkills_Load(int eventCode,void* request){
 if(eventCode==BTW_NAMEGUARD154_ATTACH){BTWNameGuardNative_Attach154((BtwNameGuardHost154*)request);return;}
 if(eventCode==BTW_OBLIVION152_ATTACH){BTWOblivionNative_Attach152((BtwOblivionHost152*)request);return;}
 if(eventCode==BTW142_ATTACH){
  btw142_attach((Btw142Bridge*)request);
  return;
 }
 if(eventCode==BTW_INVENTORY136_REQUEST){
  btw_inventory136((BtwInventoryRequest136*)request);
  return;
 }
 if(!BTWCore_IsReady()){if(eventCode>=1&&eventCode<=3)(void)BTWOblivion_UIInput57(eventCode);return;}
 /* The native EXE calls event zero in the middle of updating inventory.
    Rebuild widgets only from the frame after that update has completed. */
 if(eventCode==0)return;
 if(sfBootstrapLogged&&!sfLoadCallSeen){sfLoadCallSeen=1;log_line("CALLBACK: EXE resolved and called BTWSkills_Load.");}
 native_service();if(!uiTimerId&&setTimerFn&&uiThread&&uiThread==GetCurrentThreadId()){uiTimerId=setTimerFn(0,0,50,ui_timer_proc);if(uiTimerId)log_line("BTWSkills UI timer enabled: 20 Hz lightweight service; full Skills redraw remains dirty/throttled.");}if(eventCode>=1&&eventCode<=3&&!BTWOblivion_UIInput57(eventCode)&&!BTWAuctionGUI_Input80(eventCode))native_input(eventCode);native_service();}
int BTWSkills_Initialize(void){worker(0);return enabled?1:0;}

#include "combat_spell_bridge.h"
#include "spellbook_runtime.h"
static void sign_prune_runtime194(void *spells,const SfSign136 *kept,const SfSignRecords194 *matches){
 /* MWMechanics::Spells::remove, also called by LocalPlayer::removeSpells.
    Check the entry, Store::find call and native map location before use. */
 static const unsigned char removeSig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,
  0x48,0x83,0xec,0x20,0x48,0x8b,0xf1,0x48,0x8b,0xfa,0x48,0x8b,0xca,0xe8,0x93,0xc8,0xff,0xff,
  0x48,0x8b,0x4e,0x10};
 const unsigned removeRva=0x36eaa0u;
 if(!kept->rank||matches->count<2||matches->count>SIGN_RECORD_CAP194||
    !sig_at(removeRva,removeSig,sizeof(removeSig)))return;
 void *world=current_world();
 if(!readable(world,0x770))return;
 for(unsigned i=0;i<matches->count;i++){
  const char *record=matches->records[i];SfSign136 q={0};
  if(!sign_record136(record,&q)||!sign_obsolete194(&q,kept))continue;
  int type=*(const int*)record;
  if(type!=1&&type!=5)continue;
  const NativeString *id=(const NativeString*)(record+0x10);
  const char *text=id->size<192?sf_native_string_data(id):0;
  if(!text||!id->size||text[id->size])continue;
  NativeString key=borrowed(text);
  /* Confirm the exact live ESM record before calling the throwing find path. */
  if(((const void*(*)(void*,const NativeString*))(host+0x2f55b0))((char*)world+0x768,&key)!=record)continue;
  ((void(*)(void*,const NativeString*))(host+removeRva))(spells,&key);
  if(type!=5)continue;
  void *wm=manager();if(!readable(wm,8))continue;
  void **vt=*(void***)wm;if(!readable(vt,0x238)||!vt[0x230/8])continue;
  NativeString selected={0};selected.capacity=15;
  ((void(*)(void*,NativeString*))vt[0x230/8])(wm,&selected);
  const char *chosen=sf_native_string_data(&selected);
  if(chosen&&selected.size==key.size&&!_stricmp(chosen,text)){
   NativeString empty=borrowed("");cb_spell_window_selection(wm,&empty);
  }
  ((void(*)(NativeString*))(host+0x3d670))(&selected);
 }
}
static void sign_poll136(int force){
 if(!force&&!active&&!serverReady)return;
 ULONGLONG now=GetTickCount64();
 if(!force&&signPoll136&&now-signPoll136<1000)return;
 signPoll136=now;SfSign136 next={0};SfPtr own={0};
 static const unsigned char mapABI[]={0x4c,0x8b,0x43,0x10,0x49,0x8b,0xd0,0x49,0x8b,0x48,0x08,0x80,0x79,0x19,0x00};
 if(!signAbi194)signAbi194=cb_spell_abi()&&sig_at(0x36d1d1u,mapABI,sizeof(mapABI));
 int logged=signAbi194&&skills_logged183();
 if(logged&&sf_world_player_ptr(&own)){
  void*stats=cb_spell_stats(&own);
  if(readable(stats,0xb8)){
   void *spells=(char*)stats+0x98;
   size_t count=*(const size_t*)((const char*)spells+0x18);
   if(!force&&signScannedSpells194==spells&&signScannedCount194==count&&
      signScannedRevision194==signRevision133)return;
   SfSignRecords194 matches={0};
   if(sign_scan136(spells,&next,&matches)){
    if(serverReady)sign_prune_runtime194(spells,&next,&matches);
    signScannedSpells194=spells;
    signScannedCount194=*(const size_t*)((const char*)spells+0x18);
    signScannedRevision194=signRevision133;
   }
  }
 }else{
  signScannedSpells194=0;
 }
 if(next.kind!=liveSign136.kind||next.rank!=liveSign136.rank||strcmp(next.label,liveSign136.label)){
  liveSign136=next;lastDraw=0;lastHoverKind=-1;
  if(selectedCommon==3)describe_common(3);
 }
}

#include "offhand_hud_runtime.h"
#include "stealth_client_runtime.h"
#include "necromancer_native44.h"
#include "boss_runtime83.h"
#include "boss_resources84.h"
#include "enemy_hud181.h"
#include "npc_guard_level85.h"
#include "boss_visual83.h"
static int sf_owncrit101(const SfPtr*a,int*c,int*p,int*speed){
 SfPtr own={0};int epoch=0,version=0,bits=0;
 if(!sf_world_player_ptr(&own)||a->mRef!=own.mRef||!global("btw_ce68",&epoch)||epoch<=0||
 !global("btw_critver101",&version)||epoch!=version||!global("btw_crit101",&bits)||bits<0||(bits&~255)||
 (bits&15)>10||((bits>>4)&15)>10)return 0;
 if(c)*c=bits&15;if(p)*p=(bits>>4)&15;if(speed)*speed=0;return 1;
}
#define CRIT_LOCAL101(a,c,p,s) sf_owncrit101(a,c,p,s)
#include "critical_profile68.h"
#include "arrow_skills87.h"
#include "damage_tooltip134.h"
#include "second_life_client68.h"

#include "reanimate_runtime73.h"
#include "summon_runtime75.h"
#include "trap_client96.h"

/* Shared learned passive: independent of class and of Necromancer summon perks. */
int BTWSkills_DodgeLevel77(const void*actor){
 if(!enabled||!serverReady||!BTWCore_IsReady()||!uiThread||uiThread!=GetCurrentThreadId()||!BTWSkills_IsLocalConsumptionActor(actor))return 0;
 int n=commonLevels[4];return n>=0&&n<=10?n:0;
}
/* Read the authenticated server snapshot independently of whether the Skills
 * menu is open or has a pending request. No client config grants this perk. */
/*120: read the already published server skill snapshot independently of the UI.
 * Invalid/unconfirmed state is base1; no extra network request is performed. */
int BTWSkills_PotionLimit120(void){
 int protocol=0,ui=0,c=0,l=0;
 if(!host||!enabled||!BTWCore_IsReady()||!uiThread||uiThread!=GetCurrentThreadId()||
    !global("btw_sk_protocol",&protocol)||protocol!=6||!global("btw_sk_ui",&ui)||ui!=11||
    !global("btw_sk_current",&c)||c<0||c>9)return 1;
 if(c==9){if(!global("btw_sk_l9_25",&l)||l<0||l>10)return 1;
  static const int bonus[]={0,1,2,3,4,5,7,8,9,10,11};return 1+bonus[l];}
 return global("btw_sk_g9",&l)&&l>=0&&l<=3?1+l:1;
}
int BTWSkills_BestAttackLevel82(void){
 int ui=0,level=0,protocol=0;
 if(!enabled||!BTWCore_IsReady()||!uiThread||uiThread!=GetCurrentThreadId()||
    !global("btw_sk_protocol",&protocol)||protocol!=6||!global("btw_sk_ui",&ui)||ui!=11||
    !global("btw_sk_g6",&level)||level<0||level>3)return 0;
 return level;
}
void BTWSkills_DodgeSound77(void){
 BTWAudio119_Play(11);
}

void BTWSkills_ContainerDenied78(void){
 static ULONGLONG last;ULONGLONG now=GetTickCount64();
 if(last&&now-last<750)return;last=now;
 if(!uiThread||GetCurrentThreadId()!=uiThread)return;void*wm=manager();
 if(!readable(wm,8))return;void**vt=*(void***)wm;if(!readable(vt,0x2c8)||!vt[0x2c0/8])return;
 NativeString text=borrowed("Складывать предметы можно только в контейнеры box_.");
 ((void(*)(void*,const NativeString*,int))vt[0x2c0/8])(wm,&text,0);
}

int BTWSkills_Blood101(const void*actor,int weapon,const void*victim){
 int boss=BTWBoss_Level83(actor);if(boss)return 1;
 if(!enabled||!BTWSkills_IsLocalConsumptionActor(actor))return 0;
 if(currentClass==4){int n=(weapon==1||weapon==2)?4:(weapon>=3&&weapon<=5)?3:weapon==6?6:(weapon==7||weapon==8)?5:0;return n&&levels[3][n-1]>0;}
 if(currentClass==8){if(levels[7][2]>0||levels[7][3]>0)return 1;
  void*st=sf_n44_actor_stats(victim);int level=levels[7][8];
  return level>0&&readable(st,0x74)&&*(float*)((char*)st+0x68)>0&&*(float*)((char*)st+0x70)<=*(float*)((char*)st+0x68)*(.1f+.02f*level);
 }
 if(currentClass==6)return levels[5][11]>0&&(weapon>=3&&weapon<=5);
 return 0;
}
void BTWAudio119_Critical(void);
void BTWSkills_CritSound101(void){BTWAudio119_Critical();}

#include "curse_fx101.h"

void BTWSkills_SmithInflict102(const void*casterV,const void*targetV,const float*position){
 const SfPtr*caster=casterV,*target=targetV;if(!host||!caster||!target||!target->mRef)return;
 SfEnam item={14,-1,-1,2,0,0,1,1};SfEffectList effects={&item,&item+1,&item+1};
 unsigned char object[0x90] __attribute__((aligned(16)));memset(object,0,sizeof(object));
 ((void(*)(void*,const SfPtr*,const SfPtr*,unsigned char,unsigned char))(host+SF_CASTSPELL_CTOR_RVA))(object,caster,target,0,0);
 sf_assign_native((NativeString*)(object+0x38),"btw_smith102");sf_assign_native((NativeString*)(object+0x58),"Гнев Даэдра");
 if(position&&readable(position,12))memcpy(object+0x78,position,12);
 ((void(*)(void*,const SfPtr*,const SfPtr*,const void*,int,unsigned char,unsigned char))(host+SF_CASTSPELL_INFLICT_RVA))(object,target,caster,&effects,2,0,1);
 ((void(*)(void*))(host+SF_NATIVE_STRING_DTOR_RVA))(object+0x58);((void(*)(void*))(host+SF_NATIVE_STRING_DTOR_RVA))(object+0x38);
}
#include "smith_client102.h"
#include "entity_sync107.h"
