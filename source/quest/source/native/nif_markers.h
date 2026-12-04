#ifndef BTW_QUEST_NIF_MARKERS_H
#define BTW_QUEST_NIF_MARKERS_H
/* Exact guarded BTW host, main engine thread only. Nodes are real VFS-loaded
 * NIF instances attached below RefData::mBaseNode. OSG owns movement/rotation;
 * there is no projection, teleport, effect lifetime timer, or network object. */
#define QN_MAX 64u
typedef void*(*QNLoad)(void*,void**,const QStr*);
typedef struct {void*parent,*node;void*ref,*cell;unsigned kind;BYTE seen;void*billboard;unsigned height;float rotation[3];float lift;void*model;} QNSlot;
static QNSlot qnSlots[QN_MAX];
static unsigned qnStatus,qnDrawn,qnGeneration;
static unsigned qnHeads111,qnItems111;static ULONGLONG qnInitRetry111;
static int qnEnabled=1,qnReady,qnLoadFailed;
static ULONGLONG qnLast74;
typedef struct{char path[100];ULONGLONG due;}QNRetry74;
static QNRetry74 qnRetry74[QN_MAX];
static QNRetry74*qnRetryPath74(const char*path){
 QNRetry74*empty=0;for(unsigned i=0;i<QN_MAX;i++){
  if(!strcmp(qnRetry74[i].path,path))return qnRetry74+i;
  if(!qnRetry74[i].path[0]&&!empty)empty=qnRetry74+i;
 }
 if(empty){size_t n=strlen(path);if(n>=sizeof(empty->path))return 0;memcpy(empty->path,path,n+1);}return empty;
}
static int(*qnRef)(const void*),(*qnUnref)(const void*);
static BYTE(*qnAdd)(void*,void*),(*qnRemove)(void*,void*);
static void(*qnMask)(void*,unsigned);
static unsigned(*qnChildren)(const void*);
static void*(*qnChild)(void*,unsigned);
static const float*(*qnBound)(const void*);
static const QStr*(*qnName)(const void*);
typedef struct{void**begin,**end,**cap;}QNNodePath;
static double*(*qnLocalToWorld)(double*,const QNNodePath*,BYTE);
static void(*qnSetMatrix)(void*,const double*);
static float*(*qnRawLocal93)(float*,const QNNodePath*,BYTE);
static void(*qnRawSet93)(void*,const float*);
static double*qnLocalFloat93(double*out,const QNNodePath*p,BYTE ignore){float m[16];qnRawLocal93(m,p,ignore);for(unsigned i=0;i<16;i++)out[i]=m[i];return out;}
static void qnSetFloat93(void*node,const double*m){float value[16];for(unsigned i=0;i<16;i++)value[i]=(float)m[i];qnRawSet93(node,value);}
double sqrt(double);
static QNLoad qnLoad;
static int qnOffset(const double*m,double height,double*out){
 double a=m[0],b=m[1],c=m[2],d=m[4],e=m[5],f=m[6],g=m[8],h=m[9],i=m[10];
 double det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
 if(!(det>1.e-9||det< -1.e-9))return 0;
 double x=(d*h-e*g)/det,y=(b*g-a*h)/det,z=(a*e-b*d)/det;
 double length=sqrt(x*x+y*y+z*z);if(!(length>1.e-9&&length<1.e9))return 0;
 double k=(double)height/length;out[0]=x*k;out[1]=y*k;out[2]=z*k;return 1;
}
static void*qnBillboard(void*node){
 if(qmIs(node,".?AVMatrixTransform@NifOsg@@"))return node;
 unsigned n=qnChildren(node);if(n>4)return 0;
 for(unsigned i=0;i<n;i++){void*c=qnChild(node,i);if(qmIs(c,".?AVMatrixTransform@NifOsg@@"))return c;}
 return 0;
}
static int qnOrient(QNSlot*s,void*rd,int force){
 if(!qnSetMatrix||!qnLocalToWorld)return 1;
 if(!readable((BYTE*)rd+0x6c,12))return 0;
 const float*rotation=(const float*)((BYTE*)rd+0x6c);
 if(!force&&!memcmp(s->rotation,rotation,12))return 1;
 void*nodes[1]={s->parent};QNNodePath path={nodes,nodes+1,nodes+1};double matrix[16],offset[3];
 qnLocalToWorld(matrix,&path,1);
 /* setMatrix replaces the NIF transform, so this is applied once in game. */
 unsigned lower=(s->kind&8u)?QH_OBJECT_LOWER_165:QH_ACTOR_LOWER_165;
 double lift=s->lift>0.f?s->lift:(double)s->height-lower;
 if(!(lift>0.)||!qnOffset(matrix,lift,offset))return 0;
 memset(matrix,0,sizeof(matrix));for(unsigned i=0;i<4;i++)matrix[i*5]=1.;
 matrix[12]=offset[0];matrix[13]=offset[1];matrix[14]=offset[2];
 qnSetMatrix(s->billboard,matrix);memcpy(s->rotation,rotation,12);return 1;
}
static unsigned qnHeightLevel(float top,int object){
 static const unsigned actorLevels[]={160,224,320,448,640,896,1792};
 static const unsigned objectLevels[]={56,112,224,448,896,1792,3584,7168};
 const unsigned*levels=object?objectLevels:actorLevels;unsigned n=object?8:7;
 if(!qmFinite(top)||top<0)return levels[0];
 for(unsigned i=0;i<n;i++)if((float)levels[i]>=top)return levels[i];
 return levels[n-1];
}
static unsigned qnHeight(void*parent,int object){
 /* Original quantized heights remain for the legacy assets and boss/door paths. */
 float top=object?56.f:224.f;
 if(qnChildren&&qnChild&&qnBound){
  unsigned count=qnChildren(parent);
  if(count&&count<=1024){void*model=qnChild(parent,0);
   if(readable(model,8)){const float*b=qnBound(model);
    if(readable(b,16)&&qmFinite(b[2])&&qmFinite(b[3])&&b[3]>=0){float measured=b[2]+b[3]+12.f;if(measured>top)top=measured;}
   }
  }
 }
 return qnHeightLevel(top,object);
}
static void*qnModel(void*parent,const void*glyph){
 if(!qnChildren||!qnChild)return 0;
 unsigned count=qnChildren(parent);if(count>1024)return 0;
 for(unsigned i=0;i<count;i++){
  void*child=qnChild(parent,i);if(child&&child!=glyph)return child;
 }
 return 0;
}
/* OSG Node::asGroup, at the same verified virtual slot as the skill effects.
 * Only descend through the owner's model. Evaluate a short path once per model. */
static int qnHeadPath(void*node,void**path,unsigned depth,unsigned*budget){
 if(!*budget||depth>=24||!readable(node,sizeof(void*)))return 0;
 --*budget;path[depth]=node;
 char name[24];
 if(copyString(qnName(node),name,sizeof(name)-1)&&(!_stricmp(name,"Bip01 Head")||!_stricmp(name,"Head")))return (int)depth+1;
 void**vt=*(void***)node;
 if(!readable(vt,42u*sizeof(void*))||!vt[41])return 0;
 void*group=((void*(*)(void*))vt[41])(node);if(!group)return 0;
 unsigned n=qnChildren(group);if(n>1024)return 0;
 for(unsigned i=0;i<n&&*budget;i++){
  int found=qnHeadPath(qnChild(group,i),path,depth+1,budget);if(found)return found;
 }
 return 0;
}
static float qnMarkerLift(void*model,int object,int inside){
 if(!object&&qnName&&qnChildren&&qnChild&&qnLocalToWorld){
  void*nodes[24];unsigned budget=384;
  int depth=qnHeadPath(model,nodes,0,&budget);
  if(depth){
   QNNodePath path={nodes,nodes+depth,nodes+depth};double matrix[16];
   qnLocalToWorld(matrix,&path,1);
   if(matrix[14]>32.&&matrix[14]<1024.)return (float)matrix[14]+(inside?10.f+QH_INTERIOR_EXTRA_215:16.f);
  }
 }
 if(qnBound&&readable(model,sizeof(void*))){
  const float*b=qnBound(model);
  if(readable(b,16)&&qmFinite(b[2])&&qmFinite(b[3])&&b[3]>=0.f){
   /* The sphere also encloses lateral extent. Avoid using its full radius
    * above the head, particularly for wide weapons or animated clothing. */
   float lift=b[2]+b[3]*(object?.8f:.5f)+(object?8.f:12.f);
   if(object)return lift<14.f?14.f:lift>384.f?384.f:lift;
   if(lift>=48.f&&lift<1024.f){
    float max=inside?qhHeight+12.f+QH_INTERIOR_EXTRA_215:qhHeight+32.f;
    if(inside)lift+=QH_INTERIOR_EXTRA_215;
    return lift>max?max:lift;
   }
  }
 }
 return object?QH_ITEM_FALLBACK:qhHeight+(inside?QH_INTERIOR_EXTRA_215:0.f);
}
static float qnOwnerLift(const QHPtr*p,void*model,int object){
 char cell[201];int inside=0;qiCell(p,cell,&inside);
 return qnMarkerLift(model,object,inside);
}
static int qnHasVisible111(const QHPtr*p){
 if(!qnEnabled||!qnReady||!p)return 0;
 for(unsigned i=0;i<QN_MAX;i++){const QNSlot*s=qnSlots+i;
  if(s->node&&s->seen&&s->ref==p->ref&&s->cell==p->cell)return 1;
 }return 0;
}

static int qnMapOrigin(float out[2],int*inside,char*cell){
 void*e=*(void**)(host+0x98a010),*w=qhWorld(e);if(!w)return 0;
 void*p=*(void**)((BYTE*)w+0xb48);if(!readable(p,0x240))return 0;
 QHPtr ptr={0};((QHPtr*(*)(void*,QHPtr*))(host+0x29ef50))(p,&ptr);
 float pos[3];if(!qhPosition(&ptr,pos,0)||!qiCell(&ptr,cell,inside))return 0;
 out[0]=pos[0];out[1]=pos[1];return 1;
}
static int qnMapLiveXY(const QMTarget*t,float*x,float*y){
 QHPtr match={0};unsigned found=0;
 for(unsigned i=0;i<qhActorCount+qiLiveCount;i++){
  const QHPtr*p=i<qhActorCount?&qhLive[i].ptr:&qiLive[i-qhActorCount].ptr;
  const char*known=i<qhActorCount?qhActors[qhLive[i].actor].id:qiLive[i-qhActorCount].id;
  if(_stricmp(known,t->id))continue;
  char id[161],cell[201];int inside;float pos[3];
  if(!actorId(p,id)||_stricmp(id,t->id)||!qiCell(p,cell,&inside)||inside!=(int)(t->flags&1)
    ||(inside&&_stricmp(cell,t->cell))||!qiObject(p,pos))continue;
  if(match.ref==p->ref)continue;
  match=*p;found++;*x=pos[0];*y=pos[1];
 }
 if(found==1)return 1;
 *x=t->x;*y=t->y;return 0; /* same base ID at multiple placements is ambiguous */
}
static int qnNativeLoad(void*manager,void**node,const QStr*path){
 *node=0;
#ifdef _WIN32
 /* Missing/corrupt resources throw MSVC C++ exceptions. Do not catch access
  * violations or hide an ABI mismatch. Disable new loads after one failure. */
 __try {qnLoad(manager,node,path);}
 __except(_exception_code()==0xe06d7363u?1:0){*node=0;return 0;}
#else
 qnLoad(manager,node,path);
#endif
 return *node!=0;
}
static void qnRelease(QNSlot*s){
 if(s->parent&&s->node)qnRemove(s->parent,s->node);
 if(s->node)qnUnref(s->node);
 if(s->parent)qnUnref(s->parent);
 memset(s,0,sizeof(*s));
}
static void qnClear(void){
 if(qnReady)for(unsigned i=0;i<QN_MAX;i++)if(qnSlots[i].node)qnRelease(&qnSlots[i]);
 qnDrawn=qnHeads111=qnItems111=0;
}
static void qnDispose(void){qnClear();qnReady=0;qnStatus=0;qnLoadFailed=0;qnGeneration=0;qnLast74=0;qnInitRetry111=0;memset(qnRetry74,0,sizeof(qnRetry74));}
static int qnInitialize(void){
 if(qnReady)return 1;
 wchar_t ini[1024];DWORD n=GetModuleFileNameW(self,ini,1024);if(!n||n>=1000)return 0;
 wchar_t*slash=wcsrchr(ini,'\\');if(!slash)return 0;slash[1]=0;wcscat(ini,Q_INI_NAME72);
 qnEnabled=GetPrivateProfileIntW(L"QuestHead",L"UseNifMarkers",1,ini)!=0;
 if(!qnEnabled){qnStatus=16u;return 1;}
 if(!qhABI()){qnStatus=32u;return 0;}
 static const BYTE sceneCall[]={0x48,0x8b,0x49,0x18,0xe8,0xc3,0xb2,0x01,0x00};
 static const BYTE loadPrologue[]={0x40,0x55,0x56,0x57,0x48,0x81,0xec,0x80,0x00,0x00,0x00};
 static const BYTE loadCall[]={0xe8,0x53,0xf6,0x46,0x00};
 /* The 0x70cb8 call is mutable: Weather94 redirects it before Quest starts.
  * Verify the SceneManager entry and ResourceSystem getter, not that patched call.
  * EffectManager::addEffect proves the resource-system field/getter and the
  * getInstance(name) sret calling convention; independently verify both sites. */
 if(!qhSignature(0x70ca4,sceneCall,sizeof(sceneCall))||!qhSignature(0x4e0310,loadPrologue,sizeof(loadPrologue))
){qnStatus=32u;return 0;}
 HMODULE osg=qhImportedModule("osg.dll");if(!osg){qnStatus=64u;return 0;}
#define QN_GET(v,name) do{FARPROC f=GetProcAddress(osg,name);memcpy(&v,&f,sizeof(f));if(!v){qnStatus=64u;return 0;}}while(0)
 QN_GET(qnRef,"?ref@Referenced@osg@@QEBAHXZ");QN_GET(qnUnref,"?unref@Referenced@osg@@QEBAHXZ");
 QN_GET(qnAdd,"?addChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
 QN_GET(qnRemove,"?removeChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
 QN_GET(qnMask,"?setNodeMask@Node@osg@@QEAAXI@Z");
 QN_GET(qnChildren,"?getNumChildren@Group@osg@@UEBAIXZ");
 QN_GET(qnChild,"?getChild@Group@osg@@QEAAPEAVNode@2@I@Z");
 QN_GET(qnBound,"?getBound@Node@osg@@QEBAAEBV?$BoundingSphereImpl@VVec3f@osg@@@2@XZ");
 FARPROC name=GetProcAddress(osg,"?getName@Object@osg@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 memcpy(&qnName,&name,sizeof(name));
 /* The supported EXE imports Matrixd at IAT789938/789b78. Its NifOsg
  * MatrixTransform layout must use those double APIs even if the provider also
  * exports float overloads. Selecting float by availability corrupts transforms. */
 QN_GET(qnLocalToWorld,"?computeLocalToWorld@osg@@YA?AVMatrixd@1@AEBV?$vector@PEAVNode@osg@@V?$allocator@PEAVNode@osg@@@std@@@std@@_N@Z");
 QN_GET(qnSetMatrix,"?setMatrix@MatrixTransform@osg@@QEAAXAEBVMatrixd@2@@Z");

#undef QN_GET
 qnLoad=(QNLoad)(host+0x4e0310);qnReady=1;qnStatus=1u;return 1;
}
static void*qnSceneManager(void*world){
 if(!world||!readable((BYTE*)world+0xb60,8))return 0;
 void*r=*(void**)((BYTE*)world+0xb60);
 if(!qmIs(r,".?AVRenderingManager@MWRender@@")||!readable(r,0xe8))return 0;
 void*effects=*(void**)((BYTE*)r+0xe0);
 if(!readable(effects,0x20))return 0;
 void*resources=*(void**)((BYTE*)effects+0x18);if(!readable(resources,8))return 0;
 void*scene=*(void**)resources;
 return qmIs(scene,".?AVSceneManager@Resource@@")?scene:0;
}
static void qnWant(void*scene,const QHPtr*p,void*rd,unsigned kind,int object){
 void*parent=*(void**)rd;
 if(!parent||(!qmIs(parent,".?AVPositionAttitudeTransform@SceneUtil@@")&&!qmIs(parent,".?AVPositionAttitudeTransform@osg@@")))return;
 unsigned key=kind|(object?8u:0u);
 int measured=qnSetMatrix&&(!object||kind!=3);
 for(unsigned i=0;i<QN_MAX;i++){
  QNSlot*s=&qnSlots[i];
  if(s->node&&s->ref==p->ref&&s->cell==p->cell&&s->parent==parent&&s->kind==key){
   void*model=measured?qnModel(parent,s->node):0;int changed=model!=s->model;
   if(changed){s->model=model;s->lift=qnOwnerLift(p,model,object);}
   if(qnOrient(s,rd,changed))s->seen=1;else qnStatus|=256u;return;
  }
  if(s->node&&s->ref==p->ref&&s->cell==p->cell&&s->parent==parent&&s->kind!=key){
   /* A claimed item/NPC wins over its route hint in the same scan.
    * A changed kind on a later scan still replaces the old marker. */
   unsigned prior=(s->kind&7u)==4?8u:s->kind&8u?0u:s->kind;
   unsigned wanted=kind==4?8u:object?0u:kind;
   if(s->seen&&prior>=wanted)return;qnRelease(s);
  }
 }
 unsigned free=QN_MAX;for(unsigned i=0;i<QN_MAX;i++)if(!qnSlots[i].node){free=i;break;}
 if(free==QN_MAX)return;
 const char*name=kind==4?"quest_item":kind==3?"giver_active":kind==2?"giver_available":"giver_hint";
 unsigned baseHeight=object?56:160,height=measured?baseHeight:qnHeight(parent,object);
 char path[100];
 /* Door routes have a single base resource, not a generated height family.
  * qnOrient sets the real height from the owner's live model. */
 if(height==baseHeight||(object&&kind==3&&qnSetMatrix))_snprintf(path,sizeof(path),"meshes\\btwquest\\%s%s.nif",name,object?"_object":"");
 else _snprintf(path,sizeof(path),"meshes\\btwquest\\%s%s_h%u.nif",name,object?"_object":"",height);
 QNRetry74*retry=qnRetryPath74(path);ULONGLONG now=GetTickCount64();
 if(!retry||(retry->due&&now<retry->due))return;
 QStr asset=borrowed(path);void*node=0;
 if(!qnNativeLoad(scene,&node,&asset)){
  qnStatus|=128u;qnLoadFailed=1;retry->due=now+5000;
#ifdef BTW_QUEST_EMBEDDED72
  extern void BTWCore_Log(const char*);
  char message[220];_snprintf(message,sizeof(message),"Quest74: NIF load failed: %s; this path retries in5s, other markers remain enabled.",path);message[sizeof(message)-1]=0;BTWCore_Log(message);
#endif
  return;
 }
 retry->due=0;qnLoadFailed=0;
 for(unsigned i=0;i<QN_MAX;i++)if(qnRetry74[i].due)qnLoadFailed=1;
 if(!qnLoadFailed)qnStatus&=~128u;
 void*billboard=qnSetMatrix?qnBillboard(node):0;
 void*model=measured?qnModel(parent,0):0;
 QNSlot pending={.parent=parent,.node=node,.ref=p->ref,.cell=p->cell,.kind=key,.seen=1,
  .billboard=billboard,.height=height,.lift=measured?qnOwnerLift(p,model,object):0.f,.model=model};
 if((qnSetMatrix&&!billboard)||!qnOrient(&pending,rd,1)){qnUnref(node);qnStatus|=256u;retry->due=now+5000;return;}
 qnMask(node,2u); /* Mask_Effect: no picking, detection target or map geometry. */
 qnRef(parent);
 if(!qnAdd(parent,node)){qnUnref(parent);qnUnref(node);qnStatus|=256u;retry->due=now+5000;return;}
 qnSlots[free]=pending;
}
static void qnFinish(void){
 qnDrawn=qnHeads111=qnItems111=0;
 for(unsigned i=0;i<QN_MAX;i++){
  QNSlot*s=&qnSlots[i];if(!s->node)continue;
  if(!s->seen)qnRelease(s);
  else{qnDrawn++;if((s->kind&7u)==4)qnItems111++;else qnHeads111++;}
 }
}
#include "door_runtime107.h"
static void qnTick(void){
 if(!qnEnabled||!qnReady)return;
 ULONGLONG now=GetTickCount64();if(qnLast74&&now-qnLast74<qhInterval)return;qnLast74=now;
 qnDrawn=qnHeads111=qnItems111=0;
 if(!logged()){qnClear();qhActorCount=0;qhLastScan=0;return;}
 void*e=*(void**)(host+0x98a010),*world=qhWorld(e),*scene=qnSceneManager(world);
 float player[3];
 if(!scene||!qhPlayerPosition(world,player)||!qmJournal(e,GetTickCount64())){qnClear();qnStatus|=512u;return;}
 qnStatus&=~512u;
 if(qnGeneration!=qmJournalRevision){qnGeneration=qmJournalRevision;qhLastScan=0;}
 if(qhEnabled&&(!qhLastScan||now-qhLastScan>=qhScanInterval)){
  qhLastScan=now;if(!qhScan(e,player)){qnClear();qhStatus|=512u;return;}
  qhStatus&=~512u;
 }
 for(unsigned i=0;i<QN_MAX;i++)qnSlots[i].seen=0;
 if(qiReady&&qiEnabled)for(unsigned i=0;i<qiLiveCount;i++){
  QILive*l=&qiLive[i];float pos[3];void*rd=0;char id[161];
  if(!qiNeeded[l->item]||!qiObject(&l->ptr,pos)||!qhNear(player,pos,qhRadius)
    ||!actorId(&l->ptr,id)||_stricmp(id,l->id)||!qhPosition(&l->ptr,pos,&rd))continue;
  void*cl=*(void**)((BYTE*)l->ptr.ref+8);void**vt=readable(cl,8)?*(void***)cl:0;
  int object=vt!=(void**)(host+0x7bd2c0)&&vt!=(void**)(host+0x7bcd40);
  qnWant(scene,&l->ptr,rd,4,object);
 }
 if(qhEnabled)for(unsigned i=0;i<qhActorCount;i++){
  QHLive*l=&qhLive[i];unsigned kind=qhActorPolicy(l->actor);float pos[3];void*rd=0;char id[161];
  if(!kind||qiActorMarked(&l->ptr)||!qhNPC(&l->ptr,pos,&rd)||!qhNear(player,pos,qhRadius)
    ||!actorId(&l->ptr,id)||_stricmp(id,qhActors[l->actor].id))continue;
  qnWant(scene,&l->ptr,rd,kind,0);
 }
 qdTick107(scene,world,player);
 qnFinish();
}
/* NIF and projected icons share candidates and scan timestamps. A failed NIF
 * does not suppress every other actor, nor produce a duplicate when it recovers.
 * No server packet, timer, inactive-cell load, or second module is introduced. */
static void qnHeadTick111(void){
 ULONGLONG now=GetTickCount64();
 if(((!qhReady&&qhEnabled)||(!qnReady&&qnEnabled))&&(!qnInitRetry111||now>=qnInitRetry111)){
  qnInitRetry111=now+2000;
  if(!qhReady&&qhEnabled)qhInitialize();
  if(!qnReady&&qnEnabled)qnInitialize();
 }
 if(qnEnabled&&qnReady)qnTick();
 if(!qnEnabled)qhTick();else qhHide();
}

#endif
