#ifndef BTW_POSE_FP_PAIR_H
#define BTW_POSE_FP_PAIR_H
/* RC67: display-only recovery for the live local combat FP arms. Native KF channels,
   timing, translations, scale and every attack sample remain authoritative.
   The stored pose is numerical, never an engine node/controller reference. */
extern double sin(double),acos(double);
typedef struct {
 unsigned active;
 ULONGLONG start;
 float from[4];
} PoseFPPairState;
static unsigned pose_fp_lower(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
static int pose_fp_text(const char*p,size_t n,const char*word){
 size_t i=0;for(;word[i];i++)if(i>=n||pose_fp_lower((unsigned char)p[i])!=(unsigned char)word[i])return 0;
 return i==n;
}
static unsigned pose_fp_pair_classify(void*node){
 const unsigned char*s=(const unsigned char*)node+0x18;
 size_t n=*(const size_t*)(s+16),cap=*(const size_t*)(s+24);
 if(n<12||n>31||cap<n)return 1;
 const char*p=cap>15?*(const char*const*)s:(const char*)s;
 if(!readable(p,n+1)||p[n])return 1;
 const char prefix[]="bip01 ";for(unsigned i=0;i<6;i++)if(pose_fp_lower((unsigned char)p[i])!=(unsigned char)prefix[i])return 1;
 unsigned side=pose_fp_lower((unsigned char)p[6]);if((side!='l'&&side!='r')||p[7]!=' ')return 1;
 p+=8;n-=8;
 if(pose_fp_text(p,n,"clavicle")||pose_fp_text(p,n,"upperarm")||pose_fp_text(p,n,"forearm")||pose_fp_text(p,n,"hand"))return side=='l'?2u:3u;
 /* The shipped 55-bone FP rig has Finger0..4, each with segment 1/2.
    Accept exactly those names, never prefix matches, nubs or arbitrary digits. */
 if(n==7||n==8){
  const char word[]="finger";for(unsigned i=0;i<6;i++)if(pose_fp_lower((unsigned char)p[i])!=(unsigned char)word[i])return 1;
  if(p[6]>='0'&&p[6]<='4'&&(n==7||p[7]=='1'||p[7]=='2'))return side=='l'?2u:3u;
 }
 return 1;
}
static void pose_fp_pair_slerp(float*out,const float*from,const float*to,double k){
 double a[4],b[4],na=0,nb=0,dot=0;
 for(unsigned i=0;i<4;i++){a[i]=from[i];b[i]=to[i];na+=a[i]*a[i];nb+=b[i]*b[i];}
 na=__builtin_sqrt(na);nb=__builtin_sqrt(nb);
 for(unsigned i=0;i<4;i++){a[i]/=na;b[i]/=nb;dot+=a[i]*b[i];}
 if(dot<0){dot=-dot;for(unsigned i=0;i<4;i++)b[i]=-b[i];}
 if(dot>1)dot=1;
 double wa=1-k,wb=k;
 if(dot<.9995){double theta=acos(dot),denom=sin(theta);wa=sin((1-k)*theta)/denom;wb=sin(k*theta)/denom;}
 for(unsigned i=0;i<4;i++)out[i]=(float)(a[i]*wa+b[i]*wb);
}
static void pose_fp_pair_rotation(const float*q,const double*target,double*out){
 double x=q[0],y=q[1],z=q[2],w=q[3],k=2/(x*x+y*y+z*z+w*w);
 double a[9]={1-k*(y*y+z*z),k*(x*y-z*w),k*(x*z+y*w),k*(x*y+z*w),1-k*(x*x+z*z),k*(y*z-x*w),k*(x*z-y*w),k*(y*z+x*w),1-k*(x*x+y*y)};
 memcpy(out,target,16*sizeof(double));
 for(unsigned row=0;row<3;row++){
  double scale=__builtin_sqrt(target[row*4]*target[row*4]+target[row*4+1]*target[row*4+1]+target[row*4+2]*target[row*4+2]);
  for(unsigned col=0;col<3;col++)out[row*4+col]=a[col*3+row]*scale;
 }
}
static int pose_fp_pair_step(PoseFPPairState*s,const double*displayed,const double*target,
 ULONGLONG now,int reset,int changed,unsigned attacking,double*out){
 /* Attack start, contact, follow-through and repeated native phase/time-owner
    changes are exact passthrough; they neither decode nor reshape the swing. */
 if(reset||attacking){s->active=0;return 0;}
 if(changed){
  BTWBlendPose from;if(!pose_decode(displayed,&from)){s->active=0;return 0;}
  memcpy(s->from,from.rotation,sizeof(s->from));s->start=now;s->active=1;
 }
 if(!s->active)return 0;
 if(now<s->start||now-s->start>=90){s->active=0;return 0;}
 BTWBlendPose to;if(!pose_decode(target,&to)){s->active=0;return 0;}
 double t=(double)(now-s->start)/90.;
 /* Quintic minimum-jerk endpoint easing. Target is sampled live every frame,
    so recovery rejoins any gait phase rather than pausing/rewinding its clock. */
 double k=t*t*t*(10+t*(-15+6*t));float rotation[4];
 pose_fp_pair_slerp(rotation,s->from,to.rotation,k);
 pose_fp_pair_rotation(rotation,target,out);return 1;
}
#endif
