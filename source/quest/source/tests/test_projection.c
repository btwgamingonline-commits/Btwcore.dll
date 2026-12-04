#include "../native/map_projection.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x)do{if(!(x)){printf("FAIL line %d\n",__LINE__);exit(1);}}while(0)
static int near(float a,float b){float d=a-b;return d<0.01f&&d> -0.01f;}
int main(void){
 float x,y;QMView v={0};v.tile=256;v.distance=2;
 CHECK(qmProject(&v,0,0,&x,&y)&&near(x,512)&&near(y,768));
 CHECK(qmProject(&v,-4096,-4096,&x,&y)&&near(x,384)&&near(y,896));
 CHECK(!qmProject(&v,1000000,1000000,&x,&y));
 v.interior=1;v.minx=v.miny=0;v.maxx=v.maxy=8192;v.segment=8192;
 CHECK(qmProject(&v,4096,4096,&x,&y)&&near(x,640)&&near(y,640));
 v.angle=1.57079632679f;
 CHECK(qmProject(&v,8192,4096,&x,&y)&&near(x,640)&&near(y,512));
 v.segment=0;CHECK(!qmProject(&v,0,0,&x,&y));
 CHECK(qmProjectGlobal(-8192,16384,-2,2,-3,3,90,126,&x,&y)&&near(x,18)&&near(y,36));
 CHECK(!qmProjectGlobal(1e10,1e10,-2,2,-3,3,90,126,&x,&y));
 CHECK(!qmCompare(0,6,0));
 puts("PASS map projection: negative exterior coordinates, rotated interiors, bounds and global image coordinates");return 0;
}
