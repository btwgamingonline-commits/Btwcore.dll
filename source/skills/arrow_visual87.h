#ifndef BTW_ARROW_VISUAL87_H
#define BTW_ARROW_VISUAL87_H
/* Coat the actual selected ammunition; preserve launch, physics and damage. */
int BTWSkills_ArrowProfile87(const void*,int*);
void BTWCombat_ArrowPrepare92(void*,void*,unsigned,const void*);
void BTWCombat_ArrowTime91(float);
static unsigned char *sf_arrow_native_launch87(void*mgr,const void*a,const void*p,const float*pos,const double*q,const void*w,float speed,float strength){
 unsigned char*before=sf_last_arrow_state(mgr);int previous=before?*(int*)(before+0x1c):-1;
 sfLaunchProjectileOriginal(mgr,a,p,pos,q,w,speed,strength);
 unsigned char*state=sf_last_arrow_state(mgr);
 if(!state||!sf_new_projectile_id182(previous,*(int*)(state+0x1c)))return 0;
 int levels[3];if(!BTWSkills_ArrowProfile87(a,levels))return state;
 unsigned kind=arrow_visual87(levels);if(!kind)return state;
 void*parent=*(void**)state;void*resources=readable((char*)mgr+8,8)?*(void**)((char*)mgr+8):0;
 void*scene=readable(resources,8)?*(void**)resources:0;
 if(parent&&scene)BTWCombat_ArrowPrepare92(scene,parent,kind,p);
 return state;
}
#endif
