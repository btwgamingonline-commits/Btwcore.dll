#include "../integration/module_api.h"
/* RC46: RC45 confirmed working by user. SDL wheel uses explicit history scroll;
   never pass SDL delta as MyGUI absolute wheel coordinate. Fit history + PNG layer
   inside actual Window client width. Reduce right-side blank space with 4 cells
   instead of 6 (icon remains constrained to its reserved space). Keep native glyph anchors.
   Current module principles: BTW_MODULES_RU.md. */
/* RC45: user confirmed mixed compose works in RC44. Preserve it.
   FIX ABI: MyGUI TSize/TPoint return via hidden output pointer (RCX=this,RDX=out).
   Native ISubWidgetText::getCursorPoint gives absolute glyph position INCLUDING scroll/alignment.
   Marker stores visible character offset, not guessed row. ABI fingerprint gates +0x4e0 text pointer.
   Picker persists after insertion. Options collapse moves whole input row +31px, reversible/idempotent.
   Current module principles: BTW_MODULES_RU.md. Prior notes describe preserved fixes. */
/* RC44 / Shop55 Chat49 — AI navigation: actual EditBox caption; measured native
   spaces shared by text+PNG; canonical raw history reflow on append/resize/font.
   No cumulative message-row guesses. Native append chunks can be fragments.
   PNG resources configured on identity change only, never per animation frame.
   Current module principles: BTW_MODULES_RU.md. Older comments describe preserved fixes. */
/* RC43 / Shop v54 / Chat v48 -- TOP-ORIGIN MESSAGE ROW + SPACED COMPOSE LANE
   - list_History uses TextAlign=Left Top, so PNG emoji now use the same top-origin row coordinates as native text.
   - One server-formatted addText message owns both its text row and all PNG anchors.
   - Each compose emoji reserves exactly 3 owned placeholder cells PLUS 1 ordinary separator space.
   - Consecutive emoji therefore occupy distinct logical positions 0,4,8,12... instead of sharing a gap.
   - Text typed after an emoji stays normal MyGUI text and is never part of the PNG-owned 3-cell block.
   - Command PNG X is tokenized: measured text runs + fixed emoji slots + real separator spaces.
*/
/* RC41 / Shop v52 / Chat v46 -- NATIVE EDIT SOURCE + PIXEL ROW ANCHOR
   Chat positioning is ported from the user-supplied working BTWShop.dll SHA256
   461e082e16a4184b05356be840ad9e048daa4ce664206ceb669e01cea9d5c8ca.
   Conversion point: incoming list_History::addText AFTER server author formatting.
   RC38 FIXES:
   - Sent/history emoji render at 80% of chat FontHeight, centered on the owning row.
   - Mixed text/space/emoji serializer consumes only verified three-space placeholders; ordinary text is never deleted.
   - Keyboard edits resample the real EditBox caret after each edit so text before/after emoji keeps correct anchors.
   - Tab collapse no longer changes list_History/input-panel coordinates; native scrollbar and toggle hitbox stay fixed.
*/
/*
  RC33 / Chat v38 -- MIXED TEXT+EMOJI CURSOR LOCK + ACTUAL HISTORY ROW ANCHOR (2026-09-27)
  - Native submit uses authoritative 3-character queue ranges; no literal-space rejection.
  - Incoming emoji stores the exact visible row prefix; X is remeasured at current chat FontHeight.
  - Emoji size equals the owning custom chat row FontHeight and changes with +/- chat scale.
  - One normal TES3MP message ending in \n advances one owner row, not two.
  - Y is recomputed from owner line vs current history line, so old emoji move upward with new messages.
  - No Interlocked* dependency.
*/
/*
  RC30 / Shop v41 / Chat v35 -- ROW-LOCK COORDINATE + MULTI-EMOJI FIX (2026-09-26)
  AI CONTINUATION ANNOTATION:
    - Fixed repeated-picker cursor reuse: edit_Command gets key focus before cursor read.
    - Pending emoji remain exactly 3 logical characters; positions advance +3 per emoji.
    - Hidden text meter width 0 is invalid for non-empty text and now falls back to cell width.
    - Command/history overlays are positioned from real edit_Command/list_History rectangles,
      not from the overlay layer origin. This removes lower-left detachment.
    - History row-lock uses the working-reference TextView row rule: 1 + newline count.
    - Do not reintroduce a whole-history custom renderer or 5-cell placeholders.
  Source of truth: user-provided BTWShop.dll SHA256 461e082e16a4184b05356be840ad9e048daa4ce664206ceb669e01cea9d5c8ca.
  Active chat path restores native list_History ownership + logical row/column inline anchors.
  Outgoing emoji is exactly 3 placeholder cells, matching the working reference serializer.
*/
/*
  BTWShop v39 / Chat v33 unified pixel inline layout + ownership fix for Morrowind BTW / TES3MP x64.

  RC23 / Chat v28 -- AI CONTINUATION ANNOTATION (2026-09-26):
    * Scope is Chat/Shop only. DO NOT modify PartyHUD, PartyRules, SummonHUD, Combat,
      AnimatedPickup, Skills, LoginHistory or unrelated server modules without explicit permission.
    * USER FAILURE RC22: every character load closed the client immediately after entering the world.
      The new RC22 history renderer called MyGUI::EditBox::getTextRegion() through a plain C function
      pointer returning a 16-byte IntCoord. On Windows x64/MSVC this return shape is ABI-sensitive and
      is not safe to call using that declaration from this no-header bridge. The first incoming/system
      chat line can enter render_history() during character load, so the unsafe call was on the load path.
    * FIX: remove getTextRegion() from the bridge entirely. Do not reintroduce it unless a verified
      exact ABI thunk for this client is implemented and tested in-game.
    * FIX: remove the temporary hidden TextBox measurement widget and all getFontName/TextBox measurement
      calls added in RC22. They were unnecessary on the critical player-load path.
    * SAFE LAYOUT MODEL: one emoji remains exactly THREE chat cells. X positions use gChatCharPx * cell
      count; history/input layers provide their own local 0..W / 0..H coordinate space. HScroll is scalar
      and retained for command-line overlay. History is always scrolled to bottom after render, and visible
      rows are derived from layer height + line height, as in the pre-RC22 stable renderer.
    * RETAINED from RC22: native GUIChat::acceptCommand transport, message-owned records, explicit/system
      newline reservation, text + multiple emoji in one message, RC19 cursor ownership and RC20 click/scale.
    * DO NOT REPEAT: never put ABI-uncertain MyGUI struct-return methods on the automatic character-load
      chat render path. A silent process exit with no crash report is a release blocker.

  RC24 / Chat v29 -- AI CONTINUATION ANNOTATION (2026-09-26):
    * Scope is Chat/Shop only. DO NOT modify any other submodule without explicit permission.
    * USER-CONFIRMED BASELINE from RC23: Y cursor/input, tabs and +/- scale work. Freeze them.
    * USER FAILURE: history emoji were visually collecting at the lower-left instead of staying on
      the exact line owned by the player message; mixed text/emoji spacing was also ambiguous.
    * FIX: every incoming addText() is one ChatMessageRecord. render_history() stores that record's
      firstRow/rowCount; every RenderEmoji stores message id + localRow + global row + column.
      A new addText() therefore creates a new independent text+emoji layout. Never merge emoji from
      different messages into one anonymous bottom overlay.
    * FIX: history emoji Y is based on the real EditBox VScrollPosition in pixels, not on the guessed
      "last N rows" formula. X also subtracts real HScrollPosition. This keeps emoji attached when
      multiline/system messages add rows or the history scrolls.
    * FIX: command-line insertion gives each emoji exactly THREE placeholder cells and adds ordinary
      separator spaces around the 3-cell block when it touches text. Multiple emoji remain independent.
    * DO NOT REPEAT: do not position message emoji with totalRows-visibleRows; use actual scroll pixels.
      Do not discard message ownership (msg/localRow). Do not change RC19/RC20 input/cursor code here.

  RC25 / Chat v30 -- AI CONTINUATION ANNOTATION (2026-09-26):
    * Scope is Chat/Shop only. DO NOT modify any other submodule without explicit permission.
    * USER FAILURE RC24: sent emoji stayed at the lower-left command line, Enter did not finish
      the message, the next Y continued the old draft, mixed text+emoji overlapped, and multiple
      emoji could not be submitted. Runtime log repeatedly showed INLINE EMOJI NATIVE SUBMIT BUILD FAILED.
    * ROOT CAUSE: normalize_cursor_outside_emoji() ignored cursor == emojiStart. When focus returned
      from the picker at exactly an existing emoji start, queue_emoji() calculated insertion order
      before shifting existing positions. The existing emoji moved right but the new emoji was appended
      after it with the old smaller position, producing an unsorted gQueuePos (for example [4,0]).
      build_outgoing_emoji_text() requires monotonic positions, so native submit failed and the old queue
      remained attached to the draft.
    * FIX: cursor positions at emojiStart are normalized to the end of that 3-cell emoji block.
      New emoji are appended then the queue is sorted by logical position after all existing positions
      are shifted. gQueue/gQueuePos must always remain a paired sorted array.
    * FIX: outgoing serializer now has a logical-cell/physical-character model. Every emoji consumes
      exactly 3 logical cells, but serialization tolerates missing/normalized placeholder spaces and
      still emits all queued [[BTWEMOJI:NNN]] markers in order. This prevents a stale visual placeholder
      from blocking Enter.
    * FIX: after successful stock GUIChat::acceptCommand, emoji queue, draft and restore flags are cleared.
      The server echo is then a NEW addText() => NEW ChatMessageRecord; its emoji render on that player's
      history row, not in the command-line layer.
    * TESTS: repeated emoji at the same cursor, text+emoji+text, multiple emoji, sorted queue invariant,
      native transport build, new-message reset, and per-message history ownership.
    * FREEZE: RC19 cursor/input, RC20 geometry click router, tabs, +/- scale, picker geometry, RC23 load
      crash fix, PartyHUD, PartyRules, SummonHUD, Combat, Skills, AnimatedPickup, LoginHistory, server Lua.
    * DO NOT REPEAT: never trust insertion ordinal computed before queue position shifts; sort after mutation.

  RC26 / Chat v31 -- AI CONTINUATION ANNOTATION (2026-09-26):
    * Scope is Chat/Shop only. RC19/RC20 input/cursor/click paths and all unrelated modules stay frozen.
    * USER FAILURE after queue/send repair: emoji could still render at the wrong X position / appear detached
      from the player's text line, and mixed text+emoji could overlap. The remaining cause was RC23's
      emergency fixed-cell renderer: x = characterIndex * gChatCharPx. The chat uses the proportional
      "Magic Cards" font, so Cyrillic, Latin names, punctuation and spaces do not share one pixel width.
    * FIX: emoji still owns exactly THREE LOGICAL CHARACTERS for editing/serialization, but visual X is
      now measured from the real rendered prefix width. Both command-line and history emoji use a hidden
      layout-defined EditBox named BTWEmojiMeasureEdit with the same font, plus a sentinel to preserve
      trailing-space width between consecutive emoji. No runtime measurement widget is created.
    * SAFETY: getTextRegion() remains forbidden. RC26 uses only EditBox::getTextSize(), whose 8-byte
      IntSize return is already used safely by the stable code. The meter is created by the MyGUI layout,
      not from hook_add_text()/render_history(), so RC23's character-load crash path is not reintroduced.
    * OWNERSHIP: one incoming addText() remains one ChatMessageRecord. Each RenderEmoji keeps msg/localRow/
      row/textOffset; X is measured from that exact row prefix and Y remains row - real VScroll pixels.
      Therefore "Player: text [emoji] text [emoji]" stays one owned message for every player.
    * INPUT: gQueue/gQueuePos sorting, native GUIChat::acceptCommand submit and post-Enter draft reset from
      RC25 are retained unchanged. Emoji are never sent as independent /emoji packets by this client.
    * TESTS: proportional-prefix anchoring, Cyrillic/mixed text, adjacent emoji, three-cell atomic editing,
      per-message ownership, native submit reset, no getTextRegion and no runtime meter creation.

  RC27 / Chat v32 -- AI CONTINUATION ANNOTATION (2026-09-26):
    * Scope is Chat/Shop only. RC19/RC20 input/cursor/click, RC25 native submit, RC26 safe width meter
      and all unrelated modules remain frozen.
    * USER FAILURE after RC26: mixed text+emoji still visually touched/mixed; the sequence
      "3 emoji + text + 3 emoji" was not stable; emoji at the start of the typed message was unreliable;
      sent emoji rendered noticeably below the author's real text row.
    * GROUP FIX: RC26 treated the trailing text separator after every newly appended emoji as the cursor
      position for the next emoji. RC27 reuses that one trailing separator as the OUTER boundary of an
      emoji group. Consecutive emoji therefore occupy adjacent 3-cell slots (positions +0,+3,+6...) and
      only the group/text boundary owns one ordinary separator. The cursor is restored after that boundary,
      so typing text after a group cannot enter an emoji's reserved cells.
    * DISPLAY GAP FIX: incoming rendering now enforces a one-space boundary when marker data arrives
      directly adjacent to text, but never inserts full-space gaps between adjacent emoji markers. This
      makes old/new clients and server formatting converge on the same "emoji-group + text" layout.
    * BASELINE ROOT CAUSE: RC26 initialized history row pitch as FontHeight+3. MyGUI TextView advances
      explicit lines by the requested font height itself, so the extra 3 pixels accumulated per chat row
      and pushed emoji progressively below their owning text.
    * BASELINE FIX: history row pitch starts at FontHeight and is then replaced by measured EditBox text
      height / actual row count when valid. Y = client inset + row*pitch - real VScroll + centering.
    * START-OF-MESSAGE: marker at logical position 0 is explicitly preserved; no leading text cell is
      required. Three leading emoji followed by text serialize as three adjacent markers + one separator.
    * SAFETY: getTextRegion() remains forbidden; no ABI-unsafe struct-return path is reintroduced.
    * TESTS: start-of-message emoji, 3+text+3 grouping, exact 3-cell positions, enforced text boundary,
      FontHeight row pitch, per-player message ownership, RC25 submit/reset, and no getTextRegion.

  RC28 / Chat v33 -- AI CONTINUATION ANNOTATION (2026-09-26):
    * Scope is Chat/Shop only. RC19/RC20 input ownership/click paths and unrelated gameplay modules stay frozen.
    * USER FAILURE after RC27: adjacent emoji overlapped; mixed text+emoji could fail to submit; sent emoji could
      move past the right chat edge; emoji-text-emoji spacing was unstable; scaling changed apparent emoji sizes
      and moved them between rows; history emoji did not remain attached to the owning player's scrolled row.
    * ROOT CAUSE #1: RC27 declared a 3-cell emoji placeholder but queue_emoji() physically wrote FOUR placeholder
      spaces. gQueuePos/serializer still consumed three. After the first emoji, physical and logical coordinates
      diverged, so mixed text could invalidate the queue and native submit could fail.
    * ROOT CAUSE #2: history wrapping used approximate character columns (width / gChatCharPx), while emoji X used
      exact proportional-font pixels. The two layout systems disagreed near the right edge, allowing ImageBox emoji
      to render outside the real EditBox text client.
    * ROOT CAUSE #3: history image overlay was not relaid out on V/H scroll changes, so text scrolled while emoji
      stayed at stale screen coordinates. That looked like lost player/message ownership.
    * FIX: one constant EMOJI_PLACEHOLDER_CELLS=5 is now used by insertion, edit tracking, queue normalization,
      serializer and history rendering. Five spaces reserve enough real width for one icon at every supported scale;
      adjacent emoji occupy independent non-overlapping slots. One ordinary separator exists only at text/group edges.
    * FIX: history renderer is pixel-driven. Text words, separators and emoji slots are measured with the same safe
      layout-created Magic Cards meter. A RenderEmoji stores xPx + msg/localRow/row, so wrapping and image placement
      share one coordinate system and cannot disagree at the right edge.
    * FIX: line pitch is always FontHeight, as defined by MyGUI TextView. Runtime text-height averaging is removed.
      Emoji icon size is derived once from FontHeight and the same slot-width rule for command line and history.
    * FIX: chat_sync_state watches real history H/V scroll offsets and repositions all visible owned emoji whenever
      either changes. Scaling forces a complete history re-layout from raw ChatMessageRecord data.
    * SAFETY: getTextRegion() remains forbidden; only the already-stable IntSize getTextSize() meter path is used.
    * TESTS: exact placeholder-count invariant, native mixed submit, 3 emoji + text + 3 emoji, emoji-text-emoji,
      pixel right-edge wrapping, identical scale sizing, per-message ownership, and scroll-follow behavior.

  Retained stable behavior:
    * RC19 working-DLL SDL ownership/cursor path.
    * RC20 geometry-first click router for Y buttons/emoji/scale.
    * RC22 native Enter transport and message ownership.
    * explicit wrapping, multiline reservation, +/- scaling.
    * modern server-gated Shop/Boosty flow.
*/
#include "win_min.h"
#include "ui_tree.h"
extern "C" void BTWCore_Tick(void);
#include "../integration/gui_preferences175.h"



typedef unsigned __int64 uint64_t;
typedef unsigned int uint32_t;
typedef struct { union { char small[16]; char* heap; } data; uint64_t size,capacity; } NativeString;
typedef struct { int x,y,w,h; } IntCoord;
typedef struct { int w,h; } IntSize;
static_assert(sizeof(NativeString)==32,"MSVC std::string ABI expected");

#pragma pack(push,1)
typedef struct { DWORD OriginalFirstThunk,TimeDateStamp,ForwarderChain,Name,FirstThunk; } IMAGE_IMPORT_DESCRIPTOR_X;
#pragma pack(pop)

static HINSTANCE gSelf;
static BYTE* gHost;
static wchar_t gLogPath[MAX_PATH],gIniPath[MAX_PATH];
static wchar_t gStoreUrl[512]=L"https://boosty.to/btw-gaming";
static volatile int gEnabled=0;
static DWORD gUiThread=0;

static void* (*pGuiInstance)(void);
static void* (*pFindWidget)(void*,const NativeString*,unsigned char);
static void* (*pInputInstance)(void);
static void* (*pMouseFocus)(void*),*(*pKeyFocus)(void*);
static unsigned char (*pInjectMouseMove)(void*,int,int,int);
static void* (*pWidgetParent)(void*);
static void* (*pGetClientWidget)(void*);
static const NativeString* (*pWidgetName)(void*);
static void (*pWidgetVisible)(void*,unsigned char);
static unsigned char (*pWidgetGetVisible)(void*);
static void (*pWidgetSetCoord)(void*,int,int,int,int);
static int (*pAbsLeft)(void*),(*pAbsTop)(void*),(*pViewWidth)(void*),(*pViewHeight)(void*);
static void* (*pCreateWidget)(void*,const NativeString*,const NativeString*,int,int,int,int,unsigned,const NativeString*);
static void (*pSetProperty)(void*,const NativeString*,const NativeString*);
static void (*pUStringCtor)(void*,const char*),(*pUStringDtor)(void*);
static const char* (*pUStringUtf8)(const void*);
static const void* (*pGetCaption)(void*);
static void (*pSetCaption)(void*,const void*);
static void (*pResetMouseCapture)(void*);
static void* (*pPointerInstance)(void);
static unsigned char (*pPointerIsVisible)(void*);
static void (*pPointerVisible)(void*,unsigned char);
static void (*pSetKeyFocus)(void*,void*);
static void (*pSetTextCursor)(void*,size_t);
static size_t (*pGetTextCursor)(void*);
static int (*pGetFontHeight)(void*);
static void (*pSetFontHeight)(void*,int);
static IntSize* (*pGetTextSize)(void*,IntSize*);
static IntSize* (*pGetCursorPoint)(void*,IntSize*,size_t);
static int gNativeTextABI=0;
static size_t (*pGetVScrollRange)(void*);
static size_t (*pGetVScrollPosition)(void*);
static size_t (*pGetVScrollPage)(void*);
static void (*pSetVScrollPosition)(void*,size_t);
static size_t (*pGetHScrollPosition)(void*);

static unsigned char (*origMousePress)(void*,int,int,int);
static unsigned char (*pIsModalAny)(void*);
static int gHudPressed=0,gShopQueued=0;
static ULONGLONG gShopPendingAt=0,gUiPollAt=0;
static unsigned char (*origMouseRelease)(void*,int,int,int);
static unsigned char (*origKeyPress)(void*,int,unsigned int);
static void (*origAddText)(void*,const void*);
static int (*origSDLPollEvent)(void*);
static int (*origSDLSetRelativeMouseMode)(int);
static int (*origSDLShowCursor)(int);
static void (*origSDLSetWindowGrab)(void*,int);
static void (*pSDLStartTextInput)(void);
static int (*pSDLCaptureMouse)(int);
static void (*pSDLGetWindowSize)(void*,int*,int*);
static void* (*pSDLGetKeyboardFocus)(void);
static void* gSDLWindow=0;
static int gChatInputCaptured=0,gChatFocusSeen=0;
static int gRequestedRelative=1,gRequestedGrab=1,gRequestedShowCursor=0,gPrevPointerVisible=0;
static int gLastMouseX=0,gLastMouseY=0;
static char gChatDraft[8192]={0};
static int gRestoreDraft=0;
static ULONGLONG gLastActionAt=0;

#define MAX_QUEUE 29
#define MAX_INLINE 160
#define MAX_CHAT_MESSAGES 64
#define MAX_CHAT_RAW 8192
#define MAX_RENDER_EMOJI 512
#define MAX_RENDER_TEXT 65536
#define EMOJI_PLACEHOLDER_CELLS 4
#define HISTORY_RIGHT_INSET 24
static int gQueue[MAX_QUEUE],gQueueCount=0;
static size_t gQueuePos[MAX_QUEUE]; /* character index of the first fixed-width emoji placeholder block */
static size_t gComposeCursor=0;
static int gComposeCursorValid=0; /* survives picker focus changes; prevents all emoji collapsing at cursor 0 */
static int gComposeCursorExplicit=0; /* set only by real edit click/keyboard change; picker clicks must not reset insertion point */
static char gEditSnapshot[2048]={0};
static void* gQueueImages[MAX_QUEUE];
static void* gInlineImages[MAX_INLINE];
static int gInlineX[MAX_INLINE],gInlineY[MAX_INLINE],gInlineUsed=0;
static void* gInlineOwner=0,*gCommandOwner=0;
typedef struct { char raw[MAX_CHAT_RAW]; int firstRow,rowCount; } ChatMessageRecord;
typedef struct { int id,row,localRow,col,msg,xPx; size_t textOffset; } RenderEmoji;
static ChatMessageRecord gChatMessages[MAX_CHAT_MESSAGES];
static int gChatMessageCount=0;
static char gRenderText[MAX_RENDER_TEXT];
static RenderEmoji gRenderEmoji[MAX_RENDER_EMOJI];
static int gRenderEmojiCount=0;
static int gChatFontHeight=0,gChatCharPx=7,gChatLineHeight=20,gChatEmojiPx=20;
static int gHistoryW=0,gHistoryH=0,gRenderRows=1,gLastHistoryScrollX=-1,gLastHistoryScrollY=-1;
static char gPrefix[96]={0};
static char gPendingToken[96]={0};

static long long gHistoryLine=0;
static char gHistoryRaw[24576];
static void* gHistoryOwner=0;
static int gHistoryRendering=0;

static void logline(const char* s){ (void)s; /* RC92: non-auction diagnostics disabled. */ }
static void logf(const char* fmt,int a){ (void)fmt;(void)a; /* RC92: non-auction diagnostics disabled. */ }
static NativeString borrowed(const char* t){NativeString s={};s.size=strlen(t);if(s.size<16){memcpy(s.data.small,t,s.size+1);s.capacity=15;}else{s.data.heap=(char*)t;s.capacity=s.size;}return s;}
static const char* ns_cstr(const NativeString* s){if(!s)return "";return s->size<16?s->data.small:s->data.heap;}
static int starts(const char* s,const char* p){while(*p){if(*s++!=*p++)return 0;}return 1;}
static int ends(const char* s,const char* suffix){size_t n=strlen(s),m=strlen(suffix);return n>=m&&!strcmp(s+n-m,suffix);}
static char* cfind(char* s,const char* p){if(!s||!p||!*p)return s;size_t m=strlen(p);for(;*s;s++){size_t i=0;while(i<m&&s[i]==p[i])i++;if(i==m)return s;}return 0;}
static const char* ccfind(const char* s,const char* p){return cfind((char*)s,p);}
static int utf8_chars(const char* s,size_t n){int c=0;for(size_t i=0;i<n&&s[i];i++)if(((unsigned char)s[i]&0xC0)!=0x80)c++;return c;}

static void init_paths(){
    wchar_t path[MAX_PATH]={0};GetModuleFileNameW(gSelf,path,MAX_PATH);wchar_t* slash=wcsrchr(path,L'\\');if(!slash)slash=wcsrchr(path,L'/');if(slash)slash[1]=0;else path[0]=0;
    wcscpy(gLogPath,L"NUL");wcscpy(gIniPath,path);wcscat(gIniPath,L"BTWCore.ini");
    GetPrivateProfileStringW(L"General",L"StoreBaseUrl",L"https://boosty.to/btw-gaming",gStoreUrl,512,gIniPath);
}

static int valid_emoji(int id){return (id>=101&&id<=110)||(id>=201&&id<=219);}
static int parse_emoji_widget(const char* name){
    size_t n=strlen(name);if(n<4)return 0;const char* p=name+n-4;if(p[0]!='I')return 0;
    int id=(p[1]-'0')*100+(p[2]-'0')*10+(p[3]-'0');return valid_emoji(id)?id:0;
}
static void remember_prefix(const char* full,const char* suffix){
    size_t n=strlen(full),m=strlen(suffix);if(n<m||strcmp(full+n-m,suffix))return;size_t k=n-m;if(k>=sizeof(gPrefix))k=sizeof(gPrefix)-1;memcpy(gPrefix,full,k);gPrefix[k]=0;
}
static void* findw(const char* shortName){
    if(!pGuiInstance||!pFindWidget)return 0;char full[192];full[0]=0;
    size_t a=strlen(gPrefix),b=strlen(shortName);if(a+b+1>=sizeof(full))return 0;memcpy(full,gPrefix,a);memcpy(full+a,shortName,b+1);
    NativeString n=borrowed(full);void* w=pFindWidget(pGuiInstance(),&n,0);if(w)return w;
    return BtwUiFind(shortName);
}
static const char* widget_name(void* w){return w&&pWidgetName?ns_cstr(pWidgetName(w)):"";}

static int send_command(const char* command){
    /* Exact command packet path used by the current BTW native client family. */
    if(!gHost)return 0;
    void* main=((void*(*)(void))(gHost+0x46e760))();if(!main)return 0;
    void* player=((void*(*)(void*))(gHost+0x2ad480))(main);void* network=*(void**)main;if(!player||!network)return 0;
    void* packet=((void*(*)(void*,unsigned char))(gHost+0x3ca0a0))(network,0x8a);if(!packet||!*(void**)packet)return 0;
    ((void(*)(void*,const char*,size_t))(gHost+0x3da10))((char*)player+0x14c8,command,strlen(command));
    ((void(*)(void*,void*))(gHost+0x59c6e0))(packet,(char*)player+8);
    ((void(*)(void*,unsigned char))(*(void***)packet)[3])(packet,1);return 1;
}
/* Exact-client InputManager bridge. BTWCore rejects mismatched EXEs before this module starts.
   Environment::get() RVA 0x3c87c0, Environment::getInputManager() RVA 0x03eed0.
   In the supplied 0.8.1 client InputManager vtable +0x48 is toggleControlSwitch and +0x50 is getControlSwitch. */
static int make_token(char out[65]){BYTE b[32];if(BCryptGenRandom(0,b,32,BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return 0;static const char h[]="0123456789abcdef";for(int i=0;i<32;i++){out[2*i]=h[b[i]>>4];out[2*i+1]=h[b[i]&15];}out[64]=0;return 1;}
static void request_shop(){
    if(gShopPendingAt&&GetTickCount64()-gShopPendingAt<800)return;
    if(gPendingToken[0]){logline("shop request ignored: previous email/session flow still pending");return;}
    void *im=pInputInstance();if(!im||pIsModalAny(im))return;
    char token[65],cmd[112];if(!make_token(token)){logline("token generation failed");return;}memcpy(gPendingToken,token,65);gShopPendingAt=GetTickCount64();
    _snprintf(cmd,sizeof(cmd),"/btwshop %s",token);cmd[sizeof(cmd)-1]=0;
    if(send_command(cmd))logline("shop click: waiting for server email gate");else{gPendingToken[0]=0;logline("shop click: native command send failed");}
}
static void open_store(){
    const LONG_PTR result=(LONG_PTR)ShellExecuteW(0,L"open",gStoreUrl,0,0,SW_SHOWNORMAL);
    logline(result>32?"Boosty opened after server acknowledgement":"Boosty browser launch failed after server acknowledgement");
}

static void setprop(void* w,const char* key,const char* value){if(!w||!pSetProperty)return;NativeString k=borrowed(key),v=borrowed(value);pSetProperty(w,&k,&v);}
static void* gImageConfigured[256];static int gImageIds[256];
static void reset_image_cache(){memset(gImageConfigured,0,sizeof(gImageConfigured));}
static void configure_image(void* w,int id){
    if(!w)return;int freeSlot=-1;
    for(int i=0;i<256;i++){if(gImageConfigured[i]==w){if(gImageIds[i]==id)return;freeSlot=i;break;}if(!gImageConfigured[i]&&freeSlot<0)freeSlot=i;}
    char r[32];_snprintf(r,sizeof(r),"BTWEmoji%03d",id);setprop(w,"ImageResource",r);setprop(w,"ImageGroup","Main");setprop(w,"ImageName","Anim");
    if(freeSlot>=0){gImageConfigured[freeSlot]=w;gImageIds[freeSlot]=id;}
}
static int safe_prefix_px(const char* text,size_t bytes);
/* Native point is ABSOLUTE cursor centre; do not subtract scroll a second time. */
static int native_text_point(void* edit,size_t character,IntSize* point){
    if(!edit||!point||!gNativeTextABI||!pGetCursorPoint)return 0;
    void* text=*(void**)((char*)edit+0x4e0);if(!text)return 0;
    point->w=point->h=0;pGetCursorPoint(text,point,character);return 1;
}
static int safe_slot_px(void);
static int word_cells(const char* p);
static size_t word_bytes_span(const char* p);
static void* make_image(void* parent,const char* name,int x,int y,int size){if(!parent||!pCreateWidget)return 0;NativeString t=borrowed("ImageBox"),sk=borrowed("ImageBox"),n=borrowed(name);return pCreateWidget(parent,&t,&sk,x,y,size,size,10,&n);}
static int emoji_slot_width(void* reference){(void)reference;return safe_slot_px();}
static void hide_queue_images(){for(int i=0;i<MAX_QUEUE;i++)if(gQueueImages[i]&&pWidgetVisible)pWidgetVisible(gQueueImages[i],0);}
static void hide_inline_images(){for(int i=0;i<MAX_INLINE;i++)if(gInlineImages[i]&&pWidgetVisible)pWidgetVisible(gInlineImages[i],0);gInlineUsed=0;}
static void clear_queue(){gQueueCount=0;memset(gQueuePos,0,sizeof(gQueuePos));hide_queue_images();}
static const char* current_edit_text(){void* e=findw("edit_Command");if(!e||!pGetCaption||!pUStringUtf8)return "";const void* u=pGetCaption(e);return u?pUStringUtf8(u):"";}
static void set_edit_text(const char* text){void* e=findw("edit_Command");if(!e||!pSetCaption||!pUStringCtor)return;unsigned char u[256]={0};pUStringCtor(u,text?text:"");pSetCaption(e,u);pUStringDtor(u);}
static void set_widget_text(void* w,const char* text){if(!w||!pSetCaption||!pUStringCtor)return;unsigned char u[256]={0};pUStringCtor(u,text?text:"");pSetCaption(w,u);pUStringDtor(u);}
static void* inline_meter(void){return findw("BTWEmojiMeasureEdit");}
/* Safe width meter: layout-created EditBox + already-stable 8-byte IntSize getTextSize().
   Sentinel makes trailing ASCII spaces measurable, which is required for adjacent 3-cell emoji slots. */
static int safe_prefix_px(const char* text,size_t bytes){
    if(!text||bytes==0)return 0;void* m=inline_meter();if(!m||!pGetTextSize)return (int)utf8_chars(text,bytes)*gChatCharPx;
    char probe[4096];if(bytes+2>=sizeof(probe))bytes=sizeof(probe)-3;memcpy(probe,text,bytes);probe[bytes]='|';probe[bytes+1]=0;
    set_widget_text(m,probe);IntSize full={0,0};pGetTextSize(m,&full);set_widget_text(m,"|");IntSize sentinel={0,0};pGetTextSize(m,&sentinel);set_widget_text(m,"");
    int fallback=(int)utf8_chars(text,bytes)*gChatCharPx;
    int w=full.w-sentinel.w;
    /* Hidden/layout meter may legally report 0 before its first layout pass. 0 is not a valid
       width for a non-empty prefix: falling back here prevents every pending emoji collapsing
       onto the same X coordinate. */
    if(full.w<=0||sentinel.w<=0||w<=0)return fallback;
    return w;
}
static int safe_slot_px(void){return safe_prefix_px("      ",EMOJI_PLACEHOLDER_CELLS);}
static int utf8_bytes(unsigned char c){if((c&0x80)==0)return 1;if((c&0xE0)==0xC0)return 2;if((c&0xF0)==0xE0)return 3;if((c&0xF8)==0xF0)return 4;return 1;}
static size_t utf8_byte_for_chars(const char* s,size_t chars){size_t b=0,c=0;while(s&&s[b]&&c<chars){int n=utf8_bytes((unsigned char)s[b]);for(int i=1;i<n&&s[b+i];i++){}b+=n;c++;}return b;}
static int is_hexch(char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F');}
static int color_tag_len(const char* p){if(!p||p[0]!='#')return 0;for(int i=1;i<=6;i++)if(!p[i]||!is_hexch(p[i]))return 0;return 7;}
static int render_last_visible_is_gap(const char* out,size_t o){
    while(o>=7&&out[o-7]=='#'){int ok=1;for(size_t i=o-6;i<o;i++)if(!is_hexch(out[i])){ok=0;break;}if(!ok)break;o-=7;}
    return o==0||out[o-1]==' '||out[o-1]=='\n'||out[o-1]=='\t';
}
static int emoji_marker_at(const char* p,int* markerLen){
    if(markerLen)*markerLen=0;if(!p)return 0;const char* q=0;int need=0;
    if(starts(p,"[[BTWEMOJI:")){q=p+sizeof("[[BTWEMOJI:")-1;need=16;}
    else if(starts(p,"#BTWEMOJI:")){q=p+sizeof("#BTWEMOJI:")-1;need=14;}
    else return 0;
    if(!q[0]||!q[1]||!q[2]||q[0]<'0'||q[0]>'9'||q[1]<'0'||q[1]>'9'||q[2]<'0'||q[2]>'9')return 0;
    int id=(q[0]-'0')*100+(q[1]-'0')*10+(q[2]-'0');if(!valid_emoji(id))return 0;
    if(need==16){if(q[3]!=']'||q[4]!=']')return 0;}else{if(q[3]!='#')return 0;}
    if(markerLen)*markerLen=need;return id;
}
static size_t visible_prefix_chars(const char* text,size_t bytes){
    size_t chars=0;
    for(size_t i=0;i<bytes&&text[i];){
        if(text[i]=='#'&&i+1<bytes&&text[i+1]=='#'){i+=2;chars++;continue;}
        int tag=color_tag_len(text+i);if(tag&&i+(size_t)tag<=bytes){i+=tag;continue;}
        i+=(size_t)utf8_bytes((unsigned char)text[i]);chars++;
    }
    return chars;
}
static void update_chat_metrics(){
    void* hist=findw("list_History");void* edit=findw("edit_Command");
    if(gChatFontHeight<=0){gChatFontHeight=(hist&&pGetFontHeight)?pGetFontHeight(hist):0;if(gChatFontHeight<10||gChatFontHeight>40)gChatFontHeight=16;}
    void* meter=inline_meter();if(pSetFontHeight){if(hist&&(!pGetFontHeight||pGetFontHeight(hist)!=gChatFontHeight))pSetFontHeight(hist,gChatFontHeight);if(edit&&(!pGetFontHeight||pGetFontHeight(edit)!=gChatFontHeight))pSetFontHeight(edit,gChatFontHeight);if(meter&&(!pGetFontHeight||pGetFontHeight(meter)!=gChatFontHeight))pSetFontHeight(meter,gChatFontHeight);}
    gChatCharPx=(gChatFontHeight*7+8)/16;if(gChatCharPx<6)gChatCharPx=6;if(gChatCharPx>14)gChatCharPx=14;
    gChatEmojiPx=(gChatFontHeight*4+2)/5;if(gChatEmojiPx<9)gChatEmojiPx=9;if(gChatEmojiPx>24)gChatEmojiPx=24;gChatLineHeight=gChatFontHeight;
}
static void snapshot_edit_text(void){
    const char* t=current_edit_text();if(!t)t="";size_t n=strlen(t);if(n>=sizeof(gEditSnapshot))n=sizeof(gEditSnapshot)-1;
    memcpy(gEditSnapshot,t,n);gEditSnapshot[n]=0;
}
static int bytes_equal(const char* a,const char* b,size_t n){for(size_t i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static int build_char_offsets(const char* s,size_t* off,int cap){
    int n=0;size_t b=0;if(!s||cap<2)return 0;off[0]=0;
    while(s[b]&&n+1<cap){b+=(size_t)utf8_bytes((unsigned char)s[b]);off[++n]=b;}return n;
}
static void remove_queue_index(int idx){
    if(idx<0||idx>=gQueueCount)return;for(int i=idx+1;i<gQueueCount;i++){gQueue[i-1]=gQueue[i];gQueuePos[i-1]=gQueuePos[i];}
    gQueueCount--;if(gQueueCount<0)gQueueCount=0;
}
static void sync_queue_after_edit(const char* before,const char* after){
    size_t bo[2048],ao[2048];int bn=build_char_offsets(before,bo,2048),an=build_char_offsets(after,ao,2048);
    int pre=0;while(pre<bn&&pre<an){size_t bl=bo[pre+1]-bo[pre],al=ao[pre+1]-ao[pre];if(bl!=al||!bytes_equal(before+bo[pre],after+ao[pre],bl))break;pre++;}
    int suf=0;while(suf<bn-pre&&suf<an-pre){int bi=bn-1-suf,ai=an-1-suf;size_t bl=bo[bi+1]-bo[bi],al=ao[ai+1]-ao[ai];if(bl!=al||!bytes_equal(before+bo[bi],after+ao[ai],bl))break;suf++;}
    int oldEnd=bn-suf,newEnd=an-suf,delta=(newEnd-pre)-(oldEnd-pre);
    if(gQueueCount>0){
        for(int i=0;i<gQueueCount;){
            size_t p=gQueuePos[i],e=p+EMOJI_PLACEHOLDER_CELLS;
            if((int)e<=pre){i++;continue;}
            if((int)p>=oldEnd){gQueuePos[i]=(size_t)((int)p+delta);i++;continue;}
            remove_queue_index(i);
        }
    }
    /* When text actually changed, the end of the changed span is the reliable caret
       position. This does not depend on MyGUI's transient picker focus/cursor state. */
    if(delta!=0||oldEnd!=pre||newEnd!=pre){gComposeCursor=(size_t)newEnd;gComposeCursorValid=1;gComposeCursorExplicit=1;}
    else if(!gComposeCursorValid){gComposeCursor=(size_t)an;gComposeCursorValid=1;}
    snapshot_edit_text();
}
static int emoji_icon_px(int slot){int icon=gChatEmojiPx;if(icon>slot-4)icon=slot-4;if(icon<6)icon=6;return icon;}
static int compose_anchor_px(const char* text,const size_t* offs,int chars,int targetIndex){
    if(!text||!offs||targetIndex<0||targetIndex>=gQueueCount)return 0;
    size_t pos=gQueuePos[targetIndex];if(pos>(size_t)chars)pos=chars;
    return safe_prefix_px(text,offs[pos]); /* the SAME spaces MyGUI draws, no substitute lane */
}
static void refresh_queue_overlay(){
    /* RC44: PNG uses actual native prefix width and live client inset; clip, never clamp. */
    void* layer=findw("BTWCommandEmojiLayer");
    if(layer!=gCommandOwner){gCommandOwner=layer;reset_image_cache();memset(gQueueImages,0,sizeof(gQueueImages));}
    void* edit=findw("edit_Command");if(!layer||!edit)return;update_chat_metrics();
    void* client=pGetClientWidget?pGetClientWidget(edit):edit;
    int originX=BtwUiLeft(client)-BtwUiLeft(layer),originY=BtwUiTop(client)-BtwUiTop(layer);
    int W=BtwUiWidth(client);if(W<=0)return;
    int fh=pGetFontHeight?pGetFontHeight(edit):gChatFontHeight;if(fh<12)fh=12;if(fh>30)fh=30;
    int icon=emoji_icon_px(safe_slot_px());
    int maxX=W-icon-2;if(maxX<0)maxX=0;
    const char* text=current_edit_text();if(!text)text="";
    size_t offs[2048];int chars=build_char_offsets(text,offs,2048);
    int scrollX=pGetHScrollPosition?(int)pGetHScrollPosition(edit):0;
    for(int i=0;i<MAX_QUEUE;i++){
        if(i<gQueueCount){
            if(!gQueueImages[i]){char n[32];_snprintf(n,sizeof(n),"BTWQ%02d",i);gQueueImages[i]=make_image(layer,n,0,0,icon);if(gQueueImages[i])logline("EMOJI OVERLAY: widget created");}
            if(gQueueImages[i]){
                configure_image(gQueueImages[i],gQueue[i]);
                IntSize point;
                if(!native_text_point(edit,gQueuePos[i],&point)){pWidgetVisible(gQueueImages[i],0);continue;}
                int x=point.w-1+2-BtwUiLeft(layer),y=point.h-icon/2-BtwUiTop(layer);
                int visible=x>=originX&&x+icon<=originX+W;
                pWidgetSetCoord(gQueueImages[i],x,y,icon,icon);pWidgetVisible(gQueueImages[i],visible?1:0);
            }
        }else if(gQueueImages[i]) pWidgetVisible(gQueueImages[i],0);
    }
}
static int char_is_space_at(const char* s,const size_t* off,int idx){
    if(!s||!off||idx<0)return 1;size_t b=off[idx];char c=s[b];return c==' '||c=='\t'||c=='\r'||c=='\n';
}
static size_t normalize_cursor_outside_emoji(size_t pos){
    /* Cursor at emojiStart also belongs to that atomic 3-cell block. */
    for(int i=0;i<gQueueCount;i++)if(pos>=gQueuePos[i]&&pos<gQueuePos[i]+EMOJI_PLACEHOLDER_CELLS)return gQueuePos[i]+EMOJI_PLACEHOLDER_CELLS;return pos;
}
static void hide_picker(void);
static void sort_queue_by_pos(){
    for(int i=1;i<gQueueCount;i++){int id=gQueue[i];size_t pos=gQueuePos[i];int j=i-1;while(j>=0&&gQueuePos[j]>pos){gQueue[j+1]=gQueue[j];gQueuePos[j+1]=gQueuePos[j];j--;}gQueue[j+1]=id;gQueuePos[j+1]=pos;}
}
static size_t reuse_group_trailing_separator(const char* text,const size_t* offs,int total,size_t pos,int* reused){
    if(reused)*reused=0;if(!text||!offs||pos==0||pos>(size_t)total)return pos;
    if(!char_is_space_at(text,offs,(int)pos-1))return pos;
    for(int i=0;i<gQueueCount;i++)if(gQueuePos[i]+EMOJI_PLACEHOLDER_CELLS==pos-1){if(reused)*reused=1;return pos-1;}
    return pos;
}
static void queue_emoji(int id){
    /* RC44: append four native spaces owned by the PNG plus one ordinary separator.
       EditBox is the text source; never overwrite a stale TextBox caption. */
    if(!valid_emoji(id)||gQueueCount>=MAX_QUEUE)return;
    void* edit=findw("edit_Command");if(!edit)return;
    char srcText[1900];const char* cur=current_edit_text();size_t n=strlen(cur);if(n>=sizeof(srcText)){logline("RC44 emoji insertion refused: draft byte limit; text preserved");return;}memcpy(srcText,cur,n);srcText[n]=0;
    size_t offs[2048];int total=build_char_offsets(srcText,offs,2048);
    int leftGap=(total>0&&!char_is_space_at(srcText,offs,total-1))?1:0;
    size_t cutByte=offs[total];int added=leftGap+EMOJI_PLACEHOLDER_CELLS+1;
    if(cutByte+(size_t)added+1>=sizeof(srcText))return;
    char out[1900];memcpy(out,srcText,cutByte);size_t o=cutByte;
    if(leftGap)out[o++]=' ';
    size_t emojiPos=(size_t)total+(size_t)leftGap;
    for(int k=0;k<EMOJI_PLACEHOLDER_CELLS;k++)out[o++]=' ';
    out[o++]=' ';out[o]=0; /* permanent ordinary gap after PNG */
    gQueue[gQueueCount]=id;gQueuePos[gQueueCount]=emojiPos;gQueueCount++;sort_queue_by_pos();
    set_edit_text(out);
    size_t newChars=emojiPos+EMOJI_PLACEHOLDER_CELLS+1;gComposeCursor=newChars;gComposeCursorValid=1;gComposeCursorExplicit=0;
    if(pSetTextCursor)pSetTextCursor(edit,newChars);
    /* Picker remains open until an explicit user close. */
    void* im=pInputInstance?pInputInstance():0;if(im&&pSetKeyFocus)pSetKeyFocus(im,edit);
    snapshot_edit_text();refresh_queue_overlay();
    logf("emoji queue pos = %d",(int)emojiPos);
    logf("emoji compose chars = %d",(int)newChars);
    logf("emoji queued = %d",id);
}
static int char_at_is_ascii_space(const char* cur,const size_t* offs,int chars,int idx){
    if(idx<0||idx>=chars)return 0;size_t a=offs[idx],b=offs[idx+1];return b==a+1&&cur[a]==' ';
}
static int build_outgoing_emoji_text(char* out,size_t cap){
    /* RC37: working-DLL serialization. Each queued emoji owns exactly EMOJI_PLACEHOLDER_CELLS characters.
       Everything before/between/after those owned ranges is copied byte-for-byte. */
    const char* cur=current_edit_text();size_t offs[2048];int chars=build_char_offsets(cur,offs,2048);size_t o=0,lastByte=0;sort_queue_by_pos();
    for(int qi=0;qi<gQueueCount;qi++){
        size_t pos=gQueuePos[qi];if(pos>(size_t)chars)pos=(size_t)chars;
        size_t endPos=pos+EMOJI_PLACEHOLDER_CELLS;int ownsPlaceholder=1;
        if(endPos>(size_t)chars)ownsPlaceholder=0;
        if(ownsPlaceholder)for(int k=0;k<EMOJI_PLACEHOLDER_CELLS;k++)if(!char_at_is_ascii_space(cur,offs,chars,(int)pos+k)){ownsPlaceholder=0;break;}
        size_t begin=offs[pos],end=ownsPlaceholder?offs[endPos]:begin;if(begin<lastByte)continue;
        if(o+(begin-lastByte)+1>=cap)return 0;memcpy(out+o,cur+lastByte,begin-lastByte);o+=begin-lastByte;
        char m[24];_snprintf(m,sizeof(m),"[[BTWEMOJI:%03d]]",gQueue[qi]);size_t ml=strlen(m);if(o+ml+1>=cap)return 0;memcpy(out+o,m,ml);o+=ml;lastByte=end;
    }
    size_t srcn=strlen(cur);if(lastByte<srcn){if(o+(srcn-lastByte)+1>=cap)return 0;memcpy(out+o,cur+lastByte,srcn-lastByte);o+=srcn-lastByte;}out[o]=0;return gQueueCount>0;
}
static int prepare_native_emoji_submit(char* out,size_t cap){
    if(gQueueCount<=0)return 0;if(!build_outgoing_emoji_text(out,cap))return 0;
    if(out[0]){int visible=0,markers=0;const char* q=out;while(*q){int ml=0;if(emoji_marker_at(q,&ml)){markers++;q+=ml;continue;}if(color_tag_len(q)){q+=color_tag_len(q);continue;}if(*q!='\r'&&*q!='\n'&&*q!=' '&&*q!='\t')visible++;q+=utf8_bytes((unsigned char)*q);}logf("emoji submit markers = %d",markers);logf("emoji submit text chars = %d",visible);}
    return out[0]!=0;
}
static void sync_rowlock_inline_geometry(void);
static int gTabsExpanded=1;
static void hide_picker(void){void* p=findw("BTWEmojiPicker");if(p&&pWidgetVisible)pWidgetVisible(p,0);}
static void sync_tabs_icon(void){void* t=findw("BTWChatTabsToggleButton");if(!t)return;setprop(t,"ImageTexture",gTabsExpanded?"Textures/ui/btw_tabs_open.png":"Textures/ui/btw_tabs_closed.png");}
static void* gInputGeometryOwner=0;static int gInputDropped=0;
static void sync_tabs_geometry(void){
    void* panel=findw("BTWChatInputPanel");if(!panel)return;
    if(gInputGeometryOwner!=panel){gInputGeometryOwner=panel;gInputDropped=0;}
    int dropped=gTabsExpanded?0:1,dy=(dropped-gInputDropped)*31;
    if(dy){const char* names[]={"edit_Command","BTWCommandEmojiLayer","BTWChatScaleMinusButton","BTWChatScalePlusButton","BTWChatTabsToggleButton"};
        for(int i=0;i<5;i++){void* w=findw(names[i]);if(!w)continue;
            pWidgetSetCoord(w,BtwUiLeft(w)-BtwUiLeft(panel),BtwUiTop(w)-BtwUiTop(panel)+dy,BtwUiWidth(w),BtwUiHeight(w));}
        gInputDropped=dropped;
    }
    sync_rowlock_inline_geometry();
}
static void toggle_tabs(void){
    void* tabs=findw("BTWChatModeTabs");if(!tabs||!pWidgetVisible||!pWidgetGetVisible)return;
    gTabsExpanded=pWidgetGetVisible(tabs)?0:1;pWidgetVisible(tabs,gTabsExpanded?1:0);
    BTWSetGuiPreference175(GUI_CHAT_TABS,gTabsExpanded);
    if(!gTabsExpanded)hide_picker();
    sync_tabs_icon();sync_tabs_geometry();
    logline(gTabsExpanded?"CHAT TABS EXPANDED":"CHAT TABS COLLAPSED");
}
static const int gEmojiIds[29]={101,102,103,104,105,106,107,108,109,110,201,202,203,204,205,206,207,208,209,210,211,212,213,214,215,216,217,218,219};
static void layout_picker_under_chat(){
    void* picker=findw("BTWEmojiPicker");void* edit=findw("edit_Command");if(!picker||!edit||!pWidgetSetCoord)return;
    void* root=BtwUiRoot(edit);if(!root)return;
    int rootX=BtwUiLeft(root),rootY=BtwUiTop(root),rootW=BtwUiWidth(root),rootH=BtwUiHeight(root);if(rootW<220)rootW=220;
    const int icon=36,gap=3,margin=6;int cols=(rootW-(margin*2)+gap)/(icon+gap);if(cols<1)cols=1;if(cols>10)cols=10;
    int rows=(29+cols-1)/cols;int used=cols*icon+(cols-1)*gap;int x0=(rootW-used)/2;if(x0<margin)x0=margin;
    /* MW_Window needs extra vertical room for its frame/caption; generous bottom padding prevents clipping. */
    int pickerH=rows*icon+(rows-1)*gap+44;if(pickerH<86)pickerH=86;
    pWidgetSetCoord(picker,rootX,rootY+rootH+2,rootW,pickerH);
    for(int i=0;i<29;i++){char n[8];_snprintf(n,sizeof(n),"I%03d",gEmojiIds[i]);void* e=findw(n);if(!e)continue;int col=i%cols,row=i/cols;pWidgetSetCoord(e,x0+col*(icon+gap),8+row*(icon+gap),icon,icon);}
}
static void show_picker(){
    void* w=findw("BTWEmojiPicker");if(!w||!gTabsExpanded)return;unsigned char on=pWidgetGetVisible?(!pWidgetGetVisible(w)):1;
    BTWSetGuiPreference175(GUI_EMOJI_PICKER,on);
    if(on)layout_picker_under_chat();
    pWidgetVisible(w,on);logline(on?"EMOJI BOTTOM WINDOW OPEN ALIGNED":"EMOJI BOTTOM WINDOW CLOSED");
}
static void sync_chat_preferences175(void){
    void* tabs=findw("BTWChatModeTabs");
    gTabsExpanded=BTWGuiPreference175(GUI_CHAT_TABS,gTabsExpanded);
    if(tabs&&pWidgetGetVisible(tabs)!=gTabsExpanded){pWidgetVisible(tabs,gTabsExpanded);sync_tabs_icon();}
    void* picker=findw("BTWEmojiPicker");
    int show=gTabsExpanded&&BTWGuiPreference175(GUI_EMOJI_PICKER,0);
    if(picker&&pWidgetGetVisible(picker)!=show){if(show)layout_picker_under_chat();pWidgetVisible(picker,show);}
}
static void remember_chat_draft(void){const char* t=current_edit_text();if(!t)t="";size_t n=strlen(t);if(n>=sizeof(gChatDraft))n=sizeof(gChatDraft)-1;memcpy(gChatDraft,t,n);gChatDraft[n]=0;}
static int is_chat_ui_child(void* w){
    for(int i=0;w&&i<14;i++,w=pWidgetParent?pWidgetParent(w):0){const char* n=widget_name(w);if(ends(n,"edit_Command")||ends(n,"BTWChatInputPanel")||ends(n,"BTWEmojiPicker")||ends(n,"BTWChatModeTabs"))return 1;}return 0;
}
static void normalize_sdl_point(int* x,int* y){
    if(!x||!y||!pSDLGetWindowSize)return;void* win=gSDLWindow;if(!win&&pSDLGetKeyboardFocus)win=pSDLGetKeyboardFocus();if(!win)return;gSDLWindow=win;
    int sw=0,sh=0;pSDLGetWindowSize(win,&sw,&sh);if(sw<=0||sh<=0)return;void* gui=pGuiInstance?pGuiInstance():0;if(!gui)return;
    int vw=pViewWidth?pViewWidth(gui):0,vh=pViewHeight?pViewHeight(gui):0;if(vw<=0||vh<=0)return;
    if(vw!=sw)*x=(int)(((long long)*x*vw)/sw);if(vh!=sh)*y=(int)(((long long)*y*vh)/sh);
}
/* Working-DLL wrappers: remember what the engine wants, but do not let it reclaim the mouse while chat owns it. */
static int hook_sdl_relative(int relative){if(relative>=0)gRequestedRelative=relative;return origSDLSetRelativeMouseMode?origSDLSetRelativeMouseMode(gChatInputCaptured?0:relative):0;}
static int hook_sdl_show_cursor(int toggle){
    if(toggle>=0)gRequestedShowCursor=toggle;
    return origSDLShowCursor?origSDLShowCursor(gChatInputCaptured&&toggle>=0?1:toggle):0;
}
static void hook_sdl_window_grab(void* win,int grab){if(win)gSDLWindow=win;gRequestedGrab=grab; if(origSDLSetWindowGrab)origSDLSetWindowGrab(win,gChatInputCaptured?0:grab);}
static void chat_capture_input(void){
    if(gChatInputCaptured)return;void* im=pInputInstance?pInputInstance():0;void* edit=findw("edit_Command");
    gChatInputCaptured=1; /* Set first so hooked engine calls cannot race the transition. */
    if(origSDLSetRelativeMouseMode)origSDLSetRelativeMouseMode(0);if(pSDLCaptureMouse)pSDLCaptureMouse(0);
    void* win=pSDLGetKeyboardFocus?pSDLGetKeyboardFocus():gSDLWindow;if(win)gSDLWindow=win;if(win&&origSDLSetWindowGrab)origSDLSetWindowGrab(win,0);
    if(pPointerInstance&&pPointerVisible){void* pm=pPointerInstance();if(pm){gPrevPointerVisible=pPointerIsVisible?pPointerIsVisible(pm):0;pPointerVisible(pm,0);}}
    /* The engine already installed its SDL cursor and hotspot. Keep that same
       native cursor when releasing the mouse for chat, including scaled views. */
    if(origSDLShowCursor)origSDLShowCursor(1);
    if(im&&pResetMouseCapture)pResetMouseCapture(im);if(im&&edit&&pSetKeyFocus)pSetKeyFocus(im,edit);if(pSDLStartTextInput)pSDLStartTextInput();
    logline("CHAT UI ACTIVATED BY Y/edit_Command + WORKING-DLL SDL MOUSE RELEASE");
    void* hist=findw("list_History");void* layer=findw("BTWEmojiInlineLayer");
    if(hist){char b[128];_snprintf(b,sizeof(b),"CHAT GEOMETRY history w=%d h=%d",BtwUiWidth(hist),BtwUiHeight(hist));b[sizeof(b)-1]=0;logline(b);}
    if(layer){char b[128];_snprintf(b,sizeof(b),"CHAT GEOMETRY emoji-layer w=%d h=%d",BtwUiWidth(layer),BtwUiHeight(layer));b[sizeof(b)-1]=0;logline(b);}
}
static void chat_release_input(void){
    if(!gChatInputCaptured)return;gChatInputCaptured=0; /* wrappers stop forcing before exact restore */
    if(origSDLSetRelativeMouseMode)origSDLSetRelativeMouseMode(gRequestedRelative);if(gSDLWindow&&origSDLSetWindowGrab)origSDLSetWindowGrab(gSDLWindow,gRequestedGrab);if(origSDLShowCursor)origSDLShowCursor(gRequestedShowCursor);
    if(pPointerInstance&&pPointerVisible){void* pm=pPointerInstance();if(pm)pPointerVisible(pm,gPrevPointerVisible?1:0);}gLastMouseX=gLastMouseY=0;
    logline("CHAT UI CLOSED: engine-requested SDL mouse states restored");
}
static void set_scale_buttons_visible(int on){void* a=findw("BTWChatScaleMinusButton");void* b=findw("BTWChatScalePlusButton");if(a)pWidgetVisible(a,on?1:0);if(b)pWidgetVisible(b,on?1:0);}
static void capture_compose_cursor_widget(int explicitClick){
    void* edit=findw("edit_Command");if(!edit)return;const char* t=current_edit_text();size_t total=utf8_chars(t,strlen(t));
    size_t c=pGetTextCursor?pGetTextCursor(edit):total;if(c>total)c=total;
    /* This MyGUI build transiently reports cursor 0 when focus moves through the emoji picker.
       Never overwrite a known compose position with that transient zero. A direct click in
       edit_Command is the only case where zero is accepted as an intentional caret position. */
    if(!explicitClick&&c==0&&total>0){
        if(gComposeCursorValid&&gComposeCursor<=total)return;
        c=total;
    }
    gComposeCursor=c;gComposeCursorValid=1;if(explicitClick)gComposeCursorExplicit=1;
}
static void capture_compose_cursor_force(){capture_compose_cursor_widget(0);}
static void capture_compose_cursor(){
    if(gQueueCount>0&&gComposeCursorValid)return;capture_compose_cursor_widget(0);
}
static void refocus_edit(){void* im=pInputInstance?pInputInstance():0;void* edit=findw("edit_Command");if(im&&edit&&BtwUiVisible(edit)&&pSetKeyFocus){pSetKeyFocus(im,edit);if(gComposeCursorValid&&pSetTextCursor)pSetTextCursor(edit,gComposeCursor);}}
static void mode_command(const char* cmd){remember_chat_draft();if(send_command(cmd)){gRestoreDraft=1;logline("CHAT MODE SENT; DRAFT PRESERVED");}}

static void sync_rowlock_inline_geometry(void);
static void render_history(void);
static void apply_chat_scale(int delta){
    update_chat_metrics();int nh=gChatFontHeight+delta;if(nh<12)nh=12;if(nh>28)nh=28;if(nh==gChatFontHeight)return;gChatFontHeight=nh;update_chat_metrics();render_history();refresh_queue_overlay();logf("chat font height = %d",gChatFontHeight);
}
static int action_widget(void* start){
    ULONGLONG now=GetTickCount64();if(now-gLastActionAt<55)return 1;
    for(int depth=0;start&&depth<10;depth++,start=pWidgetParent?pWidgetParent(start):0){
        const char* n=widget_name(start);
        if(ends(n,"BTWChatEmojiButton")){remember_prefix(n,"BTWChatEmojiButton");gLastActionAt=now;capture_compose_cursor();show_picker();return 1;}
        if(ends(n,"BTWChatTabsToggleButton")){remember_prefix(n,"BTWChatTabsToggleButton");gLastActionAt=now;toggle_tabs();return 1;}
        if(ends(n,"BTWChatScaleMinusButton")){remember_prefix(n,"BTWChatScaleMinusButton");gLastActionAt=now;apply_chat_scale(-2);logline("chat scale minus clicked");refocus_edit();return 1;}
        if(ends(n,"BTWChatScalePlusButton")){remember_prefix(n,"BTWChatScalePlusButton");gLastActionAt=now;apply_chat_scale(2);logline("chat scale plus clicked");refocus_edit();return 1;}
        if(ends(n,"BTWChatRPButton")){remember_prefix(n,"BTWChatRPButton");gLastActionAt=now;mode_command("/rp");refocus_edit();return 1;}
        if(ends(n,"BTWChatPMButton")){remember_prefix(n,"BTWChatPMButton");gLastActionAt=now;mode_command("/pmui");refocus_edit();return 1;}
        if(ends(n,"BTWChatGlobalButton")){remember_prefix(n,"BTWChatGlobalButton");gLastActionAt=now;mode_command("/g");refocus_edit();return 1;}
        if(ends(n,"BTWChatGroupButton")){remember_prefix(n,"BTWChatGroupButton");gLastActionAt=now;mode_command("/gr");refocus_edit();return 1;}
        int id=parse_emoji_widget(n);if(id){if(strlen(n)>4)remember_prefix(n,n+strlen(n)-4);gLastActionAt=now;queue_emoji(id);return 1;}
    }return 0;
}
static int point_in(void* w,int x,int y){return BtwUiPoint(w,x,y);}
static void seed_prefix_from_keyfocus(void){if(!pInputInstance||!pKeyFocus)return;void* w=pKeyFocus(pInputInstance());for(int i=0;w&&i<10;i++,w=pWidgetParent?pWidgetParent(w):0){const char* n=widget_name(w);if(ends(n,"edit_Command")){remember_prefix(n,"edit_Command");return;}if(ends(n,"BTWChatInputPanel")){remember_prefix(n,"BTWChatInputPanel");return;}}}
static int direct_hit(int x,int y){
    /* RC20: geometry is authoritative while Y is open.
       MyGUI mouse-focus may remain stale until Inventory enables the engine GUI cursor path. */
    seed_prefix_from_keyfocus();
    static const char* names[]={"BTWChatTabsToggleButton","BTWChatScaleMinusButton","BTWChatScalePlusButton","BTWChatRPButton","BTWChatPMButton","BTWChatGlobalButton","BTWChatGroupButton","BTWChatEmojiButton"};
    for(int i=0;i<(gTabsExpanded?8:3);i++){void* w=findw(names[i]);if(point_in(w,x,y)){action_widget(w);return 1;}}
    if(BtwUiVisible(findw("BTWEmojiPicker")))for(int i=0;i<29;i++){char n[8];_snprintf(n,sizeof(n),"I%03d",gEmojiIds[i]);void* w=findw(n);if(point_in(w,x,y)){action_widget(w);return 1;}}
    return 0;
}
static int direct_hit_sdl(int x,int y){normalize_sdl_point(&x,&y);return direct_hit(x,y);}

static int shop_marker_prefix(const char* p,int* open,size_t* prefix){if(starts(p,"[[BTWSHOP:OPEN:")){*open=1;*prefix=sizeof("[[BTWSHOP:OPEN:")-1;return 1;}if(starts(p,"[[BTWSHOP:CANCEL:")){*open=0;*prefix=sizeof("[[BTWSHOP:CANCEL:")-1;return 1;}return 0;}
static int strip_shop_transport(const char* in,char* out,size_t cap){
    size_t o=0;const char* p=in;while(p&&*p&&o+1<cap){int open=0;size_t prefix=0;if(shop_marker_prefix(p,&open,&prefix)){const char* e=ccfind(p+prefix,"]]" );if(e){char token[96];size_t n=(size_t)(e-(p+prefix));if(n<sizeof(token)){memcpy(token,p+prefix,n);token[n]=0;if(gPendingToken[0]&&!strcmp(token,gPendingToken)){gPendingToken[0]=0;if(open)open_store();else logline("shop flow closed by server");}}p=e+2;continue;}}out[o++]=*p++;}out[o]=0;return (int)o;
}
typedef struct { int id,row,xPx; size_t character; } ParsedRowMarker;
static int layout_inline_markers_rowlock(const char* raw,char* out,size_t cap,ParsedRowMarker* markers,int* markerCount,int* rows){
    /* RC39: wrap-aware row-lock layout.
       We compute the SAME visual row/column ownership that the client will use in history,
       including word-wrap and the explicit text<->emoji gap. This prevents emoji from
       dropping by one row after several wrapped chat lines. */
    void* hist=findw("list_History");update_chat_metrics();
    void* client=hist&&pGetClientWidget?pGetClientWidget(hist):hist;
    int maxPx=client?BtwUiWidth(client)-2:0;if(maxPx<80)maxPx=80;
    int gapPx=safe_prefix_px(" ",1);if(gapPx<2)gapPx=2;int slotPx=safe_slot_px();
    size_t o=0;int mc=0,row=0,col=0,rowCount=1,linePx=0;const char* p=raw?raw:"";
    while(p&&*p&&o+1<cap){
        int ct=color_tag_len(p);
        if(ct){if(o+(size_t)ct+1>=cap)break;for(int k=0;k<ct;k++)out[o++]=p[k];out[o]=0;p+=ct;continue;}
        if(*p=='\r'){p++;continue;}
        if(*p=='\n'){
            if(o+2>=cap)break;out[o++]='\n';out[o]=0;
            /* A trailing TES3MP newline terminates the current visible row; it does NOT create
               a second blank emoji row. Internal newlines still create another visible row. */
            if(p[1]){row++;rowCount++;}
            col=0;linePx=0;p++;continue;
        }
        int ml=0,id=emoji_marker_at(p,&ml);
        if(id&&mc<MAX_INLINE){
            int prevText=(col>0&&!render_last_visible_is_gap(out,o));
            int need=slotPx+(prevText?gapPx:0);
            if(linePx>0&&linePx+need>maxPx){if(o+2>=cap)break;out[o++]='\n';out[o]=0;row++;rowCount++;col=0;linePx=0;prevText=0;}
            if(prevText){if(o+2>=cap)break;out[o++]=' ';out[o]=0;col++;linePx+=gapPx;}
            if(linePx>0&&linePx+slotPx>maxPx){if(o+2>=cap)break;out[o++]='\n';out[o]=0;row++;rowCount++;col=0;linePx=0;}
            if(mc<MAX_INLINE){markers[mc].id=id;markers[mc].row=row;markers[mc].xPx=linePx;markers[mc].character=visible_prefix_chars(out,o);mc++;}
            for(int k=0;k<EMOJI_PLACEHOLDER_CELLS&&o+1<cap;k++)out[o++]=' ';out[o]=0;col+=EMOJI_PLACEHOLDER_CELLS;linePx+=slotPx;
            const char* next=p+ml;while(color_tag_len(next))next+=color_tag_len(next);int nextMl=0;int nextEmoji=emoji_marker_at(next,&nextMl);
            if(*next&&*next!='\r'&&*next!='\n'&&*next!=' '&&*next!='\t'&&!nextEmoji){
                if(linePx+gapPx>maxPx){if(o+2>=cap)break;out[o++]='\n';out[o]=0;row++;rowCount++;col=0;linePx=0;}
                else{if(o+2>=cap)break;out[o++]=' ';out[o]=0;col++;linePx+=gapPx;}
            }
            p+=ml;continue;
        }
        if(*p==' '||*p=='\t'){
            if(col==0){p++;continue;}
            if(linePx+gapPx>maxPx){if(o+2>=cap)break;out[o++]='\n';out[o]=0;row++;rowCount++;col=0;linePx=0;p++;continue;}
            out[o++]=' ';out[o]=0;col++;linePx+=gapPx;p++;continue;
        }
        size_t wb=word_bytes_span(p);int wc=word_cells(p);if(wb==0){int n=utf8_bytes((unsigned char)*p);wb=(size_t)n;wc=1;}
        int wordPx=safe_prefix_px(p,wb);
        if(linePx>0&&wordPx<=maxPx&&linePx+wordPx>maxPx){if(o+2>=cap)break;out[o++]='\n';out[o]=0;row++;rowCount++;col=0;linePx=0;}
        if(wordPx<=maxPx){if(o+wb+1>=cap)break;for(size_t k=0;k<wb;k++)out[o++]=p[k];out[o]=0;linePx+=wordPx;col+=wc;p+=wb;continue;}
        const char* q=p;const char* qe=p+wb;
        while(q<qe&&o+1<cap){
            int tag=color_tag_len(q);
            if(tag){if(o+(size_t)tag+1>=cap)break;for(int k=0;k<tag;k++)out[o++]=q[k];out[o]=0;q+=tag;continue;}
            int n=utf8_bytes((unsigned char)*q);int cp=safe_prefix_px(q,(size_t)n);
            if(linePx>0&&linePx+cp>maxPx){if(o+2>=cap)break;out[o++]='\n';out[o]=0;row++;rowCount++;col=0;linePx=0;}
            for(int k=0;k<n&&o+1<cap;k++)out[o++]=q[k];out[o]=0;linePx+=cp;col++;q+=n;
        }
        p+=wb;
    }
    out[o]=0;if(markerCount)*markerCount=mc;if(rows)*rows=rowCount;return (int)o;
}
typedef struct { int id; long long line; int xPx; size_t character; } RowLockEmojiExact;
static RowLockEmojiExact gRowLockExact[MAX_INLINE];
static int gRowLockExactCount=0;
static int alloc_rowlock_slot(void){
    if(gRowLockExactCount<MAX_INLINE)return gRowLockExactCount++;
    if(gInlineImages[0]&&pWidgetVisible)pWidgetVisible(gInlineImages[0],0);
    for(int i=1;i<MAX_INLINE;i++){gRowLockExact[i-1]=gRowLockExact[i];gInlineImages[i-1]=gInlineImages[i];gInlineImages[i]=0;}
    return MAX_INLINE-1;
}
static void add_rowlock_marker(const ParsedRowMarker* m,long long base){
    int slot=alloc_rowlock_slot();gRowLockExact[slot].id=m->id;gRowLockExact[slot].line=base+m->row;gRowLockExact[slot].xPx=m->xPx;gRowLockExact[slot].character=m->character;
}
static int history_emoji_size(void* hist){(void)hist;return emoji_icon_px(safe_slot_px());}
static void sync_rowlock_inline_geometry(void){
    /* RC43: list_History is TextAlign=Left Top in tes3mp_chat.layout.
       Therefore PNG row Y MUST use the same top-origin coordinate system as the text:
         y = row * FontHeight - native VScroll + row-centering
       No bottom-relative gHistoryLine geometry is allowed here. The exact row number was
       captured while building the same display string that is passed to native addText().
       Text and PNG therefore share one row index and one scroll coordinate system. */
    void* layer=findw("BTWEmojiInlineLayer");void* hist=findw("list_History");
    if(layer!=gInlineOwner){gInlineOwner=layer;reset_image_cache();memset(gInlineImages,0,sizeof(gInlineImages));gInlineUsed=0;}
    if(!layer||!hist){hide_inline_images();return;}
    if(!gHistoryRendering&&gHistoryOwner==hist&&gHistoryRaw[0]){const void* u=pGetCaption(hist);const char* t=u?pUStringUtf8(u):0;
        if(t&&!*t){gHistoryRaw[0]=0;gRowLockExactCount=0;hide_inline_images();return;}}
    update_chat_metrics();
    int W=BtwUiWidth(layer),H=BtwUiHeight(layer);if(W<=0||H<=0)return;
    int lh=pGetFontHeight?pGetFontHeight(hist):gChatFontHeight;if(lh<10)lh=10;if(lh>28)lh=28;
    int sz=history_emoji_size(hist);
    int scrollX=pGetHScrollPosition?(int)pGetHScrollPosition(hist):0;
    int scrollY=pGetVScrollPosition?(int)pGetVScrollPosition(hist):0;
    gLastHistoryScrollX=scrollX;gLastHistoryScrollY=scrollY;
    void* client=pGetClientWidget?pGetClientWidget(hist):hist;
    int padX=BtwUiLeft(client)-BtwUiLeft(layer),padY=BtwUiTop(client)-BtwUiTop(layer);
    W=BtwUiWidth(client);H=BtwUiHeight(client);
    int clientRight=W-HISTORY_RIGHT_INSET;if(clientRight<40)clientRight=W;
    for(int i=0;i<gRowLockExactCount;i++){
        IntSize point;
        if(!native_text_point(hist,gRowLockExact[i].character,&point)){if(gInlineImages[i])pWidgetVisible(gInlineImages[i],0);continue;}
        int x=point.w-1+2-BtwUiLeft(layer);
        int y=point.h-sz/2-BtwUiTop(layer);
        int visible=(y>=padY&&y+sz<=padY+H&&x>=padX&&x+sz<=padX+W);
        if(!gInlineImages[i]&&visible){char n[32];_snprintf(n,sizeof(n),"BTWInline%03d",i);gInlineImages[i]=make_image(layer,n,x,y,sz);}
        if(gInlineImages[i]){configure_image(gInlineImages[i],gRowLockExact[i].id);pWidgetSetCoord(gInlineImages[i],x,y,sz,sz);pWidgetVisible(gInlineImages[i],visible?1:0);}
    }
    for(int i=gRowLockExactCount;i<MAX_INLINE;i++)if(gInlineImages[i])pWidgetVisible(gInlineImages[i],0);
    gInlineUsed=gRowLockExactCount;gHistoryW=BtwUiWidth(layer);gHistoryH=BtwUiHeight(layer);
}
static void store_chat_message(const char* raw){
    if(!raw||!*raw)return;if(gChatMessageCount>=MAX_CHAT_MESSAGES){for(int i=1;i<MAX_CHAT_MESSAGES;i++)memcpy(gChatMessages[i-1].raw,gChatMessages[i].raw,MAX_CHAT_RAW);gChatMessageCount=MAX_CHAT_MESSAGES-1;}
    size_t n=strlen(raw);if(n>=MAX_CHAT_RAW)n=MAX_CHAT_RAW-1;memcpy(gChatMessages[gChatMessageCount].raw,raw,n);gChatMessages[gChatMessageCount].raw[n]=0;gChatMessages[gChatMessageCount].firstRow=0;gChatMessages[gChatMessageCount].rowCount=1;gChatMessageCount++;
}
static int render_put(char* out,size_t cap,size_t* o,const char* bytes,int n){if(*o+(size_t)n+1>=cap)return 0;for(int i=0;i<n;i++)out[(*o)++]=bytes[i];out[*o]=0;return 1;}
static int render_newline(char* out,size_t cap,size_t* o,int* row,int* col){char c='\n';if(!render_put(out,cap,o,&c,1))return 0;(*row)++;*col=0;return 1;}
static int word_cells(const char* p){int cells=0;while(p&&*p){int ml=0;if(emoji_marker_at(p,&ml)||*p=='\r'||*p=='\n'||*p==' '||*p=='\t')break;int ct=color_tag_len(p);if(ct){p+=ct;continue;}p+=utf8_bytes((unsigned char)*p);cells++;}return cells;}
static size_t word_bytes_span(const char* p){const char* b=p;while(p&&*p){int ml=0;if(emoji_marker_at(p,&ml)||*p=='\r'||*p=='\n'||*p==' '||*p=='\t')break;int ct=color_tag_len(p);if(ct){p+=ct;continue;}p+=utf8_bytes((unsigned char)*p);}return (size_t)(p-b);}
static int render_newline_px(char* out,size_t cap,size_t* o,int* row,int* col,int* linePx){if(!render_newline(out,cap,o,row,col))return 0;*linePx=0;return 1;}
static void render_message(const char* raw,int msgIndex,int baseRow,int maxPx,char* out,size_t cap,size_t* o,int* row,int* col,int* linePx){
    const char* p=raw;int gapPx=safe_prefix_px(" ",1);if(gapPx<2)gapPx=2;int slotPx=safe_slot_px();
    while(p&&*p&&*o+1<cap){
        int ct=color_tag_len(p);if(ct){if(!render_put(out,cap,o,p,ct))return;p+=ct;continue;}
        if(*p=='\r'){p++;continue;}if(*p=='\n'){if(!render_newline_px(out,cap,o,row,col,linePx))return;p++;continue;}
        int ml=0,id=emoji_marker_at(p,&ml);if(id){
            int prevText=(*col>0&&!render_last_visible_is_gap(out,*o));
            int need=slotPx+(prevText?gapPx:0);if(*linePx>0&&*linePx+need>maxPx){if(!render_newline_px(out,cap,o,row,col,linePx))return;prevText=0;}
            if(prevText){char gap=' ';if(!render_put(out,cap,o,&gap,1))return;(*col)++;*linePx+=gapPx;}
            if(*linePx>0&&*linePx+slotPx>maxPx)if(!render_newline_px(out,cap,o,row,col,linePx))return;
            if(gRenderEmojiCount<MAX_RENDER_EMOJI){RenderEmoji* e=&gRenderEmoji[gRenderEmojiCount++];e->id=id;e->row=*row;e->localRow=*row-baseRow;e->col=*col;e->msg=msgIndex;e->xPx=*linePx;e->textOffset=*o;}
            char sp[EMOJI_PLACEHOLDER_CELLS];for(int k=0;k<EMOJI_PLACEHOLDER_CELLS;k++)sp[k]=' ';if(!render_put(out,cap,o,sp,EMOJI_PLACEHOLDER_CELLS))return;*col+=EMOJI_PLACEHOLDER_CELLS;*linePx+=slotPx;
            const char* next=p+ml;int nextMl=0;while(color_tag_len(next))next+=color_tag_len(next);int nextEmoji=emoji_marker_at(next,&nextMl);
            if(*next&&*next!='\r'&&*next!='\n'&&*next!=' '&&*next!='\t'&&!nextEmoji){if(*linePx+gapPx>maxPx){if(!render_newline_px(out,cap,o,row,col,linePx))return;}else{char gap=' ';if(!render_put(out,cap,o,&gap,1))return;(*col)++;*linePx+=gapPx;}}
            p+=ml;continue;
        }
        if(*p==' '||*p=='\t'){
            if(*col==0){p++;continue;}if(*linePx+gapPx>maxPx){if(!render_newline_px(out,cap,o,row,col,linePx))return;p++;continue;}char sp=' ';if(!render_put(out,cap,o,&sp,1))return;(*col)++;*linePx+=gapPx;p++;continue;
        }
        size_t wb=word_bytes_span(p);int wc=word_cells(p);if(wb==0){int n=utf8_bytes((unsigned char)*p);wb=(size_t)n;wc=1;}
        int wordPx=safe_prefix_px(p,wb);
        if(*linePx>0&&wordPx<=maxPx&&*linePx+wordPx>maxPx)if(!render_newline_px(out,cap,o,row,col,linePx))return;
        if(wordPx<=maxPx){if(!render_put(out,cap,o,p,(int)wb))return;*linePx+=wordPx;*col+=wc;p+=wb;continue;}
        const char* q=p;const char* qe=p+wb;while(q<qe){int tag=color_tag_len(q);if(tag){if(!render_put(out,cap,o,q,tag))return;q+=tag;continue;}int n=utf8_bytes((unsigned char)*q);int cp=safe_prefix_px(q,(size_t)n);if(*linePx>0&&*linePx+cp>maxPx)if(!render_newline_px(out,cap,o,row,col,linePx))return;if(!render_put(out,cap,o,q,n))return;*linePx+=cp;(*col)++;q+=n;}p+=wb;
    }
}
static void layout_inline_images(int totalRows){
    (void)totalRows;void* layer=findw("BTWEmojiInlineLayer");void* hist=findw("list_History");if(layer!=gInlineOwner){gInlineOwner=layer;reset_image_cache();memset(gInlineImages,0,sizeof(gInlineImages));gInlineUsed=0;}if(!layer||!hist){hide_inline_images();return;}
    int w=BtwUiWidth(layer),h=BtwUiHeight(layer);int line=gChatFontHeight;if(line<10)line=10;int slot=emoji_slot_width(hist);int icon=emoji_icon_px(slot);int used=0;
    int scrollY=pGetVScrollPosition?(int)pGetVScrollPosition(hist):0;int scrollX=pGetHScrollPosition?(int)pGetHScrollPosition(hist):0;gLastHistoryScrollX=scrollX;gLastHistoryScrollY=scrollY;
    const int padX=2,padY=2;int clientRight=w-HISTORY_RIGHT_INSET;if(clientRight<40)clientRight=w;
    for(int i=0;i<gRenderEmojiCount&&used<MAX_INLINE;i++){
        RenderEmoji* e=&gRenderEmoji[i];if(e->msg<0||e->msg>=gChatMessageCount)continue;ChatMessageRecord* m=&gChatMessages[e->msg];if(e->localRow<0||e->localRow>=m->rowCount)continue;
        int x=padX+e->xPx-scrollX+(slot-icon)/2;int y=padY+e->row*line-scrollY+(line-icon)/2;
        if(x+icon<0||x>clientRight||y+icon<0||y>h)continue;
        if(!gInlineImages[used]){char n[32];_snprintf(n,sizeof(n),"BTWInline%03d",used);gInlineImages[used]=make_image(layer,n,x,y,icon);}if(gInlineImages[used]){configure_image(gInlineImages[used],e->id);gInlineX[used]=x;gInlineY[used]=y;pWidgetSetCoord(gInlineImages[used],x,y,icon,icon);pWidgetVisible(gInlineImages[used],1);}used++;
    }
    for(int i=used;i<MAX_INLINE;i++)if(gInlineImages[i])pWidgetVisible(gInlineImages[i],0);gInlineUsed=used;
}
static void render_history(){
    if(gHistoryRendering)return;void* hist=findw("list_History");if(!hist)return;
    gHistoryRendering=1;
    if(gHistoryOwner!=hist){gHistoryOwner=hist;gHistoryRaw[0]=0;
        const void* u=pGetCaption(hist);const char* text=u?pUStringUtf8(u):0;
        if(text){size_t n=strlen(text);if(n>=sizeof(gHistoryRaw))n=sizeof(gHistoryRaw)-1;memcpy(gHistoryRaw,text,n);gHistoryRaw[n]=0;}}
    update_chat_metrics();
    int oldScroll=pGetVScrollPosition?(int)pGetVScrollPosition(hist):0;
    size_t oldRange=pGetVScrollRange?pGetVScrollRange(hist):0;int follow=oldRange<=1||(size_t)(oldScroll+1)>=oldRange;
    ParsedRowMarker markers[MAX_INLINE];int mc=0,rows=1;
    layout_inline_markers_rowlock(gHistoryRaw,gRenderText,sizeof(gRenderText),markers,&mc,&rows);
    setprop(hist,"MaxTextLength","65535");set_widget_text(hist,gRenderText);
    gRowLockExactCount=0;for(int i=0;i<mc;i++)add_rowlock_marker(&markers[i],0);
    gHistoryLine=rows;if(pSetVScrollPosition){size_t range=pGetVScrollRange?pGetVScrollRange(hist):0;pSetVScrollPosition(hist,follow?(range?range-1:0):(size_t)oldScroll);}
    sync_rowlock_inline_geometry();gHistoryRendering=0;
}
static void append_history_raw(const char* raw){
    size_t n=strlen(raw),have=strlen(gHistoryRaw),limit=sizeof(gHistoryRaw)-1;
    /* Drop oldest complete lines; never invent a separator between native append fragments. */
    if(n>limit){raw+=n-limit;n=limit;while(n&&((unsigned char)*raw&0xc0)==0x80){raw++;n--;}}
    while(have+n>limit){char* nl=0;for(char* q=gHistoryRaw;*q;q++)if(*q=='\n'){nl=q;break;}
        size_t cut=nl?(size_t)(nl-gHistoryRaw)+1:have;
        for(size_t i=0;i<=have-cut;i++)gHistoryRaw[i]=gHistoryRaw[i+cut];have-=cut;}
    memcpy(gHistoryRaw+have,raw,n);gHistoryRaw[have+n]=0;
}
static void fit_chat_history_width(){
    void* hist=findw("list_History");void* layer=findw("BTWEmojiInlineLayer");if(!hist||!layer||!pWidgetParent||!pGetClientWidget)return;
    void* parent=pWidgetParent(hist);void* client=parent?pGetClientWidget(parent):0;if(!client)return;
    int left=BtwUiLeft(hist)-BtwUiLeft(client);if(left<0||left>32)return;
    int width=BtwUiWidth(client)-left-5;if(width<80||width==BtwUiWidth(hist))return;
    int top=BtwUiTop(hist)-BtwUiTop(client);
    pWidgetSetCoord(hist,left,top,width,BtwUiHeight(hist));
    pWidgetSetCoord(layer,left,top,width,BtwUiHeight(layer));
    render_history();
}
static void scroll_chat_wheel(int wheel,int flipped){
    void* hist=findw("list_History");if(!hist||!pGetVScrollRange||!pGetVScrollPosition||!pSetVScrollPosition)return;
    if(wheel>32)wheel=32;if(wheel< -32)wheel=-32;if(flipped)wheel=-wheel;
    size_t range=pGetVScrollRange(hist);long long max=range?(long long)range-1:0;
    int height=pGetFontHeight?pGetFontHeight(hist):16;if(height<8||height>80)height=16;
    long long pos=(long long)pGetVScrollPosition(hist)-(long long)wheel*height*3;
    if(pos<0)pos=0;if(pos>max)pos=max;pSetVScrollPosition(hist,(size_t)pos);
    sync_rowlock_inline_geometry();
}
static void chat_sync_state(void){
    if(!pInputInstance||!pKeyFocus)return;void* im=pInputInstance();void* edit=findw("edit_Command");int open=edit&&BtwUiVisible(edit);void* focus=pKeyFocus(im);
    void* histWatch=findw("list_History");void* layerWatch=findw("BTWEmojiInlineLayer");if(histWatch&&layerWatch&&BtwUiVisible(histWatch))sync_rowlock_inline_geometry();
    if(open){
        fit_chat_history_width();
        sync_chat_preferences175();
        sync_tabs_geometry();
        if(!gChatFocusSeen){gChatFocusSeen=1;chat_capture_input();update_chat_metrics();render_history();snapshot_edit_text();}
        if(!is_chat_ui_child(focus)&&pSetKeyFocus){pSetKeyFocus(im,edit);if(gComposeCursorValid&&pSetTextCursor)pSetTextCursor(edit,gComposeCursor);focus=pKeyFocus(im);}if(focus==edit){const char* now=current_edit_text();if(strcmp(gEditSnapshot,now))sync_queue_after_edit(gEditSnapshot,now);capture_compose_cursor();}set_scale_buttons_visible(1);
        if(gRestoreDraft){set_edit_text(gChatDraft);if(pSetTextCursor)pSetTextCursor(edit,utf8_chars(gChatDraft,strlen(gChatDraft)));gRestoreDraft=0;gComposeCursor=utf8_chars(gChatDraft,strlen(gChatDraft));gComposeCursorValid=1;gComposeCursorExplicit=0;snapshot_edit_text();logline("CHAT DRAFT RESTORED ON Y");}
        void* layer=findw("BTWEmojiInlineLayer");if(layer&&(BtwUiWidth(layer)!=gHistoryW||BtwUiHeight(layer)!=gHistoryH))render_history();void* picker=findw("BTWEmojiPicker");if(picker&&BtwUiVisible(picker))layout_picker_under_chat();refresh_queue_overlay();
    }else if(gChatFocusSeen){
        gChatFocusSeen=0;set_scale_buttons_visible(0);void* picker=findw("BTWEmojiPicker");if(picker&&pWidgetGetVisible&&pWidgetGetVisible(picker))pWidgetVisible(picker,0);chat_release_input();
    }
}
static int sdl_to_mygui_button(unsigned char b){if(b==1)return 0;if(b==3)return 1;if(b==2)return 2;return -1;}
static int hook_sdl_poll(void* eventPtr){
    int r=origSDLPollEvent?origSDLPollEvent(eventPtr):0;if(gEnabled){if(!gUiThread)gUiThread=GetCurrentThreadId();if(gUiThread==GetCurrentThreadId()){
        ULONGLONG now=GetTickCount64();if(now-gUiPollAt>=50){gUiPollAt=now;BTWCore_Tick();chat_sync_state();}if(gShopQueued){gShopQueued=0;request_shop();}
        if(gPendingToken[0]&&now-gShopPendingAt>660000&&!pIsModalAny(pInputInstance())){gPendingToken[0]=0;logline("shop pending timeout cleared");}
        if(r>0&&eventPtr){BYTE* e=(BYTE*)eventPtr;uint32_t type=*(uint32_t*)e;void* im=pInputInstance?pInputInstance():0;void* edit=findw("edit_Command");int chatOpen=edit&&BtwUiVisible(edit)&&im;
            if(chatOpen&&type==0x400){ /* WORKING DLL: absolute SDL motion -> full MyGUI viewport, never gameplay. */
                int x=*(int*)(e+20),y=*(int*)(e+24);normalize_sdl_point(&x,&y);gLastMouseX=x;gLastMouseY=y;if(pInjectMouseMove)pInjectMouseMove(im,x,y,0);*(uint32_t*)e=0x302;
            }else if(chatOpen&&(type==0x401||type==0x402)){
                int x=*(int*)(e+20),y=*(int*)(e+24);normalize_sdl_point(&x,&y);gLastMouseX=x;gLastMouseY=y;if(pInjectMouseMove)pInjectMouseMove(im,x,y,0);int mb=sdl_to_mygui_button(e[16]);
                if(mb>=0){if(type==0x401&&origMousePress)origMousePress(im,x,y,mb);else if(type==0x402&&origMouseRelease)origMouseRelease(im,x,y,mb);}
                if(type==0x402&&e[16]==1){
                    /* RC20: do not trust mouse-focus in Y mode. Direct geometry hit is primary. */
                    int handled=direct_hit(x,y);
                    if(!handled){void* f=pMouseFocus?pMouseFocus(im):0;if(f)action_widget(f);}
                    if(edit&&BtwUiPoint(edit,x,y))capture_compose_cursor_widget(1);
                }*(uint32_t*)e=0x302;
            }else if(chatOpen&&type==0x403){ /* Wheel belongs to chat while Y is active. */
                int wheel=*(int*)(e+20);scroll_chat_wheel(wheel,*(uint32_t*)(e+24)==1);*(uint32_t*)e=0x302;
            }else if(type==0x402&&e[16]==1&&!pIsModalAny(im))(void)direct_hit_sdl(*(int*)(e+20),*(int*)(e+24));
        }
    }}return r;
}
extern "C" void *BTWShop_SdlPollHook175(void){return origSDLPollEvent?(void*)hook_sdl_poll:0;}
extern "C" int BTWSkills_LaunchInput163(int,int,int);
extern "C" int BTWAuctionGUI_HudInput163(int,int,int,int);
extern "C" int BTWShop_HasMouseInput163(void){return gEnabled!=0;}
static int launchers163(void*self,int press,int x,int y){
 int modal=pIsModalAny(self)!=0;
 if(BTWAuctionGUI_HudInput163(press,x,y,modal))return 1;
 return !modal&&BTWSkills_LaunchInput163(press,x,y);
}
static unsigned char hook_mouse_press(void* self,int x,int y,int button){if(gEnabled&&button==0){void* hud=BtwUiFind("BTWInventorySupport190");gHudPressed=!pIsModalAny(self)&&BtwUiPoint(hud,x,y);if(!gHudPressed&&launchers163(self,1,x,y)){if(origMousePress)origMousePress(self,x,y,button);return 1;}}return origMousePress?origMousePress(self,x,y,button):0;}
static unsigned char hook_mouse_release(void* self,int x,int y,int button){
    int shopClick=0;if(gEnabled&&button==0){shopClick=gHudPressed&&!pIsModalAny(self)&&BtwUiPoint(BtwUiFind("BTWInventorySupport190"),x,y);gHudPressed=0;}unsigned char r=origMouseRelease?origMouseRelease(self,x,y,button):0;
    if(!gEnabled||button!=0)return r;if(!gUiThread)gUiThread=GetCurrentThreadId();if(gUiThread!=GetCurrentThreadId())return r;if(shopClick){if(!gPendingToken[0])gShopQueued=1;return r;}if(launchers163(self,0,x,y))return 1;if(pIsModalAny(self))return r;void* w=pMouseFocus?pMouseFocus(self):0;if(w)action_widget(w);return r;
}
static void clear_local_chat_history(void){
    void* hist=findw("list_History");if(hist)set_widget_text(hist,"");
    gHistoryRaw[0]=0;hide_inline_images();gRowLockExactCount=0;gHistoryLine=0;gChatMessageCount=0;gRenderEmojiCount=0;gInlineUsed=0;
    if(hist&&pSetVScrollPosition)pSetVScrollPosition(hist,0);
    logline("LOCAL CHAT HISTORY CLEARED");
}
static void jump_local_chat_bottom(void){
    void* hist=findw("list_History");if(!hist||!pSetVScrollPosition)return;
    size_t range=pGetVScrollRange?pGetVScrollRange(hist):0,page=pGetVScrollPage?pGetVScrollPage(hist):0;
    size_t pos=range?range-1:0;pSetVScrollPosition(hist,pos);sync_rowlock_inline_geometry();
    logline("LOCAL CHAT JUMP TO BOTTOM");
}
static int handle_local_chat_command(void){
    const char* c=current_edit_text();if(!c)return 0;
    if(!strcmp(c,"/clear")||!strcmp(c,"/chatclear")){clear_local_chat_history();set_edit_text("");return 1;}
    if(!strcmp(c,"/bottom")||!strcmp(c,"/chatbottom")){jump_local_chat_bottom();set_edit_text("");return 1;}
    return 0;
}
static unsigned char hook_key_press(void* self,int key,unsigned int text){
    int chatKey=gEnabled&&pKeyFocus&&is_chat_ui_child(pKeyFocus(self));
    if(chatKey&&key==28&&gQueueCount==0&&handle_local_chat_command()){
        unsigned char r=origKeyPress?origKeyPress(self,key,text):1;chat_sync_state();return r;
    }
    if(chatKey&&key==28&&gQueueCount>0){
        char transport[4096];if(prepare_native_emoji_submit(transport,sizeof(transport))){
            set_edit_text(transport);hide_queue_images();
            unsigned char r=origKeyPress?origKeyPress(self,key,text):0;
            clear_queue();gEditSnapshot[0]=0;gChatDraft[0]=0;gRestoreDraft=0;gComposeCursor=0;gComposeCursorValid=0;gComposeCursorExplicit=0;logline("INLINE EMOJI CHAT SENT VIA NATIVE GUIChat::acceptCommand");chat_sync_state();return r;
        }
        logline("INLINE EMOJI NATIVE SUBMIT BUILD FAILED: draft preserved");return 1;
    }
    char before[2048];before[0]=0;if(chatKey){const char* c=current_edit_text();size_t n=strlen(c);if(n>=sizeof(before))n=sizeof(before)-1;memcpy(before,c,n);before[n]=0;}
    unsigned char r=origKeyPress?origKeyPress(self,key,text):0;
    if(gEnabled){if(chatKey&&key!=28){
        sync_queue_after_edit(before,current_edit_text());
        /* Keyboard editing occurs while edit_Command owns focus, so its caret is reliable here.
           Resample after the edit; picker-focus zero is handled elsewhere and never enters this path. */
        void* editNow=findw("edit_Command");if(editNow&&pKeyFocus&&pKeyFocus(self)==editNow)capture_compose_cursor_widget(1);
    }chat_sync_state();refresh_queue_overlay();}
    return r;
}
static void hook_add_text(void* self,const void* u){
    const char* raw=pUStringUtf8?pUStringUtf8(u):0;if(!raw){if(origAddText)origAddText(self,u);return;}const char* selfName=widget_name(self);if(!ends(selfName,"list_History")){if(origAddText)origAddText(self,u);return;}remember_prefix(selfName,"list_History");
    char transportClean[MAX_CHAT_RAW];strip_shop_transport(raw,transportClean,sizeof(transportClean));if(!transportClean[0]){logline("transport-only chat line suppressed");return;}
    if(gHistoryOwner!=self){gHistoryOwner=self;gHistoryRaw[0]=0;
        const void* old=pGetCaption(self);const char* text=old?pUStringUtf8(old):0;
        if(text&&*text)append_history_raw(text);}
    if(gHistoryRaw[0]){const void* old=pGetCaption(self);const char* text=old?pUStringUtf8(old):0;if(text&&!*text)gHistoryRaw[0]=0;}
    append_history_raw(transportClean);render_history();
    logf("RC44 history markers = %d",gRowLockExactCount);
}


static void* iat_hook(const char* dllWanted,const char* fnWanted,void* replacement){
    BYTE* b=gHost;if(!b)return 0;DWORD pe=*(DWORD*)(b+0x3c);BYTE* nt=b+pe;DWORD imp=*(DWORD*)(nt+0x90);if(!imp)return 0;IMAGE_IMPORT_DESCRIPTOR_X* d=(IMAGE_IMPORT_DESCRIPTOR_X*)(b+imp);
    for(;d->Name;d++){
        const char* dll=(const char*)(b+d->Name);int same=1;const char *a=dll,*w=dllWanted;while(*a||*w){char ca=*a,cw=*w;if(ca>='a'&&ca<='z')ca-=32;if(cw>='a'&&cw<='z')cw-=32;if(ca!=cw){same=0;break;}if(*a)a++;if(*w)w++;}if(!same)continue;
        uint64_t* oft=(uint64_t*)(b+(d->OriginalFirstThunk?d->OriginalFirstThunk:d->FirstThunk));uint64_t* iat=(uint64_t*)(b+d->FirstThunk);
        for(size_t i=0;oft[i];i++){if(oft[i]&0x8000000000000000ULL)continue;const char* name=(const char*)(b+(DWORD)oft[i]+2);if(strcmp(name,fnWanted))continue;void* old=(void*)(uintptr_t)iat[i];DWORD prot=0;if(VirtualProtect(&iat[i],8,PAGE_READWRITE,&prot)){iat[i]=(uint64_t)(uintptr_t)replacement;DWORD tmp;VirtualProtect(&iat[i],8,prot,&tmp);return old;}}
    }return 0;
}
#define RESOLVE(var,name) do{FARPROC fp=GetProcAddress(gui,name);memcpy(&var,&fp,sizeof(var));if(!var){logline("missing MyGUI export: " name);return 0;}}while(0)
static const unsigned char* follow_gui_thunk(const void* function){
    const unsigned char* p=(const unsigned char*)function;
    for(int i=0;i<5&&p&&p[0]==0xe9;i++)p=p+5+*(const int*)(p+1);
    return p;
}
static int validate_text_abi(){
    const unsigned char* size=follow_gui_thunk((const void*)pGetTextSize);
    const unsigned char* point=follow_gui_thunk((const void*)pGetCursorPoint);
    if(!size||!point||!bytes_equal((const char*)size,"\x40\x53\x48\x83\xec\x20\x48\x8b\xc1\x48\x8b\xda\x48\x8b\x89\xe0\x04\x00\x00",19)||
        !bytes_equal((const char*)point,"\x40\x53\x48\x83\xec\x30\x48\x8b\x01\x48\x8b\xda\x48\x8d\x54\x24\x20\xff\x90\xf0\x00\x00\x00",23)){
        logline("RC45 REFUSED: MyGUI native text ABI differs from supplied DLL");return 0;}
    gNativeTextABI=1;return 1;
}
static int resolve_gui(HMODULE gui){
    if(!BtwUiInit(gui))return 0;
    RESOLVE(pIsModalAny,"?isModalAny@InputManager@MyGUI@@QEBA_NXZ");
    RESOLVE(pGuiInstance,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");
    RESOLVE(pFindWidget,"?findWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N@Z");
    RESOLVE(pInputInstance,"?getInstance@InputManager@MyGUI@@SAAEAV12@XZ");
    RESOLVE(pMouseFocus,"?getMouseFocusWidget@InputManager@MyGUI@@QEBAPEAVWidget@2@XZ");
    RESOLVE(pInjectMouseMove,"?injectMouseMove@InputManager@MyGUI@@QEAA_NHHH@Z");
    RESOLVE(pKeyFocus,"?getKeyFocusWidget@InputManager@MyGUI@@QEBAPEAVWidget@2@XZ");
    RESOLVE(pGetClientWidget,"?getClientWidget@Widget@MyGUI@@QEAAPEAV12@XZ");
    RESOLVE(pWidgetParent,"?getParent@Widget@MyGUI@@QEBAPEAV12@XZ");
    RESOLVE(pWidgetName,"?getName@Widget@MyGUI@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
    RESOLVE(pWidgetVisible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");
    RESOLVE(pWidgetGetVisible,"?getVisible@Widget@MyGUI@@QEBA_NXZ");
    RESOLVE(pWidgetSetCoord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");
    RESOLVE(pAbsLeft,"?getAbsoluteLeft@ICroppedRectangle@MyGUI@@QEBAHXZ");
    RESOLVE(pAbsTop,"?getAbsoluteTop@ICroppedRectangle@MyGUI@@QEBAHXZ");
    RESOLVE(pViewWidth,"?getViewWidth@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");
    RESOLVE(pViewHeight,"?getViewHeight@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");
    RESOLVE(pCreateWidget,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");
    RESOLVE(pSetProperty,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
    RESOLVE(pUStringCtor,"??0UString@MyGUI@@QEAA@PEBD@Z");RESOLVE(pUStringDtor,"??1UString@MyGUI@@QEAA@XZ");
    RESOLVE(pUStringUtf8,"?asUTF8_c_str@UString@MyGUI@@QEBAPEBDXZ");
    RESOLVE(pGetCaption,"?getCaption@EditBox@MyGUI@@UEBAAEBVUString@2@XZ");
    RESOLVE(pSetCaption,"?setCaption@EditBox@MyGUI@@UEAAXAEBVUString@2@@Z");
    RESOLVE(pResetMouseCapture,"?resetMouseCaptureWidget@InputManager@MyGUI@@QEAAXXZ");
    RESOLVE(pPointerInstance,"?getInstance@PointerManager@MyGUI@@SAAEAV12@XZ");
    RESOLVE(pPointerIsVisible,"?isVisible@PointerManager@MyGUI@@QEBA_NXZ");
    RESOLVE(pPointerVisible,"?setVisible@PointerManager@MyGUI@@QEAAX_N@Z");
    RESOLVE(pSetKeyFocus,"?setKeyFocusWidget@InputManager@MyGUI@@QEAAXPEAVWidget@2@@Z");
    RESOLVE(pSetTextCursor,"?setTextCursor@EditBox@MyGUI@@QEAAX_K@Z");
    RESOLVE(pGetTextCursor,"?getTextCursor@EditBox@MyGUI@@QEBA_KXZ");
    RESOLVE(pGetFontHeight,"?getFontHeight@EditBox@MyGUI@@UEBAHXZ");
    RESOLVE(pSetFontHeight,"?setFontHeight@EditBox@MyGUI@@UEAAXH@Z");
    RESOLVE(pGetCursorPoint,"?getCursorPoint@ISubWidgetText@MyGUI@@QEBA?AU?$TPoint@H@types@2@_K@Z");
    RESOLVE(pGetTextSize,"?getTextSize@EditBox@MyGUI@@UEBA?AU?$TSize@H@types@2@XZ");
    RESOLVE(pGetVScrollRange,"?getVScrollRange@EditBox@MyGUI@@QEBA_KXZ");
    RESOLVE(pGetVScrollPosition,"?getVScrollPosition@EditBox@MyGUI@@QEBA_KXZ");
    RESOLVE(pGetVScrollPage,"?getVScrollPage@EditBox@MyGUI@@EEBA_KXZ");
    RESOLVE(pSetVScrollPosition,"?setVScrollPosition@EditBox@MyGUI@@QEAAX_K@Z");
    RESOLVE(pGetHScrollPosition,"?getHScrollPosition@EditBox@MyGUI@@QEBA_KXZ");
    return validate_text_abi();
}
static DWORD WINAPI worker(LPVOID){
    HMODULE gui=0;for(int i=0;i<300&&!gui;i++){gui=GetModuleHandleW(L"MyGUIEngine.dll");if(!gui)Sleep(100);}if(!gui){logline("MyGUIEngine.dll not found");return 0;}if(!resolve_gui(gui))return 0;
    origMousePress=(unsigned char(*)(void*,int,int,int))iat_hook("MyGUIEngine.dll","?injectMousePress@InputManager@MyGUI@@QEAA_NHHUMouseButton@2@@Z",(void*)hook_mouse_press);
    origMouseRelease=(unsigned char(*)(void*,int,int,int))iat_hook("MyGUIEngine.dll","?injectMouseRelease@InputManager@MyGUI@@QEAA_NHHUMouseButton@2@@Z",(void*)hook_mouse_release);
    origKeyPress=(unsigned char(*)(void*,int,unsigned int))iat_hook("MyGUIEngine.dll","?injectKeyPress@InputManager@MyGUI@@QEAA_NUKeyCode@2@I@Z",(void*)hook_key_press);
    origAddText=(void(*)(void*,const void*))iat_hook("MyGUIEngine.dll","?addText@EditBox@MyGUI@@QEAAXAEBVUString@2@@Z",(void*)hook_add_text);
    HMODULE sdl=GetModuleHandleW(L"SDL2.dll");if(sdl){FARPROC fp=0;
        fp=GetProcAddress(sdl,"SDL_StartTextInput");memcpy(&pSDLStartTextInput,&fp,sizeof(fp));
        fp=GetProcAddress(sdl,"SDL_CaptureMouse");memcpy(&pSDLCaptureMouse,&fp,sizeof(fp));
        fp=GetProcAddress(sdl,"SDL_GetWindowSize");memcpy(&pSDLGetWindowSize,&fp,sizeof(fp));
        fp=GetProcAddress(sdl,"SDL_GetKeyboardFocus");memcpy(&pSDLGetKeyboardFocus,&fp,sizeof(fp));
    }
    origSDLSetRelativeMouseMode=(int(*)(int))iat_hook("SDL2.dll","SDL_SetRelativeMouseMode",(void*)hook_sdl_relative);
    origSDLShowCursor=(int(*)(int))iat_hook("SDL2.dll","SDL_ShowCursor",(void*)hook_sdl_show_cursor);
    origSDLSetWindowGrab=(void(*)(void*,int))iat_hook("SDL2.dll","SDL_SetWindowGrab",(void*)hook_sdl_window_grab);
    origSDLPollEvent=(int(*)(void*))iat_hook("SDL2.dll","SDL_PollEvent",(void*)hook_sdl_poll);
    if(!origMousePress||!origMouseRelease||!origAddText){logline("required MyGUI IAT hook missing; source rebuild disabled");return 0;}
    if(!origSDLPollEvent||!origSDLSetRelativeMouseMode||!origSDLShowCursor||!origSDLSetWindowGrab){logline("required working-DLL SDL hook missing; Chat input disabled");return 0;}
    gEnabled=1;logline("READY Shop v57 + Chat v51 RC46: Y wheel scroll + contained scrollbar + compact emoji spacing");return 0;
}

extern "C" __declspec(dllexport) void BTWShop_Load(void){}
extern "C" int BTWShop_Initialize(HINSTANCE h){gSelf=h;gHost=(BYTE*)GetModuleHandleW(0);init_paths();worker(0);return gEnabled?1:0;}
