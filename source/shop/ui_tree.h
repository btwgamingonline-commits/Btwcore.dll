#ifndef BTW_UI_TREE_H
#define BTW_UI_TREE_H
/* Exact MyGUI 3.x x64 ABI from the bundled DLL. Enumerates live widgets;
   never guesses layout prefixes or uses a Gui screen-size accessor on Widget. */
typedef struct { union {char small[16];char *heap;} data; unsigned long long size,capacity; } BtwUiString;
typedef struct {unsigned char first;unsigned char pad[7];void **begin,**end;} BtwUiEnum;
static void *(*buGui)(void);
static void *(*buEnum)(void*,BtwUiEnum*);
static size_t (*buCount)(void*);
static void *(*buChild)(void*,size_t),*(*buParent)(void*);
static const BtwUiString *(*buName)(void*);
static unsigned char (*buVisible)(void*);
static int (*buLeft)(void*),(*buTop)(void*),(*buWidth)(void*),(*buHeight)(void*);
static int BtwUiInit(HMODULE gui){
#define BU_RESOLVE(v,n) do{FARPROC f=GetProcAddress(gui,n);memcpy(&v,&f,sizeof(f));if(!v)return 0;}while(0)
 BU_RESOLVE(buGui,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");
 BU_RESOLVE(buEnum,"?getEnumerator@Gui@MyGUI@@QEBA?AV?$Enumerator@V?$vector@PEAVWidget@MyGUI@@V?$allocator@PEAVWidget@MyGUI@@@std@@@std@@@2@XZ");
 BU_RESOLVE(buCount,"?getChildCount@Widget@MyGUI@@QEBA_KXZ");
 BU_RESOLVE(buChild,"?getChildAt@Widget@MyGUI@@QEBAPEAV12@_K@Z");
 BU_RESOLVE(buParent,"?getParent@Widget@MyGUI@@QEBAPEAV12@XZ");
 BU_RESOLVE(buName,"?getName@Widget@MyGUI@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 BU_RESOLVE(buVisible,"?getVisible@Widget@MyGUI@@QEBA_NXZ");
 BU_RESOLVE(buLeft,"?getAbsoluteLeft@ICroppedRectangle@MyGUI@@QEBAHXZ");
 BU_RESOLVE(buTop,"?getAbsoluteTop@ICroppedRectangle@MyGUI@@QEBAHXZ");
 BU_RESOLVE(buWidth,"?getWidth@ICroppedRectangle@MyGUI@@QEBAHXZ");
 BU_RESOLVE(buHeight,"?getHeight@ICroppedRectangle@MyGUI@@QEBAHXZ");
#undef BU_RESOLVE
 return 1;
}
static int BtwUiMatch(void *w,const char *suffix){const BtwUiString *s=buName(w);size_t n=strlen(suffix);if(!s||s->size<n||s->size>4096)return 0;const char *v=s->capacity<16?s->data.small:s->data.heap;return v&&!strcmp(v+s->size-n,suffix);}
static void *BtwUiSearch(void *w,const char *name,void *wanted,int visible,int depth,int *budget){
 if(!w||depth>32||--*budget<0||(visible&&!buVisible(w)))return 0;
 if((wanted&&w==wanted)||(!wanted&&BtwUiMatch(w,name)))return w;
 size_t count=buCount(w);if(count>4096)return 0;
 for(size_t i=0;i<count&&*budget>0;i++){void *found=BtwUiSearch(buChild(w,i),name,wanted,visible,depth+1,budget);if(found)return found;}return 0;
}
static void *BtwUiFindIn(void *root,const char *name){int budget=4096;return BtwUiSearch(root,name,0,1,0,&budget);}
static void *BtwUiLookup(const char *name,void *wanted,int visible){
 if(!buGui||!buEnum)return 0;BtwUiEnum e;memset(&e,0,sizeof(e));void *g=buGui();if(!g)return 0;buEnum(g,&e);
 if(!e.begin||!e.end||e.end<e.begin||e.end-e.begin>4096)return 0;
 int budget=8192;for(void **it=e.end;it>e.begin&&budget>0;){void *found=BtwUiSearch(*--it,name,wanted,visible,0,&budget);if(found)return found;}return 0;
}
static void *BtwUiFind(const char *name){return BtwUiLookup(name,0,1);}
static int BtwUiLive(void *w){return w&&BtwUiLookup("",w,0)!=0;}
static void *BtwUiRoot(void *w){for(int i=0;w&&i<32;i++){void *p=buParent(w);if(!p)return w;w=p;}return 0;}
static int BtwUiVisible(void *w){for(int i=0;w&&i<32;i++,w=buParent(w))if(!buVisible(w))return 0;return w==0;}
static int BtwUiLeft(void *w){return buLeft((char*)w+8);}
static int BtwUiTop(void *w){return buTop((char*)w+8);}
static int BtwUiWidth(void *w){return buWidth((char*)w+8);}
static int BtwUiHeight(void *w){return buHeight((char*)w+8);}
static int BtwUiPoint(void *w,int x,int y){if(!w||!BtwUiVisible(w))return 0;int l=BtwUiLeft(w),t=BtwUiTop(w),ww=BtwUiWidth(w),hh=BtwUiHeight(w);return ww>0&&hh>0&&x>=l&&y>=t&&x-l<ww&&y-t<hh;}
#endif
