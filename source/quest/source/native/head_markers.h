#ifndef BTW_QUEST_HEAD_MARKERS_H
#define BTW_QUEST_HEAD_MARKERS_H
/* Include after map_runtime.h, head_catalog.h and qhActorPolicy(unsigned).
 * All host calls below are inherited from the exact-client RC12 source ABI.
 * OSG access uses real DLL exports and bounded RTTI, never Camera offsets.
 * Only the main-frame callback may invoke initialization/tick/disposal. */
#include "head_projection.h"
#define QH_MAX_VISIBLE 64u
#define QH_SCAN_MAX 8192u
typedef struct{void*ref,*cell,*container;} QHPtr;
static int qnHasVisible111(const QHPtr*);
static unsigned qiAppend(const QHCamera*,const float*,int,int,unsigned);
static int qiActorMarked(const QHPtr*);
static void qiHide(void);
typedef struct{QHPtr*begin,*end,*cap;} QHPtrVector;
typedef struct{QHPtr ptr;unsigned actor;double distance;} QHLive;
static unsigned qhStatus,qhDrawn,qhLimit=32,qhInterval=100,qhScanInterval=1000;
static unsigned qhActorCount;
static int qhReady,qhEnabled=1;
static int qiCell(const QHPtr*,char[201],int*);
static float qhRadius=4096.f,qhHeight=(float)QH_HEAD_FALLBACK;
static ULONGLONG qhLast,qhLastScan,qhLastBind;
static QHLive qhLive[QH_MAX_VISIBLE];
static void*qhParent,*qhWidgets[QH_MAX_VISIBLE];
static BYTE qhShown[QH_MAX_VISIBLE],qhKind[QH_MAX_VISIBLE];
static int qhXY[QH_MAX_VISIBLE][2];
static BYTE*qhOsg,*qhViewerImage;static unsigned qhOsgSize,qhViewerSize;
static void*(*qhGetCamera)(void*);
static const double*(*qhGetView)(void*),*(*qhGetProjection)(void*);

static int qhSignature(unsigned rva,const BYTE*bytes,unsigned count){
 return qmHostRange(host+rva,count)&&!memcmp(host+rva,bytes,count);
}
static int qhABI(void){
 static const BYTE position[]={0x48,0x8d,0x41,0x60,0xc3};
 static const BYTE dead[]={0x0f,0xb6,0x81,0xa0,0x01,0,0,0xc3};
 static const BYTE player[]={0x48,0x8b,0x81,0x38,0x02,0,0,0x48,0x89,0x42,0x08,
  0x48,0x8b,0xc2,0x48,0x89,0x0a,0x48,0xc7,0x42,0x10,0,0,0,0,0xc3};
 static const BYTE render[]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0x60,0x0b,0,0};
 static const BYTE effects[]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0xe0,0,0,0};
 return qhSignature(0x24d560u,position,sizeof(position))&&qhSignature(0x367dd0u,dead,sizeof(dead))
  &&qhSignature(0x29ef50u,player,sizeof(player))&&qhSignature(0x2728c0u,render,sizeof(render))
  &&qhSignature(0x42260u,effects,sizeof(effects))
  &&qmHostRange(host+0x7bd2c0u,56)&&*(void**)(host+0x7bd2f0u)==host+0x3387a0u
  &&qmHostRange(host+0x2ad490u,16)&&qmHostRange(host+0x736950u,8);
}
static int qhTailEqual(const char*name,const char*tail){
 unsigned a=0,b=0;while(a<200&&name[a])a++;while(tail[b])b++;
 if(a==200||a<b)return 0;
 for(unsigned i=0;i<b;i++){char c=name[a-b+i],d=tail[i];if(c>='A'&&c<='Z')c+=32;if(d>='A'&&d<='Z')d+=32;if(c!=d)return 0;}return 1;
}
static HMODULE qhImportedModule(const char*tail){
 /* Module names come from this verified EXE's real import directory. */
 if(!qmHostRange(host,64))return 0;int offset=((IMAGE_DOS_HEADER*)host)->e_lfanew;
 if(offset<64||offset>4096||!qmHostRange(host+offset,sizeof(IMAGE_NT_HEADERS64)))return 0;
 IMAGE_NT_HEADERS64*nt=(void*)(host+offset);
 IMAGE_DATA_DIRECTORY dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
 if(!dir.VirtualAddress||dir.Size<sizeof(IMAGE_IMPORT_DESCRIPTOR))return 0;
 unsigned bound=dir.Size/sizeof(IMAGE_IMPORT_DESCRIPTOR);if(bound>256)bound=256;
 for(unsigned i=0;i<bound;i++){
  IMAGE_IMPORT_DESCRIPTOR*d=(void*)(host+dir.VirtualAddress+i*sizeof(*d));
  if(!qmHostRange(d,sizeof(*d))||!d->Name)break;
  const char*name=(const char*)host+d->Name;
  if(!qmHostRange(name,200)||!qhTailEqual(name,tail))continue;
  wchar_t wide[201];unsigned j=0;for(;j<200&&name[j];j++)wide[j]=(BYTE)name[j];wide[j]=0;
  HMODULE m=GetModuleHandleW(wide);if(m)return m;
 }return 0;
}
static int qhBindOSG(void){
 HMODULE osg=qhImportedModule("osg.dll"),viewer=qhImportedModule("osgViewer.dll");
 if(!osg||!viewer)return 0;qhOsg=osg;qhViewerImage=viewer;
 qhOsgSize=qmImageSize(osg);qhViewerSize=qmImageSize(viewer);
 if(!qhOsgSize||!qhViewerSize)return 0;
#define QH_OSG(v,n) do{FARPROC f=GetProcAddress(osg,n);memcpy(&v,&f,sizeof(f));if(!v||!qmImageRange(f,1,qhOsg,qhOsgSize))return 0;}while(0)
 QH_OSG(qhGetCamera,"?getCamera@View@osg@@QEAAPEAVCamera@2@XZ");
 QH_OSG(qhGetView,"?getViewMatrix@Camera@osg@@QEBAAEBVMatrixd@2@XZ");
 QH_OSG(qhGetProjection,"?getProjectionMatrix@Camera@osg@@QEBAAEBVMatrixd@2@XZ");
#undef QH_OSG
 return 1;
}
static void*qhWorld(void*environment){
 if(!readable(environment,56))return 0;void*world=*(void**)environment;
 return readable(world,0xb68)&&*(void**)world==host+0x7b7268u?world:0;
}
static int qhCameraSnapshot(void*world,QHCamera*out){
 if(!qhGetCamera||!qhGetView||!qhGetProjection||!readable((BYTE*)world+0xb60,8))return 0;
 void*render=*(void**)((BYTE*)world+0xb60);
 if(!qmIs(render,".?AVRenderingManager@MWRender@@")||!readable(render,0x28))return 0;
 /* RenderingInterface vptr; near/far uniforms; IntersectionVisitor; Viewer.
  * This source layout is cross-checked by the actual Viewer RTTI below. */
 void*viewer=*(void**)((BYTE*)render+0x20);
 const char*type=qmTypeAt(viewer,qhViewerImage,qhViewerSize);
 if(!type||strcmp(type,".?AVViewer@osgViewer@@"))return 0;
 void*view=qmCastAt(viewer,".?AVView@osg@@",qhViewerImage,qhViewerSize);if(!readable(view,8))return 0;
 void*camera=qhGetCamera(view);
 const char*cameraType=qmTypeAt(camera,qhOsg,qhOsgSize);
 if(!cameraType||strcmp(cameraType,".?AVCamera@osg@@"))return 0;
 const double*v=qhGetView(camera),*p=qhGetProjection(camera);
 if(!readable(v,16*sizeof(double))||!readable(p,16*sizeof(double)))return 0;
 memcpy(out->view,v,sizeof(out->view));memcpy(out->projection,p,sizeof(out->projection));
 return qhCameraValid(out);
}
static int qhPosition(const QHPtr*p,float out[3],void**data){
 if(!p||!p->ref||!p->cell||p->container||!readable(p->ref,0x48))return 0;
 void*rd=((void*(*)(const QHPtr*))(host+0x2ad490u))(p);
 if(!readable(rd,0x78))return 0;
 const float*pos=((const float*(*)(const void*))(host+0x24d560u))(rd);
 if(!readable(pos,24))return 0;
 memcpy(out,pos,3*sizeof(float));if(!qhVector(out))return 0;if(data)*data=rd;return 1;
}
static int qhNPC(const QHPtr*p,float out[3],void**data){
 void*rd=0;if(!qhPosition(p,out,&rd))return 0;
 void*cls=*(void**)((BYTE*)p->ref+8);
 if(!readable(cls,8)||*(void**)cls!=host+0x7bd2c0u)return 0;
 /* Locals is 80 bytes; RefData position at +0x60 is checked by qhABI.
  * Enabled/deleted/count lie immediately before that anchored position. */
 BYTE*ref=rd;if(ref[0x58]||ref[0x59]!=1||!*(int*)(ref+0x5c))return 0;
 void*node=*(void**)rd;if(!readable(node,8))return 0;
 void*stats=((void*(*)(void*,const QHPtr*))(host+0x3387a0u))(cls,p);
 if(!readable(stats,0x1a1)||((BYTE(*)(void*))(host+0x367dd0u))(stats))return 0;
 if(data)*data=rd;return 1;
}
static int qhPlayerPosition(void*world,float out[3]){
 if(!readable((BYTE*)world+0xb48,8))return 0;void*player=*(void**)((BYTE*)world+0xb48);
 if(!readable(player,0x240))return 0;QHPtr ptr={0};
 ((QHPtr*(*)(void*,QHPtr*))(host+0x29ef50u))(player,&ptr);
 return qhPosition(&ptr,out,0);
}
static int qhFreeVector(const QHPtrVector*v){
 uintptr_t begin=(uintptr_t)v->begin,end=(uintptr_t)v->end,cap=(uintptr_t)v->cap;
 if(!begin)return !end&&!cap;
 if(end<begin||cap<end||cap-begin>2097152u||(cap-begin)%sizeof(QHPtr))return 0;
 void*allocation=v->begin;
 if(cap-begin>=4096){
  if(begin<8||!readable((void*)(begin-8),8))return 0;
  allocation=*(void**)(begin-8);uintptr_t raw=(uintptr_t)allocation;
  if(raw>=begin||begin-raw<8||begin-raw>39)return 0;
 }
 ((void(*)(void*))(host+0x736950u))(allocation);return 1;
}
static int qhSameId(const char*a,const char*b){return !_stricmp(a,b);}
static unsigned qhCatalog(const QHPtr*p){
 char id[161];if(!actorId(p,id))return QH_ACTOR_COUNT;
 /* Catalog IDs are ASCII, sorted case-insensitively by the generator. */
 unsigned lo=0,hi=QH_ACTOR_COUNT;
 while(lo<hi){unsigned mid=lo+(hi-lo)/2;int c=_stricmp(id,qhActors[mid].id);if(c>0)lo=mid+1;else hi=mid;}
 while(lo<QH_ACTOR_COUNT&&qhSameId(id,qhActors[lo].id)){if(qhActorPolicy(lo))return lo;lo++;}
 return QH_ACTOR_COUNT;
}
static void qhSelect(const QHPtr*p,unsigned actor,double distance){
 unsigned at=0;while(at<qhActorCount&&qhLive[at].distance<=distance)at++;
 if(at>=qhLimit)return;
 unsigned n=qhActorCount<qhLimit?qhActorCount++:qhLimit-1;
 for(unsigned i=n;i>at;i--)qhLive[i]=qhLive[i-1];
 qhLive[at].ptr=*p;qhLive[at].actor=actor;qhLive[at].distance=distance;
}
static int qhScan(void*environment,const float player[3]){
 qhActorCount=0;
 if(!readable((BYTE*)environment+32,8))return 0;void*manager=*(void**)((BYTE*)environment+32);
 if(!qmIs(manager,".?AVMechanicsManager@MWMechanics@@")||!readable(manager,8))return 0;
 void**vt=*(void***)manager;if(!qmHostRange(vt,37*8)||!qmHostRange(vt[36],1))return 0;
 QHPtrVector vector={0};((void(*)(void*,const float*,float,QHPtrVector*))vt[36])(manager,player,qhRadius,&vector);
 uintptr_t begin=(uintptr_t)vector.begin,end=(uintptr_t)vector.end,cap=(uintptr_t)vector.cap;
 int good=(!begin&&!end&&!cap)||(begin&&end>=begin&&cap>=end&&cap-begin<=2097152u
  &&(end-begin)%sizeof(QHPtr)==0&&(cap-begin)%sizeof(QHPtr)==0);
 unsigned count=good?(unsigned)((end-begin)/sizeof(QHPtr)):0;if(count>QH_SCAN_MAX)count=QH_SCAN_MAX;
 if(count&&!readable(vector.begin,(size_t)count*sizeof(QHPtr)))good=0;
 if(good)for(unsigned i=0;i<count;i++){
  const QHPtr*p=&vector.begin[i];unsigned actor=qhCatalog(p);if(actor>=QH_ACTOR_COUNT)continue;
  float pos[3];if(!qhNPC(p,pos,0)||!qhNear(player,pos,qhRadius))continue;
  qhSelect(p,actor,qhDistance2(player,pos));
 }
 /* The native vector owns its allocation even if element validation fails. */
 int released=qhFreeVector(&vector);
 if(!good||!released){qhActorCount=0;return 0;}return 1;
}
static void qhHide(void){
 qiHide();
 if(qhReady&&qhParent&&BtwUiLive(qhParent))for(unsigned i=0;i<QH_MAX_VISIBLE;i++)
  if(qhWidgets[i]&&qhShown[i]){qmVisible(qhWidgets[i],0);qhShown[i]=0;}
 qhDrawn=0;qhStatus&=~8u;
}
static void qhWidgetsClear(void){
 if(qhReady&&qhParent&&BtwUiLive(qhParent))for(unsigned i=0;i<QH_MAX_VISIBLE;i++)
  if(qhWidgets[i])qmDestroy(buGui(),qhWidgets[i]);
 memset(qhWidgets,0,sizeof(qhWidgets));memset(qhShown,0,sizeof(qhShown));memset(qhKind,0,sizeof(qhKind));
 qhParent=0;qhDrawn=0;
}
static void qhDispose(void){
 qhWidgetsClear();memset(qhLive,0,sizeof(qhLive));qhActorCount=0;
 qhReady=0;qhStatus=0;qhLast=qhLastScan=qhLastBind=0;
 qhGetCamera=0;qhGetView=qhGetProjection=0;qhOsg=qhViewerImage=0;qhOsgSize=qhViewerSize=0;
}
static int qhInitialize(void){
 if(qhReady)return 1;
 wchar_t ini[1024];DWORD n=GetModuleFileNameW(self,ini,1024);if(!n||n>=1000)return 0;
 wchar_t*slash=wcsrchr(ini,'\\');if(!slash)return 0;slash[1]=0;wcscat(ini,Q_INI_NAME72);
 qhEnabled=GetPrivateProfileIntW(L"QuestHead",L"Enabled",1,ini)!=0;
 if(!qhEnabled){qhStatus=16;return 1;}
 unsigned value=GetPrivateProfileIntW(L"QuestHead",L"MaxMarkers",32,ini);qhLimit=value<1?1:value>64?64:value;
 value=GetPrivateProfileIntW(L"QuestHead",L"RefreshMilliseconds",100,ini);qhInterval=value<100?100:value>1000?1000:value;
 value=GetPrivateProfileIntW(L"QuestHead",L"ScanMilliseconds",1000,ini);qhScanInterval=value<500?500:value>5000?5000:value;
 value=GetPrivateProfileIntW(L"QuestHead",L"Distance",4096,ini);qhRadius=(float)(value<128?128:value>8192?8192:value);
 value=GetPrivateProfileIntW(L"QuestHead",L"HeadOffset",QH_HEAD_FALLBACK,ini);qhHeight=qhFallbackHeight(value);
 qmHostSize=qmImageSize(host);if(!qhABI()){qhStatus=32;return 0;}
 HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");
 if(!gui||!quest_check_module(gui,qmGuiSHA)||!BtwUiInit(gui)){qhStatus=256;return 0;}
 qmGuiImage=gui;qmGuiSize=qmImageSize(gui);if(!qmGuiSize){qhStatus=256;return 0;}
 /* Head markers remain independently usable with [QuestMap] Enabled=0. */
#define QH_GUI(v,n) do{FARPROC f=GetProcAddress(gui,n);memcpy(&v,&f,sizeof(f));if(!v){qhStatus=256;return 0;}}while(0)
 QH_GUI(qmCreate,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");
 QH_GUI(qmVisible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");QH_GUI(qmCoord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");
 QH_GUI(qmProperty,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
 QH_GUI(qmDestroy,"?destroyWidget@Gui@MyGUI@@QEAAXPEAVWidget@2@@Z");QH_GUI(qmDepth,"?setDepth@Widget@MyGUI@@QEAAXH@Z");
#undef QH_GUI
 qhReady=1;qhStatus=1;if(!qhBindOSG())qhStatus|=64;return 1;
}
static int qhHud(void){
 if(qhParent&&BtwUiLive(qhParent))return BtwUiVisible(qhParent);
 qhWidgetsClear();void*w=BtwUiLookup("HealthFrame",0,0);if(!w)w=BtwUiLookup("Crosshair",0,0);
 if(!w)return 0;void*parent=BtwUiRoot(w);
 int budget=2048;
 if(!parent||BtwUiWidth(parent)<320||BtwUiHeight(parent)<200||!BtwUiSearch(parent,"MiniMapBox",0,0,0,&budget))return 0;
 qhParent=parent;return BtwUiVisible(parent);
}
static void qhDraw(unsigned slot,unsigned kind,int x,int y){
 if(slot>=qhLimit||!qhParent)return;void*w=qhWidgets[slot];
 if(!w){
  char name[64];_snprintf(name,sizeof(name),"BTWQuestHead_%u",slot);
  QStr type=borrowed("ImageBox"),skin=borrowed("ImageBox"),id=borrowed(name);
  w=qmCreate(qhParent,&type,&skin,0,0,20,24,0,&id);if(!w)return;
  qhWidgets[slot]=w;qhXY[slot][0]=qhXY[slot][1]=INT_MAX;
  qmSet(w,"NeedMouse","false");qmSet(w,"NeedKey","false");qmSet(w,"InheritsPick","false");qmDepth(w,0);
 }
 if(kind!=qhKind[slot]){
  qmSet(w,"ImageTexture",kind==4?"textures\\btwquest\\quest_item.png":kind==3?"textures\\btwquest\\giver_active.png":kind==2?"textures\\btwquest\\giver_available.png":"textures\\btwquest\\giver_hint.png");
  qmSet(w,"Colour",kind>=3?"0.2 1 0.2 1":"1 1 1 1");
  qhKind[slot]=(BYTE)kind;
 }
 x-=10;y-=24;
 if(qhXY[slot][0]!=x||qhXY[slot][1]!=y){qmCoord(w,x,y,20,24);qhXY[slot][0]=x;qhXY[slot][1]=y;}
 if(!qhShown[slot]){qmVisible(w,1);qhShown[slot]=1;}qhDrawn++;
}
static void qhFinishHud111(unsigned used){
 for(unsigned i=used;i<QH_MAX_VISIBLE;i++)if(qhWidgets[i]&&qhShown[i]){qmVisible(qhWidgets[i],0);qhShown[i]=0;}
 if(qhDrawn)qhStatus|=8u;else qhStatus&=~8u;
}
static void qhTick(void){
 if(!qhReady||!qhEnabled)return;ULONGLONG now=GetTickCount64();
 if(qhLast&&now-qhLast<qhInterval)return;qhLast=now;
 if(!logged()){qhHide();qhLastScan=0;qhActorCount=0;return;}
 void*environment=*(void**)(host+0x98a010u),*world=qhWorld(environment);
 if(!world){qhHide();qhStatus&=~2u;qhActorCount=0;return;}qhStatus|=2u;
 if((!qhGetCamera||!qhGetView||!qhGetProjection)&&(!qhLastBind||now-qhLastBind>=1000)){
  qhLastBind=now;if(qhBindOSG())qhStatus&=~64u;else qhStatus|=64u;
 }
 QHCamera camera;if(!qhCameraSnapshot(world,&camera)){qhHide();qhStatus=(qhStatus&~4u)|128u;return;}
 qhStatus=(qhStatus|4u)&~128u;
 if(!qhHud()){qhHide();qhStatus|=256u;return;}qhStatus&=~256u;
 float player[3];if(!qhPlayerPosition(world,player)){qhHide();return;}
 if(!qmJournal(environment,now)){qhHide();return;}
 if(!qhLastScan||now-qhLastScan>=qhScanInterval){
  qhLastScan=now;if(!qhScan(environment,player)){qhHide();qhStatus|=512u;return;}qhStatus&=~512u;
 }
 int width=BtwUiWidth(qhParent),height=BtwUiHeight(qhParent);unsigned used=0;qhDrawn=0;
 used=qiAppend(&camera,player,width,height,used);
 for(unsigned i=0;i<qhActorCount&&used<qhLimit;i++){
  QHLive*live=&qhLive[i];unsigned kind=qhActorPolicy(live->actor);if(!kind||kind>3||qnHasVisible111(&live->ptr))continue;
  float pos[3];void*rd=0;if(qiActorMarked(&live->ptr)||!qhNPC(&live->ptr,pos,&rd)||!qhNear(player,pos,qhRadius))continue;
  /* RefData pointers can change when a cell unloads. Recheck identity before
   * using a cached candidate, even if freed storage has been recycled. */
  char id[161];if(!actorId(&live->ptr,id)||!qhSameId(id,qhActors[live->actor].id))continue;
  float scale=1.f;void*node=*(void**)rd;
  if(qmIs(node,".?AVPositionAttitudeTransform@SceneUtil@@")&&readable(node,0x130)){
   const float*s=(const float*)((BYTE*)node+0x120);if(s[2]>=.25f&&s[2]<=4.f)scale=s[2];
  }
  char cell[201];int inside=0;qiCell(&live->ptr,cell,&inside);
  pos[2]+=(qhHeight+(inside?QH_INTERIOR_EXTRA_215:0.f))*scale;int x,y;if(!qhProject(&camera,pos,width,height,24,&x,&y))continue;
  qhDraw(used++,kind,x,y);
 }
 qhFinishHud111(used);
}
#endif
