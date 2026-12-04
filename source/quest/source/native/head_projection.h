#ifndef BTW_QUEST_HEAD_PROJECTION_H
#define BTW_QUEST_HEAD_PROJECTION_H
/* Owner-local units. Nominal heights still select the original NIF variants. */
#define QH_ACTOR_LOWER_165 10u
#define QH_OBJECT_LOWER_165 8u
#define QH_HEAD_FALLBACK 128u
#define QH_INTERIOR_EXTRA_215 28.f
#define QH_ITEM_FALLBACK 24.f
static float qhFallbackHeight(unsigned value){
 /* 224 was the shipped minimum. Existing configurations get the new default. */
 if(value==224u)value=QH_HEAD_FALLBACK;
 return (float)(value<64u?64u:value>256u?256u:value);
}
/* OSG matrices multiply ROW vectors. Kept independent of Win32/OSG ownership
 * so clipping, viewport scaling and invalid data can be checked on any host. */
typedef struct { double view[16],projection[16]; } QHCamera;
static int qhFinite(double n){return n==n&&n>-1.0e100&&n<1.0e100;}
static int qhVector(const float p[3]){
 return qhFinite(p[0])&&qhFinite(p[1])&&qhFinite(p[2])
  &&p[0]>-10000000.f&&p[0]<10000000.f
  &&p[1]>-10000000.f&&p[1]<10000000.f
  &&p[2]>-10000000.f&&p[2]<10000000.f;
}
static int qhCameraValid(const QHCamera*c){
 if(!c)return 0;
 for(unsigned i=0;i<16;i++)if(!qhFinite(c->view[i])||!qhFinite(c->projection[i]))return 0;
 /* A zero/uninitialized matrix must never turn into a screen-centre marker. */
 return c->projection[0]!=0.&&c->projection[5]!=0.;
}
static double qhDistance2(const float a[3],const float b[3]){
 double x=(double)a[0]-b[0],y=(double)a[1]-b[1],z=(double)a[2]-b[2];
 return x*x+y*y+z*z;
}
static int qhNear(const float a[3],const float b[3],double radius){
 return qhVector(a)&&qhVector(b)&&radius>0.&&qhFinite(radius)&&qhDistance2(a,b)<=radius*radius;
}
static int qhProject(const QHCamera*c,const float p[3],int width,int height,int margin,int*outX,int*outY){
 if(!outX||!outY||width<32||height<32||width>32768||height>32768
   ||margin<0||margin>16384||margin*2>=width||margin*2>=height||!qhVector(p)||!qhCameraValid(c))return 0;
 double world[4]={p[0],p[1],p[2],1.},eye[4]={0},clip[4]={0};
 for(unsigned j=0;j<4;j++)for(unsigned k=0;k<4;k++)eye[j]+=world[k]*c->view[k*4+j];
 for(unsigned j=0;j<4;j++)for(unsigned k=0;k<4;k++)clip[j]+=eye[k]*c->projection[k*4+j];
 for(unsigned i=0;i<4;i++)if(!qhFinite(clip[i]))return 0;
 double w=clip[3];
 if(w<=0.00001||clip[0]<-w||clip[0]>w||clip[1]<-w||clip[1]>w||clip[2]<-w||clip[2]>w)return 0;
 double x=(clip[0]/w+1.)*.5*(double)width,y=(1.-clip[1]/w)*.5*(double)height;
 if(x<margin||y<margin||x>width-margin||y>height-margin)return 0;
 *outX=(int)(x+.5);*outY=(int)(y+.5);return 1;
}
#endif
