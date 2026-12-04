/* Included after the original catalog, fingerprint reader and command formatter. */
#include "btwcore142.h"
static int (*btw142_global)(const char*,int*);
static int (*btw142_send)(const char*);
static int btw142_key(const char *fmt,int a,int b,int *out){
 char key[48];_snprintf(key,sizeof(key),fmt,a,b);return btw142_global(key,out);
}
static int btw142_snapshot(Btw142State *out){
 Btw142State s={0};int protocol=0,ui=0;
 if(!out||!btw142_global("btw_sk_protocol",&protocol)||protocol!=6||
    !btw142_global("btw_sk_ui",&ui)||ui!=11||
    !btw142_global("btw_sk_nonce",&s.nonce)||!btw142_global("btw_sk_status",&s.status)||
    !btw142_global("btw_sk_revision",&s.revision)||!btw142_global("btw_sk_current",&s.current)||
    !btw142_global("btw_sk_points",&s.points)||s.current<0||s.current>BTW142_CLASSES||
    s.points<0||s.status<0||s.status>28)return 0;
 btw142_global("btw_sk_tradepay",&s.tradePay);
 btw142_global("btw_sk_signrev",&s.signRevision);
 for(int c=0;c<BTW142_CLASSES;++c){
  int lo,hi;
  if(!btw142_key("btw_sk_m%d",c+1,0,&s.mastery[c])||s.mastery[c]<0||s.mastery[c]>10||
     !btw142_key("btw_sk_a%d",c+1,0,&lo)||lo<0||lo>0xffffff||
     !btw142_key("btw_sk_ah%d",c+1,0,&hi)||hi<0||hi>127)return 0;
  s.active[c]=(uint32_t)lo|((uint32_t)hi<<24);
  for(int n=0;n<skillCounts[c];++n)
   if(!btw142_key("btw_sk_l%d_%d",c+1,n+1,&s.rank[c][n])||s.rank[c][n]<0||s.rank[c][n]>999)return 0;
  for(int i=0;i<5;++i)if(!btw142_key("btw_sk_mk%d_%d",c+1,i+1,&s.masteryCost[c][i]))return 0;
 }
 for(int i=0;i<5;++i)
  if(!btw142_key("btw_sk_r%d",i+1,0,&s.resources[i])||!btw142_key("btw_sk_pk%d",i+1,0,&s.pointCost[i])||
     !btw142_key("btw_sk_rr%d",i+1,0,&s.resetCost[i]))return 0;
 for(int n=0;n<BTW142_NODES;++n)for(int i=0;i<5;++i)
  if(!btw142_key("btw_sk_sk%d_%d",n+1,i+1,&s.skillCost[n][i]))return 0;
 for(int k=0;k<BTW142_COMMON;++k){
  if(!btw142_key("btw_sk_g%d",k+1,0,&s.common[k])||s.common[k]<0||s.common[k]>999)return 0;
  for(int i=0;i<5;++i)if(!btw142_key("btw_sk_gk%d_%d",k+1,i+1,&s.commonCost[k][i]))return 0;
 }
 int len=0;if(btw142_global("btw_sk_sdlen",&len)&&len>0&&len<181){
  for(int pos=0,i=1;pos<len;++i){
   int v=0;if(!btw142_key("btw_sk_sd%d",i,0,&v)||v<0||v>0xffffff){s.sign[0]=0;break;}
   for(int j=0;j<3&&pos<len;++j,++pos){s.sign[pos]=(char)(v&255);v>>=8;}
  }
 }
 *out=s;return 1;
}
static int btw142_node(int c,int n,Btw142Node *out){
 if(!out||c<1||c>BTW142_CLASSES||n<1||n>skillCounts[c-1]||
    skillHidden81[c-1][n-1]||skillDisabled[c-1][n-1])return 0;
 *out=(Btw142Node){skillNames[c-1][n-1],skillDescriptions[c-1][n-1],skillMaxLevels[c-1][n-1]};return 1;
}
static int btw142_request(int action,int nonce142,int c,int n){
 static const char *const actions[]={"sync","learn","activate","mastery","common","point","reset"};
 if(action<BTW142_SYNC||action>BTW142_RESET||nonce142<1||nonce142>8388607)return 0;
 Btw142Node node;
 if((action==BTW142_LEARN||action==BTW142_ACTIVATE)&&!btw142_node(c,n,&node))return 0;
 if((action==BTW142_MASTERY||action==BTW142_RESET)&&(c<1||c>BTW142_CLASSES))return 0;
 if(action==BTW142_COMMON_LEARN&&(c<1||c>BTW142_COMMON||c==3||c==4))return 0;
 char command[112];
 _snprintf(command,sizeof(command),"/btwskills %s %d %d %d",actions[action],nonce142,c,n);
 return btw142_send(command);
}
static void btw142_attach(Btw142Bridge *b){
 if(!b||b->size!=sizeof(*b)||b->abi!=BTW142_ABI||!b->global||!b->send)return;
 btw142_global=b->global;btw142_send=b->send;
 b->snapshot=btw142_snapshot;b->request=btw142_request;b->node=btw142_node;
}
