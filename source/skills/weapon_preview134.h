#include "best_attack_policy82.h"
int BTWSkills_BestAttackLevel82(void);
int BTWSkills_IsGUIThread212(void);
/* On-demand read only. Nothing is allocated or retained across a hover. */
static int preview_weapon_item134(void*inv,int slot,PtrABI*w,short*t,const unsigned char**data){
    if(!slot_ptr(inv,slot,w)||!weapon_info(w,t,0))return 0;
    *data=*(const unsigned char**)((char*)ptr_live(w)+0x230);
    return 1;
}
static float preview_max134(const unsigned char*d){
    unsigned r=d[23]>d[25]?d[23]:d[25];return d[27]>r?d[27]:r;
}
static float preview_normalized134(const PtrABI*w){
    void *cls=*(void**)((char*)ptr_live(w)+8);void**vt=*(void***)cls;
    /* Weapon::hasItemHealth reads type from the Ptr argument (RDX).
       Omitting it made trap/smith tooltips dereference an unrelated address. */
    if(!((unsigned char(*)(void*,const PtrABI*))(vt[0x58/8]))(cls,w))return 1.f;
    float f=((float(*)(void*,const PtrABI*))(vt[0x68/8]))(cls,w);
    return f>=0.f&&f<=1.f?f:1.f;
}
static int combat_attribute215(const PtrABI*a,int index,float*out){
    if(!a||!readable(a->mRef,16))return 0;
    static const unsigned char pro[]={0x48,0x83,0xec,0x48,0x83,0xfa,0x07};
    static const unsigned char mod[]={0xf3,0x0f,0x10,0x01,0x0f,0x57,0xc9};
    if(!readable(gHost+0x3677f0u,sizeof(pro))||memcmp(gHost+0x3677f0u,pro,sizeof(pro))||
       !readable(gHost+0x366b20u,sizeof(mod))||memcmp(gHost+0x366b20u,mod,sizeof(mod)))return 0;
    void* cls=*(void**)((char*)a->mRef+8);if(!readable(cls,8))return 0;
    void**vt=*(void***)cls;if(!readable(vt,0x38)||!readable(vt[6],1))return 0;
    void *stats=((void*(*)(void*,const PtrABI*))vt[6])(cls,a);if(!readable(stats,16))return 0;
    void *attr=((void*(*)(void*,int))(gHost+0x3677f0u))(stats,index);
    if(!readable(attr,12))return 0;
    *out=((float(*)(void*))(gHost+0x366b20u))(attr);
    return *out>=0.f&&*out<100000.f;
}
/* The caller is the GUI/game thread, with the exact gameplay build installed. */
int BTWCombat_PreviewSkill166(const void*actor,int skill,int needEmptyRight,float*out){
    static const unsigned char sig[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x01,0x41,0x8b,0xd8,0xff,0x50,0x50};
    if(!gInstalled||!gHost||(!BTWSkills_IsGUIThread212()&&gGameplayThread!=GetCurrentThreadId())||
       !readable(actor,sizeof(PtrABI))||skill<0||skill>=27||
       !readable(gHost+0x33c200u,sizeof(sig))||memcmp(gHost+0x33c200u,sig,sizeof(sig)))return 0;
    const PtrABI*a=actor;if(!readable(a->mRef,16))return 0;
    void*cls=*(void**)((char*)a->mRef+8);
    if(!readable(cls,8)||*(void**)cls!=gHost+0x7bd2c0u)return 0;
    if(needEmptyRight){
        void*inv=actor_inventory(a);PtrABI right={0};
        if(!inv||slot_ptr(inv,SLOT_RIGHT,&right))return 0;
    }
    *out=((float(*)(void*,const PtrABI*,int))(gHost+0x33c200u))(cls,a,skill);
    return *out>=0.f&&*out<1.e7f;
}
/* 0 melee; 1 missile; 2 smith; 3 trap; 4 current player equipment;
   5 current summon equipment; 6 prospective heavy pair; 7 prospective thrown
   pair; 8 prospective light pair. */
int BTWCombat_PreviewWeaponHands166(const void*actor,int mode,float out[2],short types[2]){
    out[0]=out[1]=-1.f;
    if(types)types[0]=types[1]=-1;
    static const unsigned char adj[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57};
    int useStrength=mode==2||mode==3;
    if(!gInstalled||!gHost||!readable(actor,sizeof(PtrABI)))return 0;
    if(!BTWSkills_IsGUIThread212()&&gGameplayThread!=GetCurrentThreadId())return 0;
    if(!useStrength&&(!readable(gHost+0x3988f0u,sizeof(adj))||
       memcmp(gHost+0x3988f0u,adj,sizeof(adj))))return 0;
    const PtrABI*a=actor;void*inv=actor_inventory(a);if(!inv)return 0;
    float strength=0.f;if(useStrength&&!combat_attribute215(a,0,&strength))return 0;
    int rightKind=BTW_ITEM_EMPTY;
    for(int hand=0;hand<2;hand++){
        PtrABI w={0},ammo={0};const unsigned char*d=0,*ad=0;short t=-1,at=-1;
        if(!preview_weapon_item134(inv,hand?SLOT_LEFT:SLOT_RIGHT,&w,&t,&d))continue;
        int kind=combat_item_kind(&w,0);
        if(!hand)rightKind=kind;
        if(t<0||t>11||(mode==1&&t<9)||((mode==0||mode==2||mode==6)&&t>8)||(mode==8&&kind!=BTW_ITEM_ONEHAND)||
           (mode==3&&(t==9||t==10))||(mode==7&&t!=11))continue;
        if(hand){
            int thrown=kind==BTW_ITEM_THROWN;
            if(!(thrown?eligible_thrown_ptr(&w):eligible_offhand_ptr(&w)))continue;
            int modePair=mode==8?1:mode==6?2:mode==5?0:spellforge_weapon_unlock();
            int canThrow=mode==7||((thrown||rightKind==BTW_ITEM_THROWN)&&spellforge_thrown_unlock());
            if(mode!=5&&!btw_pair_weapon_allowed(modePair,canThrow,rightKind,kind))continue;
        }
        float raw=preview_max134(d);
        if(mode==2||mode==3){
            raw=t==11?2.f*raw:raw*preview_normalized134(&w);
            raw*=.5f+.01f*strength;
        }else{
            if(t<=8&&mode!=5&&btw_best_unlocked82(BTWSkills_BestAttackLevel82()))raw=d[23+2*btw_best_attack82(d+22)];
            if(t==11)raw=2.f*d[23];
            else if(t==9||t==10){
                if(!preview_weapon_item134(inv,SLOT_AMMO,&ammo,&at,&ad)||at!=(t==9?12:13))continue;
                raw=(float)d[23]+ad[23];
            }
            ((void(*)(float*,const PtrABI*,const PtrABI*))(gHost+0x3988f0u))(&raw,&w,a);
        }
        if(raw>=0.f&&raw<1.e7f){out[hand]=raw;if(types)types[hand]=t;}
    }
    if((mode==2||mode==3)&&out[0]<0.f)return 0;
    return out[0]>=0.f||out[1]>=0.f;
}
int BTWCombat_PreviewWeapon134(const void*actor,int mode,float out[2]){
    return BTWCombat_PreviewWeaponHands166(actor,mode,out,0);
}
