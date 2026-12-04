#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../native/head_projection.h"
static QHCamera identity(void){QHCamera c={0};for(unsigned i=0;i<4;i++){c.view[i*5]=1.;c.projection[i*5]=1.;}return c;}
static QHCamera perspective(void){
 QHCamera c=identity();memset(c.projection,0,sizeof(c.projection));
 /* Perspective camera looks down -Z; near1, far101, 90-degree square FOV. */
 c.projection[0]=c.projection[5]=1.;c.projection[10]=-1.02;c.projection[11]=-1.;c.projection[14]=-2.02;return c;
}
int main(void){
 int x=-1,y=-1;QHCamera c=identity();float p[3]={0,0,0};
 assert(qhProject(&c,p,1920,1080,10,&x,&y)&&x==960&&y==540);
 p[0]=.5f;p[1]=.5f;assert(qhProject(&c,p,800,600,10,&x,&y)&&x==600&&y==150);
 c=perspective();p[0]=2;p[1]=2;p[2]=-10;
 assert(qhProject(&c,p,1000,1000,10,&x,&y)&&x==600&&y==400);
 /* Row-vector view translation must precede perspective division. */
 c.view[12]=-2.;c.view[13]=-2.;assert(qhProject(&c,p,1000,1000,10,&x,&y)&&x==500&&y==500);
 c=perspective();p[0]=p[1]=0;p[2]=10;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 p[2]=-.5f;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 p[2]=-102;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 p[2]=-10;p[0]=20;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 p[0]=9.9f;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 p[0]=0;p[1]=NAN;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 p[1]=0;c.view[0]=INFINITY;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 c=perspective();c.projection[5]=0;assert(!qhProject(&c,p,1000,1000,10,&x,&y));
 c=perspective();assert(!qhProject(&c,p,0,1080,10,&x,&y));
 assert(!qhProject(&c,p,800,600,500,&x,&y));
 assert(!qhProject(&c,p,800,600,10,0,&y));
 float a[3]={0,0,0},b[3]={3,4,0};assert(qhNear(a,b,5.)&&!qhNear(a,b,4.99));
 b[2]=INFINITY;assert(!qhNear(a,b,1.0e50));
 b[2]=0;assert(!qhNear(a,b,NAN)&&!qhNear(a,b,-1.));
 puts("PASS head markers: perspective/row-major projection, clipping, invalid data, distance");return 0;
}
