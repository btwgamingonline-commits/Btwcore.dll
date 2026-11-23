#ifndef BTW_WORLD_BOSS97_H
#define BTW_WORLD_BOSS97_H
/* Independent of journal/catalog limits. One authoritative server lease, three
 * cached UI widgets and one owned NIF. No raw engine Ptr survives a refresh. */
typedef struct {int n,t,rl,rh,ml,mh,x,y,z,gx,gy,i,a,c,rev;}QWBState97;
typedef struct {void*parent,*widget;int x,y;BYTE shown;}QWBMap97;
static QWBState97 qwb97;
static QWBMap97 qwbMaps97[3];
static QNSlot qwbHead97;
static ULONGLONG qwbTick97,qwbPacket97,qwbScan97,qwbRetry97;
static void*qwbWorld97;
static int qwbABI97;
static unsigned qwbHash97(const char*s){unsigned h=0;for(;*s;s++){unsigned b=(BYTE)*s;if(b>=65&&b<=90)b+=32;h=(h*31+b)%8388607u;}return h+1;}
static void qwbHide97(void){
 for(unsigned i=0;i<3;i++){QWBMap97*m=qwbMaps97+i;
  if(m->widget&&m->shown&&BtwUiLive(m->widget)){qmVisible(m->widget,0);m->shown=0;}}
 if(qwbHead97.node)qnRelease(&qwbHead97);
}
static void qwbClear97(void){qwbHide97();memset(&qwb97,0,sizeof(qwb97));qwbPacket97=qwbScan97=qwbRetry97=0;qwbWorld97=0;}
static void qwbDispose97(void){
 qwbClear97();for(unsigned i=0;i<3;i++)if(qwbMaps97[i].widget&&BtwUiLive(qwbMaps97[i].widget))qmDestroy(buGui(),qwbMaps97[i].widget);
 memset(qwbMaps97,0,sizeof(qwbMaps97));qwbTick97=0;qwbABI97=0;
}
static int qwbRead97(ULONGLONG now){
 QWBState97 s={0};if(!global("btw_wb97_rev",&s.rev)||s.rev<1||s.rev>8388607)return 0;
 if(s.rev==qwb97.rev)return !qwb97.n||(qwbPacket97&&now-qwbPacket97<=25000);
 if(!global("btw_wb97_n",&s.n)||s.n<0||s.n>1)return 0;
 if(s.n){
#define WB97_READ(k) if(!global("btw_wb97_"#k,&s.k))return 0
  WB97_READ(t);WB97_READ(rl);WB97_READ(rh);WB97_READ(ml);WB97_READ(mh);
  WB97_READ(x);WB97_READ(y);WB97_READ(z);WB97_READ(gx);WB97_READ(gy);WB97_READ(i);WB97_READ(a);WB97_READ(c);
#undef WB97_READ
  if(s.t<1||s.t>8388607||s.rl<0||s.rl>65535||s.rh<0||s.rh>65535||s.ml<0||s.ml>65535||s.mh<0||s.mh>65535
   ||(!s.rl&&!s.rh&&!s.ml&&!s.mh)||s.i<0||s.i>1||s.a<0||s.a>1||s.c<1||s.c>8388607)return 0;
  const int*v=&s.x;for(unsigned i=0;i<5;i++)if(v[i]<-8000000||v[i]>8000000)return 0;
 }
 int end;if(!global("btw_wb97_rev",&end)||end!=s.rev)return 0;
 if(s.rev!=qwb97.rev)qwbPacket97=now;
 if(qwb97.t!=s.t||qwb97.rl!=s.rl||qwb97.rh!=s.rh||qwb97.ml!=s.ml||qwb97.mh!=s.mh){
  if(qwbHead97.node)qnRelease(&qwbHead97);qwbScan97=qwbRetry97=0;
 }
 qwb97=s;return !s.n||(qwbPacket97&&now-qwbPacket97<=25000);
}
static void qwbMap97(unsigned side,void*parent,int show,float x,float y){
 QWBMap97*m=qwbMaps97+side;
 if(parent!=m->parent||(m->widget&&!BtwUiLive(m->widget))){
  if(m->widget&&BtwUiLive(m->widget))qmDestroy(buGui(),m->widget);
  memset(m,0,sizeof(*m));m->parent=parent;m->x=m->y=INT_MAX;
 }
 if(!show||!parent){if(m->widget&&m->shown){qmVisible(m->widget,0);m->shown=0;}return;}
 if(!m->widget){char name[48];_snprintf(name,sizeof(name),"BTWWorldBoss97_%u",side);
  QStr type=borrowed("ImageBox"),skin=borrowed("ImageBox"),id=borrowed(name);
  m->widget=qmCreate(parent,&type,&skin,0,0,32,32,0,&id);if(!m->widget)return;
  qmSet(m->widget,"ImageTexture","textures\\btwquest\\world_boss97.png");
  qmSet(m->widget,"NeedMouse","true");qmSet(m->widget,"NeedKey","false");qmDepth(m->widget,0);
  qmNote(m->widget,"Мировой босс");
 }
 int left=(int)x-16,top=(int)y-16;if(left!=m->x||top!=m->y){qmCoord(m->widget,left,top,32,32);m->x=left;m->y=top;}
 if(!m->shown){qmVisible(m->widget,1);m->shown=1;}
}
static void qwbMapsTick97(void*e){
 QMLocalBase*views[2]={qmBind(e),qmBindMini(e)};
 for(unsigned side=0;side<2;side++){
  QMLocalBase*b=views[side];QMView v;char prefix[201];float x=0,y=0;int show=0;
  if(b&&BtwUiVisible(b->local)&&qmViewSnapshot(b,&v,prefix)){
   int eligible=v.interior?(qwb97.i&&qwbHash97(prefix)==(unsigned)qwb97.c):(!qwb97.i||qwb97.a);
   float tx=(!v.interior&&qwb97.i)?qwb97.gx:qwb97.x,ty=(!v.interior&&qwb97.i)?qwb97.gy:qwb97.y;
   show=eligible&&qmProject(&v,tx,ty,&x,&y);
  }
  qwbMap97(side?2:0,b?b->local:0,show,x,y);
 }
 float x=0,y=0;QMGlobal bounds;void*image=qmGlobalImage,*parent=qmGlobalWidget;
 int w=image?BtwUiWidth(image):0,h=image?BtwUiHeight(image):0;
 int show=parent&&BtwUiVisible(parent)&&qmObject&&qwb97.a&&qmBounds(w,h,&bounds)
  &&qmProjectGlobal((float)qwb97.gx,(float)qwb97.gy,bounds.minx,bounds.maxx,bounds.miny,bounds.maxy,w,h,&x,&y);
 qwbMap97(1,parent,show,x,y); /* no distance, journal or fog-of-war filter */
}
static void qwbHeadTick97(void*world,ULONGLONG now){
 if(!qnReady||!qnEnabled)return;
 if(qwbScan97&&now-qwbScan97<500)return;qwbScan97=now;
 if(!qwbABI97){if(!qiABI())return;qwbABI97=1;}
 QHPtr p={0};
 QI_CALL(0x271840,QHPtr*(*)(void*,QHPtr*,unsigned,unsigned))(world,&p,(unsigned)qwb97.rl|((unsigned)qwb97.rh<<16),(unsigned)qwb97.ml|((unsigned)qwb97.mh<<16));
 float pos[3];void*rd=0;
 if(!qhPosition(&p,pos,&rd))goto hide;
 void*cls=*(void**)((BYTE*)p.ref+8);void**vt=readable(cls,8)?*(void***)cls:0;
 if(vt!=(void**)(host+0x7bd2c0)&&vt!=(void**)(host+0x7bcd40))goto hide;
 if(((BYTE*)rd)[0x58]||((BYTE*)rd)[0x59]!=1||!*(int*)((BYTE*)rd+0x5c))goto hide;
 void*stats=((void*(*)(void*,const QHPtr*))vt[6])(cls,&p);
 if(!readable(stats,0x1a1)||QI_CALL(0x367dd0,BYTE(*)(void*))(stats))goto hide;
 void*parent=*(void**)rd;if(!qmIs(parent,".?AVPositionAttitudeTransform@SceneUtil@@"))goto hide;
 if(qwbHead97.node&&qwbHead97.parent==parent&&qwbHead97.ref==p.ref&&qwbHead97.cell==p.cell){if(!qnOrient(&qwbHead97,rd,0))goto hide;return;}
 if(qwbHead97.node)qnRelease(&qwbHead97);
 if(now<qwbRetry97)return;void*scene=qnSceneManager(world);if(!scene)return;
 unsigned height=qnHeight(parent,0);char path[100];_snprintf(path,sizeof(path),"meshes\\btwquest\\world_boss97_h%u.nif",height);
 QStr model=borrowed(path);void*node=0;if(!qnNativeLoad(scene,&node,&model)){qwbRetry97=now+5000;return;}
 QNSlot pending={parent,node,p.ref,p.cell,0,1,qnBillboard(node),height,{0,0,0}};
 if(!pending.billboard||!qnOrient(&pending,rd,1)){qnUnref(node);qwbRetry97=now+5000;return;}
 qnMask(node,2u);qnRef(parent);if(!qnAdd(parent,node)){qnUnref(parent);qnUnref(node);return;}
 qwbHead97=pending;return;
hide:if(qwbHead97.node)qnRelease(&qwbHead97);
}
static void qwbTickFrame97(void){
 if(!qmReady)return;ULONGLONG now=GetTickCount64();if(qwbTick97&&now-qwbTick97<200)return;qwbTick97=now;
 if(!logged()){qwbClear97();return;}
 if(!qwbRead97(now)||!qwb97.n){qwbHide97();return;}
 void*e=*(void**)(host+0x98a010),*world=qhWorld(e);
 if(world!=qwbWorld97){if(qwbHead97.node)qnRelease(&qwbHead97);qwbScan97=0;qwbWorld97=world;}
 if(!world){qwbHide97();return;}qwbMapsTick97(e);qwbHeadTick97(world,now);
}
#endif
