/* TES3MP 0.8.1 map coordinates; pure functions, no GUI/network side effects. */
double cos(double);double sin(double);
typedef struct {float minx,miny,maxx,maxy,angle,segment;int curx,cury,distance,tile,interior;} QMView;
static int qmFinite(float x){return x==x&&x>-1.0e12f&&x<1.0e12f;}
static int qmCompare(int a,unsigned op,int b){switch(op){case 0:return a==b;case 1:return a!=b;case 2:return a>b;case 3:return a>=b;case 4:return a<b;case 5:return a<=b;default:return 0;}}
static int qmProject(const QMView*v,float x,float y,float*outx,float*outy){
 if(!qmFinite(x)||!qmFinite(y)||v->tile<1||v->tile>4096||v->distance<0||v->distance>16)return 0;
 float sx,sy;
 if(!v->interior){sx=x/8192.0f;sy=y/8192.0f;}
 else{
  if(!qmFinite(v->angle)||!qmFinite(v->minx)||!qmFinite(v->maxx)||!qmFinite(v->miny)||!qmFinite(v->maxy)
   ||v->maxx<=v->minx||v->maxy<=v->miny||v->segment!=8192.0f)return 0;
  float cx=(v->minx+v->maxx)*0.5f,cy=(v->miny+v->maxy)*0.5f;
  float c=(float)cos(v->angle),s=(float)sin(v->angle),dx=x-cx,dy=y-cy;
  sx=(c*dx-s*dy+cx-v->minx)/v->segment;sy=(s*dx+c*dy+cy-v->miny)/v->segment;
 }
 *outx=(sx+(float)(v->distance-v->curx))*v->tile;
 *outy=((float)(1+v->distance+v->cury)-sy)*v->tile;
 float span=(float)((v->distance*2+1)*v->tile);
 return qmFinite(*outx)&&qmFinite(*outy)&&*outx>=0&&*outy>=0&&*outx<span&&*outy<span;
}
static int qmProjectGlobal(float x,float y,int minx,int maxx,int miny,int maxy,int width,int height,float*px,float*py){
 if(!qmFinite(x)||!qmFinite(y)||minx>maxx||miny>maxy||width<=0||height<=0)return 0;
 *px=(x/8192.0f-minx)/(maxx-minx+1)*width;
 *py=(1.0f-(y/8192.0f-miny)/(maxy-miny+1))*height;
 return qmFinite(*px)&&qmFinite(*py)&&*px>=0&&*py>=0&&*px<width&&*py<height;
}

/* Active destinations outside the local tile canvas remain edge pointers.
 * World map projection has no range/fog-of-war test; only the image bounds. */
static int qmEdge93(float*x,float*y,float width,float height,float margin){
 if(!qmFinite(*x)||!qmFinite(*y)||width<=2*margin||height<=2*margin)return 0;
 float cx=width*.5f,cy=height*.5f,dx=*x-cx,dy=*y-cy,scale=1.f;
 if(dx>width*.5f-margin)scale=(width*.5f-margin)/dx;
 if(dx<margin-width*.5f)scale=(margin-width*.5f)/dx;
 float sy=1.f;if(dy>height*.5f-margin)sy=(height*.5f-margin)/dy;
 if(dy<margin-height*.5f)sy=(margin-height*.5f)/dy;
 if(sy<scale)scale=sy;*x=cx+dx*scale;*y=cy+dy*scale;return 1;
}
