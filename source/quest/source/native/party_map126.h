#ifndef BTW_PARTY_MAP126_H
#define BTW_PARTY_MAP126_H
/* Share the pinned World Map projection, independently of quest filters. */
static QWBMap97 partyPins126[3];
static int pmGui129;static ULONGLONG pmRetry129;
static void pmReset126(QWBMap97*m){
 if(m->widget&&BtwUiLive(m->widget))qmDestroy(buGui(),m->widget);
 memset(m,0,sizeof(*m));m->x=m->y=INT_MAX;
}
static void pmDispose126(void){for(unsigned i=0;i<3;i++)pmReset126(partyPins126+i);pmGui129=0;pmRetry129=0;}
int BTWQuest_PartyLogged126(void){
 /* The PartyHUD caller verifies the same pinned executable before ticking.
  * Login status must not depend on Quest being enabled or activated. */
 if(!host)host=GetModuleHandleW(0);
 return host&&logged();
}
static int pmReady129(void){
 if(qmReady||pmGui129)return 1;
 ULONGLONG now=GetTickCount64();if(now<pmRetry129)return 0;
 pmRetry129=now+2000;
 unsigned oldStatus=qmStatus;pmGui129=qmResolveGui129();qmStatus=oldStatus;
 return pmGui129;
}
void BTWQuest_PartyMap126(const int rows[3][3]){
 if(rows&&!pmReady129())return;
 void*parent=0;QMGlobal b;int w=0,h=0;
 if(rows){
  void*e=*(void**)(host+0x98a010);qmBindWorldOnly129(e);
  if(qmObject&&qmGlobalWidget&&qmGlobalImage&&BtwUiVisible(qmGlobalWidget)){
   w=BtwUiWidth(qmGlobalImage);h=BtwUiHeight(qmGlobalImage);
   if(qmBounds(w,h,&b))parent=qmGlobalWidget;
  }
 }
 for(unsigned i=0;i<3;i++){
  QWBMap97*m=partyPins126+i;float x,y;
  if(parent&&m->parent&&m->parent!=parent)pmReset126(m);
  if(!parent||!rows[i][0]||!qmProjectGlobal((float)rows[i][1],(float)rows[i][2],b.minx,b.maxx,b.miny,b.maxy,w,h,&x,&y)){
   if(m->widget&&m->shown){if(BtwUiLive(m->widget))qmVisible(m->widget,0);else pmReset126(m);m->shown=0;}continue;
  }
  if(m->parent!=parent){pmReset126(m);m->parent=parent;}
  if(!m->widget){
   char name[40];_snprintf(name,sizeof(name),"BTWPartyMapPin126_%u",i);
   QStr type=borrowed("ImageBox"),skin=borrowed("ImageBox"),id=borrowed(name);
   m->widget=qmCreate(parent,&type,&skin,0,0,14,14,0,&id);if(!m->widget)continue;
   qmSet(m->widget,"ImageTexture","textures\\btwparty\\world_pin126.png");
   qmSet(m->widget,"NeedMouse","false");qmSet(m->widget,"NeedKey","false");qmSet(m->widget,"InheritsPick","false");qmDepth(m->widget,0);
  }
  /* Smaller marker for the last exterior position while indoors. */
  int size=rows[i][0]==2?9:14,left=(int)x-size/2,top=(int)y-size/2;
  BYTE visible=(BYTE)rows[i][0];
  if(m->x!=left||m->y!=top||m->shown!=visible){qmCoord(m->widget,left,top,size,size);m->x=left;m->y=top;}
  if(!m->shown)qmVisible(m->widget,1);m->shown=visible;
 }
}
#endif
