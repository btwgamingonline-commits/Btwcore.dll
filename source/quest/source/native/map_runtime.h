#include "quest_markers.h"
#include "map_routes.h"
static int qiMapAllowed(unsigned,unsigned,unsigned);
static int qiMapActive93(unsigned,unsigned);
#include "map_projection.h"
#include "map_rtti.h"
#include "map_ui_tree.h"
#define QM_MAX_VISIBLE 512u
static unsigned qmStatus,qmDrawn,qmLimit=64,qmInterval=200;
static unsigned qmJournalRevision;
static unsigned qmDiag79=~0u;
static int qmEnabled=1,qmReady,qmShowGivers=1;
static ULONGLONG qmLast,qmLastJournal;
static void*qmParent[3],*qmWidgets[3][QM_MAX_VISIBLE];
static unsigned qmWidgetTarget[3][QM_MAX_VISIBLE];
static BYTE qmWidgetActive80[3][QM_MAX_VISIBLE];
static int qmXY[3][QM_MAX_VISIBLE][2];static BYTE qmShown[3][QM_MAX_VISIBLE];
static int qmStages[Q_CATALOG_COUNT];
static BYTE*qmGuiImage;static unsigned qmGuiSize;
static void*qmManager,*qmObject,*qmLocalWidget,*qmGlobalWidget,*qmGlobalImage;
static int(*qmGetOrigin)(float*,int*,char*);
static int(*qmGetLiveXY)(const QMTarget*,float*,float*);
typedef struct{char cell[201];float x,y;}QMLearnedRoute;
static QMLearnedRoute qmLearned[256];static unsigned qmLearnedCount;
static char qmPreviousCell[201];static float qmPreviousXY[2];static int qmPreviousInside,qmHavePrevious;
static ULONGLONG qmLastTransit;
static int qmAnchor(const char*cell,float*x,float*y){
 const QMCellRoute*r=qmCellRoute(cell);if(r){*x=r->x;*y=r->y;return 1;}
 for(unsigned i=0;i<qmLearnedCount;i++)if(!_stricmp(qmLearned[i].cell,cell)){
  *x=qmLearned[i].x;*y=qmLearned[i].y;return 1;
 }return 0;
}
static void qmObserveOrigin(const float xy[2],int inside,const char*cell){
 if(qmHavePrevious&&(inside!=qmPreviousInside||_stricmp(cell,qmPreviousCell))&&inside){
  float x=qmPreviousXY[0],y=qmPreviousXY[1];
  int known=!qmPreviousInside||qmAnchor(qmPreviousCell,&x,&y);float unusedX,unusedY;
  if(known&&!qmAnchor(cell,&unusedX,&unusedY)&&qmLearnedCount<256){
   QMLearnedRoute*r=&qmLearned[qmLearnedCount++];size_t n=strlen(cell);if(n>200)n=200;
   memcpy(r->cell,cell,n);r->cell[n]=0;r->x=x;r->y=y;
  }
 }
 size_t n=strlen(cell);if(n>200)n=200;memcpy(qmPreviousCell,cell,n);qmPreviousCell[n]=0;
 qmPreviousXY[0]=xy[0];qmPreviousXY[1]=xy[1];qmPreviousInside=inside;qmHavePrevious=1;
}
static void qmTrackTransit(void){
 if(!qmGetOrigin||!logged()){qmHavePrevious=0;return;}
 ULONGLONG now=GetTickCount64();if(qmLastTransit&&now-qmLastTransit<200)return;qmLastTransit=now;
 float xy[2];int inside;char cell[201];
 if(qmGetOrigin(xy,&inside,cell))qmObserveOrigin(xy,inside,cell);else qmHavePrevious=0;
}
static unsigned qmManagerOffset;
static void*(*qmCreate)(void*,const QStr*,const QStr*,int,int,int,int,unsigned,const QStr*);
static void(*qmVisible)(void*,BYTE),(*qmCoord)(void*,int,int,int,int),(*qmProperty)(void*,const QStr*,const QStr*);
static void(*qmUserString)(void*,const QStr*,const QStr*),(*qmDestroy)(void*,void*),(*qmDepth)(void*,int);
static const BYTE qmGuiSHA[32]={0xf9,0x61,0xea,0x0c,0x48,0x3d,0x00,0xe6,0x69,0x79,0xd4,0xb0,0xbb,0x63,0x00,0x15,0x07,0xb7,0x58,0xe8,0x6b,0xff,0x17,0x34,0x64,0x4d,0x04,0xbb,0x88,0x8c,0xef,0xd7};
typedef struct{void*vt,*renderer;int x,y;BYTE interior,pad[7];void*local,*compass;QStr prefix;
 BYTE changed,fogToggled,fogEnabled,pad2;int tile,cells,distance;void*custom;} QMLocalBase;
static QMLocalBase*qmCachedView,*qmMiniView;
static void *qmMiniObject;static unsigned qmMiniOffset;
typedef struct{void*root,*scene;void*camera[3],*pending[3],*grid[2],*segments[2];
 int resolution;float segment;int distance;float angle;BYTE interior,pad[3];float bounds[6];} QMRenderer;
static unsigned qmImageSize(BYTE*p){
 if(!readable(p,64))return 0;int offset=((IMAGE_DOS_HEADER*)p)->e_lfanew;
 if(offset<64||offset>4096||!readable(p+offset,sizeof(IMAGE_NT_HEADERS64)))return 0;
 IMAGE_NT_HEADERS64*nt=(void*)(p+offset);return nt->Signature==IMAGE_NT_SIGNATURE?nt->OptionalHeader.SizeOfImage:0;
}
static void qmSet(void*w,const char*k,const char*v){QStr key=borrowed(k),value=borrowed(v);qmProperty(w,&key,&value);}
static int qmNote(void*w,const char*text){
 void*u=qmCastAt(w,".?AVUserData@MyGUI@@",qmGuiImage,qmGuiSize);if(!u){qmStatus|=128u;return 0;}
 QStr k=borrowed("ToolTipType"),v=borrowed("Layout");qmUserString(u,&k,&v);
 k=borrowed("ToolTipLayout");v=borrowed("TextToolTipOneLine");qmUserString(u,&k,&v);
 k=borrowed("Caption_TextOneLine");v=borrowed(text);qmUserString(u,&k,&v);return 1;
}
static void qmHide(void){
 if(!qmReady)return;
 if(!qmDrawn){qmStatus&=~(12u|512u);return;}
 for(unsigned side=0;side<3;side++)if(qmParent[side]&&BtwUiLive(qmParent[side]))
  for(unsigned i=0;i<QM_MAX_VISIBLE;i++)if(qmWidgets[side][i]&&qmShown[side][i]){qmVisible(qmWidgets[side][i],0);qmShown[side][i]=0;}
 qmDrawn=0;qmStatus&=~(12u|512u);
}
static void qmDispose(void){
 if(qmReady)for(unsigned side=0;side<3;side++)if(qmParent[side]&&BtwUiLive(qmParent[side]))
  for(unsigned i=0;i<QM_MAX_VISIBLE;i++)if(qmWidgets[side][i])qmDestroy(buGui(),qmWidgets[side][i]);
 memset(qmWidgets,0,sizeof(qmWidgets));memset(qmParent,0,sizeof(qmParent));
 memset(qmShown,0,sizeof(qmShown));
 qmReady=0;qmDrawn=qmStatus=0;qmLast=qmLastJournal=0;
 qmDiag79=~0u;qmManager=qmObject=qmLocalWidget=qmGlobalWidget=qmGlobalImage=0;qmCachedView=qmMiniView=0;qmMiniObject=0;qmMiniOffset=0;
}
static int qmNativeWorld129;
static int qmResolveGui129(void){
 if(!host)return 0;
 HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");if(!gui||!quest_check_module(gui,qmGuiSHA)){qmStatus=32u;return 0;}
 /* Constructor store proves MapWindow::mGlobalMapRender at +0x208. */
 static const BYTE globalStore[]={0x49,0x89,0x86,0x08,0x02,0x00,0x00};
 if(!readable(host+0x119176,sizeof(globalStore))||memcmp(host+0x119176,globalStore,sizeof(globalStore))){qmStatus=32u;return 0;}
 /* Exact pinned constructor: getWidget(GlobalMap, +188), then
  * getWidget(GlobalMapImage, +1a0). A same-named stale layout is not the map. */
 static const BYTE mapMember[]={0x49,0x8d,0x96,0x88,0x01,0x00,0x00};
 static const BYTE imageMember[]={0x49,0x8d,0x96,0xa0,0x01,0x00,0x00};
 qmNativeWorld129=readable(host+0x1194a7,7)&&readable(host+0x119541,7)
  &&!memcmp(host+0x1194a7,mapMember,7)&&!memcmp(host+0x119541,imageMember,7);
 qmGuiImage=gui;qmGuiSize=qmImageSize(gui);qmHostSize=qmImageSize(host);
 if(!qmGuiSize||!qmHostSize||!BtwUiInit(gui)){qmStatus=32u;return 0;}
#define QM_GET(v,s) do{FARPROC p=GetProcAddress(gui,s);memcpy(&v,&p,sizeof(v));if(!v){qmStatus=32u;return 0;}}while(0)
 QM_GET(qmCreate,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");
 QM_GET(qmVisible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");QM_GET(qmCoord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");
 QM_GET(qmProperty,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
 QM_GET(qmUserString,"?setUserString@UserData@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
 QM_GET(qmDestroy,"?destroyWidget@Gui@MyGUI@@QEAAXPEAVWidget@2@@Z");QM_GET(qmDepth,"?setDepth@Widget@MyGUI@@QEAAXH@Z");
#undef QM_GET
 return 1;
}
static int qmInitialize(void){
 wchar_t ini[1024];DWORD n=GetModuleFileNameW(self,ini,1024);if(!n||n>=1000)return 0;
 wchar_t*slash=wcsrchr(ini,'\\');if(!slash)return 0;slash[1]=0;wcscat(ini,Q_INI_NAME72);
 qmEnabled=GetPrivateProfileIntW(L"QuestMap",L"Enabled",1,ini)!=0;
 qmShowGivers=GetPrivateProfileIntW(L"QuestMap",L"ShowQuestGivers",1,ini)!=0;
 unsigned limit=GetPrivateProfileIntW(L"QuestMap",L"MaxMarkers",64,ini);qmLimit=limit<1?1:limit>128?128:limit;
 unsigned interval=GetPrivateProfileIntW(L"QuestMap",L"RefreshMilliseconds",200,ini);qmInterval=interval<100?100:interval>1000?1000:interval;
 if(!qmResolveGui129())return 0;
 qmReady=1;qmStatus=qmEnabled?1u:16u;return 1;
}
static QMLocalBase*qmLocalView(void*object,const char*name){
 QMLocalBase*view=qmCast(object,".?AVLocalMapBase@MWGui@@");
 if(!readable(view,sizeof(*view))||view->tile<1||view->tile>4096||view->distance<0||view->distance>16
   ||view->cells!=view->distance*2+1||view->interior>1||!view->local||!BtwUiLive(view->local)||!BtwUiMatch(view->local,name))return 0;
 return view;
}
static void qmWorldWidgets(void*root){
 qmGlobalWidget=qmGlobalImage=0;int budget=2048;
 if(qmNativeWorld129&&qmObject&&readable((BYTE*)qmObject+0x188,0x20)){
  void*parent=*(void**)((BYTE*)qmObject+0x188),*image=*(void**)((BYTE*)qmObject+0x1a0);
  if(qmCastAt(parent,".?AVScrollView@MyGUI@@",qmGuiImage,qmGuiSize)
     &&qmCastAt(image,".?AVImageBox@MyGUI@@",qmGuiImage,qmGuiSize)){
   qmGlobalWidget=parent;qmGlobalImage=image;return;
  }
 }
 if(root){qmGlobalWidget=BtwUiSearch(root,"GlobalMap",0,0,0,&budget);budget=2048;
  qmGlobalImage=BtwUiSearch(root,"GlobalMapImage",0,0,0,&budget);}
 if(!qmGlobalWidget)qmGlobalWidget=BtwUiLookup("GlobalMap",0,0);
 if(!qmGlobalImage)qmGlobalImage=BtwUiLookup("GlobalMapImage",0,0);
}
static void qmUnbindWorld(void){qmManager=qmObject=qmLocalWidget=qmGlobalWidget=qmGlobalImage=0;qmCachedView=0;}
/* The pinned TES3MP 0.8.1 class is MWGui::WindowManager.  The upstream
 * OpenMW WindowManagerImp name does not exist in this client RTTI: rejecting
 * it here disabled all 2D maps while the independent NIF head markers worked. */
static int qmBindMapObject129(void*environment){
 if(!readable(environment,56)){qmUnbindWorld();return 0;}void*manager=*(void**)((BYTE*)environment+24);
 if(!qmIs(manager,".?AVWindowManager@MWGui@@")){qmUnbindWorld();return 0;}
 if(manager==qmManager&&readable((BYTE*)manager+qmManagerOffset,8)&&*(void**)((BYTE*)manager+qmManagerOffset)==qmObject
   &&qmIs(qmObject,".?AVMapWindow@MWGui@@"))return 1;
 qmManager=manager;qmObject=0;qmCachedView=0;qmLocalWidget=qmGlobalWidget=qmGlobalImage=0;
 for(unsigned off=8;off<1024;off+=8){
  if(!readable((BYTE*)manager+off,8))break;void*object=*(void**)((BYTE*)manager+off);
  if(!qmIs(object,".?AVMapWindow@MWGui@@"))continue;
  qmObject=object;qmManagerOffset=off;return 1;
 }
 return 0;
}
static void qmBindWorldOnly129(void*environment){
 if(!qmBindMapObject129(environment))return;
 if(qmNativeWorld129||!qmGlobalWidget||!BtwUiLive(qmGlobalWidget)||!qmGlobalImage||!BtwUiLive(qmGlobalImage))
  qmWorldWidgets(0);
}
static QMLocalBase*qmBind(void*environment){
 if(!qmBindMapObject129(environment))return 0;
 qmCachedView=qmLocalView(qmObject,"LocalMap");qmLocalWidget=qmCachedView?qmCachedView->local:0;
 /* A hidden/unready local view must never disable the independent world map. */
 if(qmNativeWorld129||!qmGlobalWidget||!BtwUiLive(qmGlobalWidget)||!qmGlobalImage||!BtwUiLive(qmGlobalImage))
  qmWorldWidgets(qmCachedView?BtwUiRoot(qmCachedView->local):0);
 return qmCachedView;
}
static QMLocalBase*qmBindMini(void*environment){
 if(!readable(environment,56))return 0;void*manager=*(void**)((BYTE*)environment+24);
 if(!qmIs(manager,".?AVWindowManager@MWGui@@"))return 0;
 if(qmMiniObject&&readable((BYTE*)manager+qmMiniOffset,8)&&*(void**)((BYTE*)manager+qmMiniOffset)==qmMiniObject
   &&qmIs(qmMiniObject,".?AVHUD@MWGui@@"))return qmMiniView=qmLocalView(qmMiniObject,"MiniMap");
 qmMiniObject=0;qmMiniView=0;
 for(unsigned off=8;off<1024;off+=8){
  if(!readable((BYTE*)manager+off,8))break;void*object=*(void**)((BYTE*)manager+off);
  if(!qmIs(object,".?AVHUD@MWGui@@"))continue;
  qmMiniObject=object;qmMiniOffset=off;return qmMiniView=qmLocalView(object,"MiniMap");
 }return 0;
}
static int qmViewSnapshot(QMLocalBase*base,QMView*v,char prefix[201]){
 memset(v,0,sizeof(*v));prefix[0]=0;if(!base)return 0;
 v->curx=base->x;v->cury=base->y;v->tile=base->tile;v->distance=base->distance;v->interior=base->interior;
 if(!v->interior)return 1;
 if(!copyString(&base->prefix,prefix,200))return 0;
 QMRenderer*r=base->renderer;
 if(!readable(r,sizeof(*r))||r->interior!=1||r->segment!=8192.f)return 0;
 v->minx=r->bounds[0];v->miny=r->bounds[1];v->maxx=r->bounds[3];v->maxy=r->bounds[4];v->angle=r->angle;v->segment=r->segment;
 return 1;
}
static int qmRuleAllowed(const QMRule*r){
 if(!r->qid||r->qid>Q_CATALOG_COUNT||qmStages[r->qid-1]!=r->stage||r->stage<0||(!r->stage&&!qmShowGivers)||r->target>=QM_TARGET_COUNT)return 0;
 if(qmTargets[r->target].flags&16u)return 0; /* no matching placement in the merged master */
 if(!(r->stage?qiMapActive93(qmTargets[r->target].item,qmTargets[r->target].needed):qiMapAllowed(qmTargets[r->target].item,qmTargets[r->target].needed,qmTargets[r->target].location)))return 0;
 for(unsigned i=0;i<r->count;i++){const QMCond*c=&qmConditions[r->condition+i];
  if(!c->qid||c->qid>Q_CATALOG_COUNT||!qmCompare(qmStages[c->qid-1],c->op,c->value))return 0;
 }return 1;
}
static int qmJournal(void*environment,ULONGLONG now){
 void*journal=*(void**)((BYTE*)environment+48);
 if(!qmIs(journal,".?AVJournal@MWDialogue@@"))return 0;
 if(qmLastJournal&&now-qmLastJournal<1000)return 1;
 void**vt=*(void***)journal;if(!qmHostRange(vt,6*8)||!qmHostRange(vt[5],1))return 0;
 for(unsigned i=0;i<Q_CATALOG_COUNT;i++){QStr id=borrowed(qCatalog[i]);qmStages[i]=((int(*)(void*,const QStr*))vt[5])(journal,&id);}
 qmLastJournal=now;qmJournalRevision++;return 1;
}
static int qmSameTarget(unsigned a,unsigned b){
 if(a==b)return 1;const QMTarget*x=&qmTargets[a],*y=&qmTargets[b];
 /* Two instances with the same base ID can occupy different containers/cells. */
 return x->x==y->x&&x->y==y->y&&(x->flags&1)==(y->flags&1)&&!_stricmp(x->cell,y->cell);
}
typedef struct{int cellSize;BYTE fields[0x94];int width,height,minx,maxx,miny,maxy;}QMGlobal;
static int qmBounds(int width,int height,QMGlobal*out){
 if(!readable((BYTE*)qmObject+0x208,8))return 0;
 QMGlobal*g=*(QMGlobal**)((BYTE*)qmObject+0x208);
 if(!readable(g,sizeof(*g)))return 0;
 memcpy(out,g,sizeof(*g));
 return out->cellSize>=1&&out->cellSize<=128&&out->minx>=-10000&&out->maxx<=10000
  &&out->miny>=-10000&&out->maxy<=10000&&out->minx<=out->maxx&&out->miny<=out->maxy
  &&width==out->width&&height==out->height&&width>0&&height>0
  &&width==(out->maxx-out->minx+1)*out->cellSize&&height==(out->maxy-out->miny+1)*out->cellSize;
}
typedef struct{unsigned target,priority;float x,y;double distance;}QMPick;
static int qmBefore(const QMPick*a,const QMPick*b){
 return a->priority<b->priority||(a->priority==b->priority&&(a->distance<b->distance
  ||(a->distance==b->distance&&a->target<b->target)));
}
static void qmPick(QMPick*list,unsigned*count,QMPick p){
 for(unsigned i=0;i<*count;i++)if(qmSameTarget(list[i].target,p.target)||(list[i].x==p.x&&list[i].y==p.y)){
  if(!qmBefore(&p,&list[i]))return;
  for(unsigned j=i+1;j<*count;j++)list[j-1]=list[j];--*count;break;
 }
 unsigned at=0;while(at<*count&&!qmBefore(&p,&list[at]))at++;
 unsigned capacity=p.priority<2?QM_MAX_VISIBLE:qmLimit;
 if(at>=capacity)return;
 unsigned end=*count<capacity?(*count)++:*count-1;
 for(unsigned i=end;i>at;i--)list[i]=list[i-1];list[at]=p;
}
static void qmParents(void*local,void*global,void*mini){
 void*parents[3]={local,global,mini};
 for(unsigned side=0;side<3;side++)if(qmParent[side]!=parents[side]){
  if(qmParent[side]&&BtwUiLive(qmParent[side]))for(unsigned i=0;i<QM_MAX_VISIBLE;i++)if(qmWidgets[side][i])qmDestroy(buGui(),qmWidgets[side][i]);
  memset(qmWidgets[side],0,sizeof(qmWidgets[side]));memset(qmWidgetTarget[side],0xff,sizeof(qmWidgetTarget[side]));memset(qmShown[side],0,sizeof(qmShown[side]));qmParent[side]=parents[side];
 }
}
static void qmDraw(unsigned side,unsigned slot,unsigned target,unsigned active,float x,float y){
 void*parent=qmParent[side];if(!parent||slot>=QM_MAX_VISIBLE)return;
 void*w=qmWidgets[side][slot];
 if(!w){char name[64];_snprintf(name,sizeof(name),"BTWQuestMap_%u_%u",side,slot);
  QStr type=borrowed("ImageBox"),skin=borrowed("ImageBox"),id=borrowed(name);
  w=qmCreate(parent,&type,&skin,0,0,16,16,0,&id);if(!w)return;
  qmWidgets[side][slot]=w;qmWidgetTarget[side][slot]=~0u;
  qmXY[side][slot][0]=qmXY[side][slot][1]=INT_MAX;qmShown[side][slot]=0;
  qmSet(w,"ImageTexture","textures\\btwquest\\objective.png");qmSet(w,"NeedMouse","true");qmSet(w,"NeedKey","false");qmDepth(w,0);
 }
 if(qmWidgetTarget[side][slot]!=target||qmWidgetActive80[side][slot]!=active){
  const QMTarget*t=&qmTargets[target];qmNote(w,t->note);
  qmSet(w,"ImageTexture",(t->flags&8)?"textures\\btwquest\\quest_item.png":(t->flags&4)?(active?"textures\\btwquest\\giver_active.png":"textures\\btwquest\\giver_available.png"):"textures\\btwquest\\objective.png");
  qmSet(w,"Colour",active?"0.2 1 0.2 1":"1 1 1 1");
  qmWidgetTarget[side][slot]=target;qmWidgetActive80[side][slot]=(BYTE)active;qmXY[side][slot][0]=INT_MAX;
 }
 int size=active?48:16;int left=(int)x-size/2,top=(int)y-size/2;
 if(qmXY[side][slot][0]!=left||qmXY[side][slot][1]!=top){qmCoord(w,left,top,size,size);qmXY[side][slot][0]=left;qmXY[side][slot][1]=top;}
 if(!qmShown[side][slot]){qmVisible(w,1);qmShown[side][slot]=1;}qmDrawn++;
}
static void qmReport79(const unsigned used[3],const int visible[3],int globalValid){
#ifdef BTW_QUEST_EMBEDDED72
 unsigned diagnostic=(qmStatus&(2u|4u|8u|32u|64u|256u|512u))|(used[0]?0x10000u:0u)|(used[1]?0x20000u:0u)|(used[2]?0x40000u:0u);
 if(diagnostic!=qmDiag79){
  extern void BTWCore_Log(const char*);char line[180];
  _snprintf(line,sizeof(line),"Quest79 map: local=%u world=%u mini=%u; visible=%d/%d/%d; bounds=%d; status=%u",used[0],used[1],used[2],visible[0],visible[1],visible[2],globalValid,qmStatus);
  line[sizeof(line)-1]=0;BTWCore_Log(line);qmDiag79=diagnostic;
 }
#endif
}
static void qmTick(void){
 if(!qmReady||!qmEnabled)return;ULONGLONG now=GetTickCount64();if(now-qmLast<qmInterval)return;qmLast=now;
 if(!logged()){qmHide();qmLastJournal=0;memset(qmStages,0,sizeof(qmStages));return;}
 void*environment=*(void**)(host+0x98a010);QMLocalBase*base=qmBind(environment),*mini=qmBindMini(environment);
 void*global=qmGlobalWidget;void*image=qmGlobalImage;
 qmParents(base?base->local:0,global,mini?mini->local:0);
 int visible[3]={base&&BtwUiVisible(base->local),global&&BtwUiVisible(global),mini&&BtwUiVisible(mini->local)};
 if(!base&&!mini&&!global){
  qmHide();qmStatus&=~2u;const unsigned none[3]={0,0,0};qmReport79(none,visible,0);return;
 }qmStatus|=2u;
 if(!visible[0]&&!visible[1]&&!visible[2]){
  qmHide();const unsigned none[3]={0,0,0};qmReport79(none,visible,0);return;
 }
 if(!qmJournal(environment,now)){
  qmHide();qmStatus|=32u;const unsigned none[3]={0,0,0};qmReport79(none,visible,0);return;
 }qmStatus&=~32u;
 QMView views[2];char prefixes[2][201];
 int localValid[2]={qmViewSnapshot(base,&views[0],prefixes[0]),qmViewSnapshot(mini,&views[1],prefixes[1])};
 if((visible[0]&&!localValid[0])||(visible[2]&&!localValid[1]))qmStatus|=256u;else qmStatus&=~256u;
 int width=image?BtwUiWidth(image):0,height=image?BtwUiHeight(image):0;
 QMGlobal bounds;int globalValid=qmObject&&qmBounds(width,height,&bounds);
 if(visible[1]&&!globalValid)qmStatus|=64u;else qmStatus&=~64u;
 unsigned used[3]={0,0,0};QMPick picks[3][QM_MAX_VISIBLE];qmDrawn=0;
 float origin[2]={0,0};int originInterior=0;char originCell[201]={0};
 int originKnown=qmGetOrigin&&qmGetOrigin(origin,&originInterior,originCell);int haveOrigin=originKnown;
 float globalOrigin[2]={origin[0],origin[1]};
 if(haveOrigin&&originInterior)haveOrigin=qmAnchor(originCell,&globalOrigin[0],&globalOrigin[1]);
 for(unsigned i=0;i<QM_RULE_COUNT;i++){
  const QMRule*r=&qmRules[i];if(!qmRuleAllowed(r))continue;
  const QMTarget*t=&qmTargets[r->target];float x,y,tx=t->x,ty=t->y,gx=t->gx,gy=t->gy;
  if(qmGetLiveXY)qmGetLiveXY(t,&tx,&ty);
  int anchored=(t->flags&2)!=0;
  if(!(t->flags&1)){gx=tx;gy=ty;anchored=1;}else if(!anchored)anchored=qmAnchor(t->cell,&gx,&gy);
  unsigned priority=r->stage?((t->flags&8)?0:1):2;
  for(unsigned side=0;side<2;side++){
   unsigned panel=side?2:0;QMView*v=views+side;const char*prefix=prefixes[side];
   if(!visible[panel]||!localValid[side])continue;
   int eligible=(v->interior&&(t->flags&1)&&!_stricmp(prefix,t->cell))
    ||(!v->interior&&(!(t->flags&1)||anchored));
   float lx=!v->interior&&(t->flags&1)?gx:tx,ly=!v->interior&&(t->flags&1)?gy:ty;
   if(v->interior&&(t->flags&1)&&!eligible)eligible=qmRouteDoor(t->cell,prefix,&lx,&ly);
   x=y=1.e30f;int projected=eligible&&qmProject(v,lx,ly,&x,&y);
   if(eligible&&r->stage)projected=qmEdge93(&x,&y,(float)((v->distance*2+1)*v->tile),(float)((v->distance*2+1)*v->tile),24.f);
   if(projected){
    double dx=x-(float)(v->distance+.5f)*v->tile,dy=y-(float)(v->distance+.5f)*v->tile;
    if(originKnown&&originInterior==(int)v->interior){dx=lx-origin[0];dy=ly-origin[1];}
    qmPick(picks[panel],&used[panel],(QMPick){r->target,priority,x,y,dx*dx+dy*dy});
   }
  }
  if(visible[1]&&globalValid&&anchored){
   x=y=1.e30f;int projected=qmProjectGlobal(gx,gy,bounds.minx,bounds.maxx,bounds.miny,bounds.maxy,width,height,&x,&y);
   if(r->stage)projected=qmEdge93(&x,&y,(float)width,(float)height,24.f);
   if(!projected)continue;
   double dx=haveOrigin?gx-globalOrigin[0]:x-width*.5,dy=haveOrigin?gy-globalOrigin[1]:y-height*.5;
   qmPick(picks[1],&used[1],(QMPick){r->target,priority,x,y,dx*dx+dy*dy});
  }
 }
 for(unsigned side=0;side<3;side++)for(unsigned i=0;i<used[side];i++)
  qmDraw(side,i,picks[side][i].target,picks[side][i].priority<2,picks[side][i].x,picks[side][i].y);
 for(unsigned side=0;side<3;side++)for(unsigned i=used[side];i<QM_MAX_VISIBLE;i++)if(qmWidgets[side][i]&&qmShown[side][i]){qmVisible(qmWidgets[side][i],0);qmShown[side][i]=0;}
 qmStatus=(qmStatus&~(12u|512u))|(visible[0]?4u:0u)|(visible[1]?8u:0u)|(visible[2]?512u:0u);
 qmReport79(used,visible,globalValid);
}
static void qmInvalidate(void){qmLastJournal=0;}
static void qmNewSession(void){qmHide();qmLastJournal=0;memset(qmStages,0,sizeof(qmStages));qmJournalRevision++;
 qmLearnedCount=0;qmHavePrevious=0;qmLastTransit=0;}
