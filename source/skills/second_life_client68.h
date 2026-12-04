#ifndef BTW_SECOND_LIFE_CLIENT68_H
#define BTW_SECOND_LIFE_CLIENT68_H
/* Arm ACK precedes resurrection across different RakNet ordering channels.
 * The one-shot percentage is applied before the native ACK/forced stats. */
int BetterCombat_GameplayReady68(void);
typedef struct{void*world,*actor;int token,epoch,percent;}SfSecondLifeArm68;
static SfSecondLifeArm68 sfLifeArm68,sfLifeConsumed68;
static ULONGLONG sfLifePollAt68;
static int sf_life_globals68(int*token,int*epoch,int*percent){
 int boot=0;return global("btw_ce68",&boot)&&boot>0&&boot<=8388607&&
  global("btw_sl68_epoch",epoch)&&*epoch==boot&&global("btw_sl68_token",token)&&*token>0&&*token<=8388607&&
  global("btw_sl68_percent",percent)&&*percent>=1&&*percent<=100;
}
void BTWSkills_SecondLifeFrame68(void){
 if(!host||!enabled||!BTWCore_IsReady()||!BetterCombat_GameplayReady68()||(uiThread&&uiThread!=GetCurrentThreadId()))return;
 ULONGLONG now=GetTickCount64();if(now>=sfLifePollAt68&&now-sfLifePollAt68<100u)return;sfLifePollAt68=now;
 void*w=current_world();SfPtr a={0};
 if(!w||!sf_world_player_ptr(&a)){memset(&sfLifeArm68,0,sizeof(sfLifeArm68));memset(&sfLifeConsumed68,0,sizeof(sfLifeConsumed68));return;}
 if(sfLifeConsumed68.world!=w||sfLifeConsumed68.actor!=a.mRef)memset(&sfLifeConsumed68,0,sizeof(sfLifeConsumed68));
 int t=0,e=0,p=0;if(!sf_life_globals68(&t,&e,&p)){memset(&sfLifeArm68,0,sizeof(sfLifeArm68));return;}
 if(sfLifeConsumed68.world==w&&sfLifeConsumed68.actor==a.mRef&&sfLifeConsumed68.token==t&&sfLifeConsumed68.epoch==e)return;
 if(sfLifeArm68.world==w&&sfLifeArm68.actor==a.mRef&&sfLifeArm68.token==t&&sfLifeArm68.epoch==e&&sfLifeArm68.percent==p)return;
 void*s=sf_n44_actor_stats(&a);if(!readable(s,0x230u)||!*((unsigned char*)s+0x1a0u))return;
 char cmd[96];_snprintf(cmd,sizeof(cmd),"/btwsecondlife68 %d %d",t,e);
 if(send_command(cmd))sfLifeArm68=(SfSecondLifeArm68){w,a.mRef,t,e,p};
}
int BTWSkills_ApplySecondLife68(const void*ptr,void*stats){
 if(!ptr||!host||!enabled||!BTWCore_IsReady()||!BetterCombat_GameplayReady68()||
    (uiThread&&uiThread!=GetCurrentThreadId())||!readable(ptr,sizeof(SfPtr))||!readable(stats,0x74u))return 0;
 const SfPtr*a=(const SfPtr*)ptr;SfPtr local={0};void*w=current_world();
 if(!sf_world_player_ptr(&local)||a->mRef!=local.mRef||a->mCell!=local.mCell||a->mContainerStore||
    sf_n44_actor_stats(a)!=stats||sfLifeArm68.world!=w||sfLifeArm68.actor!=a->mRef)return 0;
 int t=0,e=0,p=0;if(!sf_life_globals68(&t,&e,&p)||sfLifeArm68.token!=t||sfLifeArm68.epoch!=e||sfLifeArm68.percent!=p)return 0;
 float h[4];memcpy(h,(char*)stats+0x64u,sizeof(h));if(!(h[1]>0.f&&h[1]<1.e30f))return 0;
 h[3]=h[1]*(float)p*.01f;if(h[3]<1.f)h[3]=h[1]<1.f?h[1]:1.f;
 sfLifeConsumed68=sfLifeArm68;memset(&sfLifeArm68,0,sizeof(sfLifeArm68));
 CRIT68_NATIVE(void(*)(void*,int,const float*),0x368d20u)(stats,0,h);return 1;
}
#endif
