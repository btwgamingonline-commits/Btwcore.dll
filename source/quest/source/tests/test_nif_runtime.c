/* Exercise the real C attachment/ownership code with a mock OSG graph. */
#define main questRegressionMain
#include "test_native.c"
#undef main
int puts(const char*);
typedef struct {void*vt;int references;unsigned mask;void*children[80];unsigned count;}TestNode;
static TestNode sceneParent,glyphs[100];static unsigned loadCount,adds,removes;static int loadWorks=1;
static char loadedPath[100];static void*glyphVt;
static double displayMatrix[16];
static float modelBound[4];
static QStr boneName;
static const float* bound(const void*node){(void)node;return modelBound;}
static const QStr* headName(const void*node){(void)node;return &boneName;}
static double* identityMatrix(double*out,const QNNodePath*path,BYTE ignore){
 (void)path;(void)ignore;memset(out,0,sizeof(displayMatrix));for(unsigned i=0;i<4;i++)out[i*5]=1.;return out;
}
static void display(void*node,const double*matrix){(void)node;memcpy(displayMatrix,matrix,sizeof(displayMatrix));}
static double* headMatrix(double*out,const QNNodePath*path,BYTE ignore){
 identityMatrix(out,path,ignore);out[14]=115.;return out;
}
static unsigned numChildren(const void*p){return ((const TestNode*)p)->count;}
static void* childAt(void*p,unsigned i){return ((TestNode*)p)->children[i];}
static int retain(const void*p){return ++((TestNode*)p)->references;}
static int release(const void*p){TestNode*n=(TestNode*)p;CHECK(n->references>0);return --n->references;}
static BYTE add(void*p,void*c){TestNode*n=p;CHECK(n->count<80);n->children[n->count++]=c;retain(c);adds++;return 1;}
static BYTE removeNode(void*p,void*c){TestNode*n=p;for(unsigned i=0;i<n->count;i++)if(n->children[i]==c){
 for(unsigned j=i+1;j<n->count;j++)n->children[j-1]=n->children[j];n->count--;release(c);removes++;return 1;}return 0;}
static void mask(void*p,unsigned v){((TestNode*)p)->mask=v;}
static void*load(void*m,void**out,const QStr*path){(void)m;CHECK(copyString(path,loadedPath,99));
 if(!loadWorks){*out=0;return out;}
 CHECK(loadCount<100);TestNode*n=&glyphs[loadCount++];n->vt=glyphVt;n->references=1;*out=n;return out;}
static void parentRTTI(void){
 /* A minimal bounded MSVC RTTI descriptor in the guarded mock host. */
 unsigned td=0x1000,col=0x1100,vt=0x1200;const char*name=".?AVPositionAttitudeTransform@SceneUtil@@";
 memcpy(host+td+16,name,strlen(name)+1);unsigned*c=(void*)(host+col);c[0]=1;c[3]=td;c[5]=col;
 *(void**)(host+vt)=host+col;sceneParent.vt=host+vt+8;
 td=0x1300;col=0x1400;vt=0x1500;name=".?AVMatrixTransform@NifOsg@@";
 memcpy(host+td+16,name,strlen(name)+1);c=(void*)(host+col);c[0]=1;c[3]=td;c[5]=col;
 *(void**)(host+vt)=host+col;glyphVt=host+vt+8;
}
int main(void){
 qhHeight=148.f;
 double matrix[16]={0},delta[3];for(unsigned i=0;i<4;i++)matrix[i*5]=1.;
 CHECK(qnOffset(matrix,56,delta)&&delta[0]==0&&delta[1]==0&&delta[2]==56);
 /* A book rotated 90 degrees still gets a vertical marker after the parent transform. */
 matrix[5]=matrix[10]=0;matrix[6]=1;matrix[9]=-1;
 CHECK(qnOffset(matrix,56,delta)&&delta[0]==0&&delta[1]==56&&delta[2]==0);
 CHECK((delta[0]*matrix[2]+delta[1]*matrix[6]+delta[2]*matrix[10])==56);
 BYTE renderData[128]={0};
 QNSlot marker={.height=224};qnLocalToWorld=identityMatrix;qnSetMatrix=display;
 CHECK(qnOrient(&marker,renderData,1)&&displayMatrix[14]==214.);
 CHECK(qhFallbackHeight(224)==128.f&&qhFallbackHeight(117)==117.f);
 TestNode owner={0};boneName=borrowed("Bip01 Head");
 qnName=headName;qnChildren=numChildren;qnChild=childAt;qnLocalToWorld=headMatrix;
 CHECK(qnMarkerLift(&owner,0,1)==125.f&&qnMarkerLift(&owner,0,0)==131.f);
 qnLocalToWorld=identityMatrix;qnName=0;
 marker.lift=125.f;
 CHECK(qnOrient(&marker,renderData,1)&&displayMatrix[14]==125.);
 marker.lift=0.f;
 qnBound=bound;modelBound[2]=5.f;modelBound[3]=10.f;
 CHECK(qnMarkerLift(&owner,1,1)==21.f&&qnMarkerLift(0,1,1)==24.f);
 modelBound[2]=90.f;modelBound[3]=250.f;
 CHECK(qnMarkerLift(&owner,0,1)==160.f&&qnMarkerLift(&owner,0,0)==180.f);
 qnBound=0;qnChildren=0;qnChild=0;
 marker.kind=8u;marker.height=56;
 CHECK(qnOrient(&marker,renderData,1)&&displayMatrix[14]==48.);
 qnLocalToWorld=0;qnSetMatrix=0;
 CHECK(qnHeightLevel(45,1)==56&&qnHeightLevel(150,1)==224&&qnHeightLevel(300,1)==448);
 CHECK(qnHeightLevel(180,0)==224&&qnHeightLevel(300,0)==320);
 host=executable;qmHostSize=sizeof(executable);parentRTTI();sceneParent.references=1;
 qnRef=retain;qnUnref=release;qnAdd=add;qnRemove=removeNode;qnMask=mask;qnLoad=load;qnReady=1;
 qnLocalToWorld=identityMatrix;qnSetMatrix=display;qnChildren=numChildren;qnChild=childAt;
 void*rd[16]={&sceneParent};QHPtr ptr={(void*)0x20000,0,0};
 qnWant((void*)1,&ptr,rd,2,0);qnFinish();
 CHECK(qnDrawn==1&&BTWQuest_GetHeadMarkerCount()==1&&!BTWQuest_GetItemMarkerCount()&&loadCount==1&&adds==1&&sceneParent.count==1);
 CHECK(sceneParent.references==2&&glyphs[0].references==2&&glyphs[0].mask==2);
 CHECK(strstr(loadedPath,"giver_available.nif")&&displayMatrix[14]==qhHeight);
 for(unsigned frame=0;frame<100;frame++){
  for(unsigned i=0;i<QN_MAX;i++)qnSlots[i].seen=0;
  qnWant((void*)1,&ptr,rd,2,0);qnFinish();
 }
 CHECK(loadCount==1&&adds==1&&removes==0); /* graph inheritance, no respawn/position polling */
 qnWant((void*)1,&ptr,rd,4,1);qnFinish();
 CHECK(loadCount==2&&removes==1&&sceneParent.count==1&&!glyphs[0].references);
 CHECK(strstr(loadedPath,"quest_item_object.nif")&&displayMatrix[14]==24.&&BTWQuest_GetItemMarkerCount()==1&&!BTWQuest_GetHeadMarkerCount());
 qnSlots[0].seen=0;qnFinish();CHECK(!qnDrawn&&sceneParent.references==1&&!sceneParent.count);
 CHECK(!glyphs[1].references&&removes==2);
 loadWorks=0;qnWant((void*)1,&ptr,rd,2,0);CHECK(qnLoadFailed&&(qnStatus&128));
 loadWorks=1;qnWant((void*)1,&ptr,rd,2,0);CHECK(loadCount==2); /* bounded failure, no per-frame retry */
 qnWant((void*)1,&ptr,rd,1,0);CHECK(loadCount==3); /* another path still renders */
 clockTime+=5001;qnWant((void*)1,&ptr,rd,2,0);CHECK(loadCount==4); /* retry after repair */
 qnDispose();CHECK(!qnReady&&!qnDrawn&&sceneParent.references==1);
 puts("PASS actual NIF runtime: parent-child ownership, 100-frame reuse, mask, glyph replacement, unload cleanup, missing-resource stop");
 return 0;
}
