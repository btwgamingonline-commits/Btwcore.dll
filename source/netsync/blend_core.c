/* AI NAV RC9: portable MWSE Animation Blending adaptation, compiled INTO BTWNetSync.dll.
   Inspired by Greatness7/Max Yari, uploaded 2.1 easing/rules/TransitionSection.
   This file NEVER touches skeleton memory, hooks Animation::play, or edits game time.
   The engine adapter supplies already sampled POD poses through BTWBlendBridge.h.
   RC10 pose_runtime.h now calls this API from the existing BTW EXE setMatrix site. */
#define BTW_BLEND_BUILD
#include "BTWBlendBridge.h"
_Static_assert(sizeof(BTWBlendPose)==32,"Pose ABI size");
_Static_assert(sizeof(BTWBlendState)==72,"State ABI size");
extern double sin(double),cos(double),acos(double),exp(double);
static int ab_finite(float v){return v==v&&v>-10000000.f&&v<10000000.f;}
static float ab_clamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static int ab_pose(const BTWBlendPose*p,unsigned mask){
 if(!p)return 0;
 if(mask&1u)for(int i=0;i<3;i++)if(!ab_finite(p->position[i]))return 0;
 if(mask&2u){float norm=0;for(int i=0;i<4;i++){if(!ab_finite(p->rotation[i]))return 0;norm+=p->rotation[i]*p->rotation[i];}if(norm<1e-12f)return 0;}
 if((mask&4u)&&(!ab_finite(p->scale)||p->scale<=0.f))return 0;
 return 1;
}
static void ab_normalize(float*q){float n=__builtin_sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);for(int i=0;i<4;i++)q[i]/=n;}
static void ab_slerp(float out[4],const float from[4],const float to[4],float k){
 float a[4],b[4];for(int i=0;i<4;i++){a[i]=from[i];b[i]=to[i];}ab_normalize(a);ab_normalize(b);
 float dot=0;for(int i=0;i<4;i++)dot+=a[i]*b[i];
 if(dot<0){dot=-dot;for(int i=0;i<4;i++)b[i]=-b[i];}dot=ab_clamp(dot,0,1);
 float wa=1-k,wb=k;
 if(dot<.9995f){double theta=acos(dot),denom=sin(theta);wa=(float)(sin((1-k)*theta)/denom);wb=(float)(sin(k*theta)/denom);}
 for(int i=0;i<4;i++)out[i]=a[i]*wa+b[i]*wb;
 ab_normalize(out);
}
/* IDs follow easing_names in generate_blend_rules.py. Preserve spring overshoot;
   unlike the Lua's 3.14 approximation, endpoints are explicitly exact. */
static float ab_ease(unsigned id,float t){
 const double pi=3.14159265358979323846;if(t<=0)return 0;if(t>=1)return 1;
 float u=1-t,x=-2*t+2;
 switch(id){
 case 0:return t;case 1:return (float)sin(t*pi/2);case 2:return 1-(float)cos(t*pi/2);case 3:return (1-(float)cos(t*pi))*.5f;
 case 4:return 1-u*u*u;case 5:return t*t*t;case 6:return t<.5f?4*t*t*t:1-x*x*x/2;
 case 7:return 1-u*u*u*u;case 8:return t*t*t*t;case 9:return t<.5f?8*t*t*t*t:1-x*x*x*x/2;
 case 10:case 11:case 12:case 13:return 1-(float)(exp(-(double)(14-id)*t)*cos(4.71*t));
 default:return t;
 }
}
static unsigned ab_lower(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
static int ab_length(const char*s){if(!s)return -1;for(int i=0;i<128;i++)if(!s[i])return i;return -1;}
static int ab_match(const char*name,const char*pattern){
 int n=ab_length(name),p=ab_length(pattern);if(n<0||p<0)return 0;
 int left=p&&pattern[0]=='*',right=p&&pattern[p-1]=='*';int a=left,b=p-right;
 if(b<a)return 1;
 int len=b-a;
 for(int i=0;i+len<=n;i++){
  if(!left&&i!=0)break;if(!right&&i+len!=n)continue;int j=0;
  while(j<len&&ab_lower((unsigned char)name[i+j])==ab_lower((unsigned char)pattern[a+j]))j++;
  if(j==len)return 1;
 }return 0;
}
typedef struct {const char*from,*to;BTWBlendRule rule;} ABRule;
#include "blend_rules_generated.h"
BTW_BLEND_EXPORT unsigned BTWNetSync_GetPoseBridgeABI(void){return BTW_BLEND_ABI;}
BTW_BLEND_EXPORT int BTWNetSync_SelectBlendRule(const char*from,const char*to,BTWBlendRule*out){
 if(!out||ab_length(from)<0||ab_length(to)<0)return 0;
 int found=0;BTWBlendRule result={0,0};
 for(unsigned i=0;i<sizeof(ab_rules)/sizeof(ab_rules[0]);i++)if(ab_match(from,ab_rules[i].from)&&ab_match(to,ab_rules[i].to)){result=ab_rules[i].rule;found=1;}
 if(found)*out=result;return found;
}
BTW_BLEND_EXPORT int BTWNetSync_BlendPose(BTWBlendState*s,const BTWBlendPose*displayed,
 const BTWBlendPose*target,double now,unsigned transition,unsigned channels,unsigned flags,
 const BTWBlendRule*rule,BTWBlendPose*out){
 if(!s||s->size!=sizeof(*s)||!out||!rule||channels>7u||!ab_pose(displayed,channels)||!ab_pose(target,channels)||
    now!=now||now<0||now>1e12||!ab_finite(rule->duration)||rule->duration<0||rule->duration>2||rule->easing>13)return 0;
 BTWBlendPose result=*target;
 int reset=!s->initialized||(flags&BTW_BLEND_RESET)||now<s->lastTime||now-s->lastTime>.5;
 if(reset){s->active=0;s->initialized=1;s->transition=transition;}
 else if(transition!=s->transition){s->from=*displayed;s->startTime=now;s->rule=*rule;s->active=rule->duration>0;s->transition=transition;}
 s->lastTime=now;
 if(s->active){
  float t=s->rule.duration>0?(float)((now-s->startTime)/s->rule.duration):1;
  if(t>=1)s->active=0;
  else {float k=ab_ease(s->rule.easing,t);
   if(channels&1u)for(int i=0;i<3;i++)result.position[i]=s->from.position[i]+(target->position[i]-s->from.position[i])*k;
   if(channels&2u)ab_slerp(result.rotation,s->from.rotation,target->rotation,k);
   if(channels&4u)result.scale=ab_clamp(s->from.scale+(target->scale-s->from.scale)*k,.00001f,9999999.f);
  }
 }
 if(channels&2u)ab_normalize(result.rotation);
 *out=result;return 1;
}
