#ifndef BTW_PARTY_TARGETS126_H
#define BTW_PARTY_TARGETS126_H
#define PARTY_TARGET_MAX126 12
int BTWQuest_PartyLogged126(void);
void BTWQuest_PartyMap126(const int rows[3][3]);
typedef struct{int hp,max,bonus,capacity;char name[NAME_MAX_BYTES+1];}PartyTarget126;
static PartyTarget126 ptRows126[PARTY_TARGET_MAX126];
static void *ptRoot126,*ptSlots126[PARTY_TARGET_MAX126],*ptLabels126[PARTY_TARGET_MAX126],*ptBars126[PARTY_TARGET_MAX126],*ptCrystals183[PARTY_TARGET_MAX126];
static int ptRev126,ptCount126,ptRendered126,ptShown126,ptMapRev126,ptMap126[3][3];
static void ptClear126(void){
 if(widget_alive(ptRoot126)&&ptShown126)widget_visible(ptRoot126,0);
 ptCount126=ptRev126=ptRendered126=ptShown126=ptMapRev126=0;
 memset(ptMap126,0,sizeof(ptMap126));BTWQuest_PartyMap126(0);
}
static int ptKey126(const char*k,int slot,int*out){
 char id[32];_snprintf(id,sizeof(id),"btw_p_%s%d",k,slot);return global(id,out);
}
static int ptName126(int slot,char*out){
 char key[32];int n=0;_snprintf(key,sizeof(key),"btw_p_tn%dl",slot);
 if(!global(key,&n)||n<1||n>NAME_MAX_BYTES)return 0;
 for(int j=0;j<n;j+=3){
  int p=0;_snprintf(key,sizeof(key),"btw_p_tn%d_%d",slot,j/3+1);
  if(!global(key,&p)||p<0||p>16777215)return 0;
  for(int k=0;k<3&&j+k<n;k++){char c=(char)(p>>(8*k));if(!c)return 0;out[j+k]=(unsigned char)c<32?' ':c;}
 }out[n]=0;return 1;
}
static void ptReadMap126(void){
 int r=0;if(!global("btw_p_maprev",&r)||r<1)return;
 if(r==ptMapRev126)return;
 int next[3][3],end=0;
 for(int i=0;i<3;i++){
  if(!ptKey126("wm",i+1,&next[i][0])||!ptKey126("wx",i+1,&next[i][1])||!ptKey126("wy",i+1,&next[i][2]))return;
  if(next[i][0]<0||next[i][0]>2||next[i][1]<-8000000||next[i][1]>8000000||next[i][2]<-8000000||next[i][2]>8000000)return;
 }
 if(!global("btw_p_maprev",&end)||end!=r)return;
 memcpy(ptMap126,next,sizeof(next));ptMapRev126=r;
}
static void ptReadTargets126(void){
 int r=0,n=0,end=0;if(!global("btw_p_targetsrev",&r)||r<1)return;
 if(r==ptRev126)return;
 if(!global("btw_p_tcount",&n)||n<0||n>PARTY_TARGET_MAX126)return;
 PartyTarget126 rows[PARTY_TARGET_MAX126]={0};
 for(int i=0;i<n;i++){
  PartyTarget126*p=rows+i;
  if(!ptKey126("th",i+1,&p->hp)||!ptKey126("tm",i+1,&p->max)||!ptName126(i+1,p->name)||p->hp<1||p->max<1||p->hp>8000000||p->max>8000000)return;
  if(hpFx183&&(!ptKey126("tb",i+1,&p->bonus)||!ptKey126("tx",i+1,&p->capacity)||
     p->bonus<0||p->capacity<0||p->bonus>p->capacity||p->capacity>7999999))return;
 }
 if(!global("btw_p_targetsrev",&end)||end!=r)return;
 memcpy(ptRows126,rows,sizeof(rows));ptRev126=r;ptCount126=n;
}
static int ptBuild126(void){
 NativeString type=borrowed("Widget"),skin=borrowed(""),layer=borrowed("HUD"),id=borrowed("BTWPartyTargets126");
 ptRoot126=create_root(gui_instance(),&type,&skin,0,0,225,PARTY_TARGET_MAX126*31,0,&layer,&id);
 if(!ptRoot126)return 0;set_no_input(ptRoot126);widget_visible(ptRoot126,0);ptShown126=ptRendered126=0;
 for(int i=0;i<PARTY_TARGET_MAX126;i++){
  char n[36];_snprintf(n,sizeof(n),"BTWPartyTargetSlot%d",i);
  ptSlots126[i]=make(ptRoot126,"Widget","",n,0,i*31,225,30);
  if(!ptSlots126[i])continue;
  _snprintf(n,sizeof(n),"BTWPartyTargetLabel%d",i);
  ptLabels126[i]=make(ptSlots126[i],"TextBox","SandText",n,0,0,225,16);
  _snprintf(n,sizeof(n),"BTWPartyTargetHP%d",i);
  ptBars126[i]=make(ptSlots126[i],"ProgressBar","MW_EnergyBar_Red",n,0,18,225,10);
  _snprintf(n,sizeof(n),"BTWPartyTargetFortify%d",i);
  ptCrystals183[i]=party_crystal183(ptSlots126[i],n,18,10);
  if(ptLabels126[i])font_height(ptLabels126[i],12);
  if(ptBars126[i])progress_range(ptBars126[i],100);
  widget_visible(ptSlots126[i],0);
 }return 1;
}
static void ptTick126(int count){
 if(!count){if(ptMapRev126||ptShown126||ptRev126)ptClear126();return;}
 ptReadMap126();if(ptMapRev126)BTWQuest_PartyMap126(ptMap126);
 ptReadTargets126();
 if(!ptCount126){if(ptShown126&&widget_alive(ptRoot126))widget_visible(ptRoot126,0);ptShown126=0;return;}
 if(!widget_alive(ptRoot126)&&!ptBuild126())return;
 int x=view_width(gui_instance())-241,y=44;if(x<0)x=0;
 if(w_left(ptRoot126)!=x||w_top(ptRoot126)!=y)set_coord(ptRoot126,x,y,225,PARTY_TARGET_MAX126*31);
 if(ptRev126!=ptRendered126||!ptShown126){
  for(int i=0;i<PARTY_TARGET_MAX126;i++)if(ptSlots126[i]){
   widget_visible(ptSlots126[i],i<ptCount126);
   if(i<ptCount126){
    PartyTarget126*p=ptRows126+i;
    char text[116];_snprintf(text,sizeof(text),"%s  %d/%d",p->name,p->hp,p->max+p->capacity);
    caption(ptLabels126[i],text);
    party_health_draw183(ptBars126[i],ptCrystals183[i],18,225,10,p->hp,p->max,p->bonus,p->capacity,0);
   }
  }ptRendered126=ptRev126;
 }
 if(!ptShown126){widget_visible(ptRoot126,1);ptShown126=1;}
}
#endif
