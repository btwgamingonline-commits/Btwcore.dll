#ifndef BTW_UI_LOGIC_H
#define BTW_UI_LOGIC_H
/* Pure input semantics, shared with tests. Coordinates are GUI pixels. */
typedef struct {int x,y,w,h;} Rect;
/* Spellforge: a complete class on two concentric rings when needed.
 * This is presentation only: visual indices always map to original skill IDs. */
typedef struct {Rect classes,tree,details,common,mastery;int gridH;} BtwSkillsLayout110;
static BtwSkillsLayout110 btw_skills_layout110(int w,int h){
 BtwSkillsLayout110 u;int iw=w-8,ih=h-8,cw=w<760?96:138,dw=w<760?182:274;
 u.classes=(Rect){10,54,cw,ih-66};u.details=(Rect){iw-dw-10,54,dw,ih-66};
 int tx=u.classes.x+cw+10,tw=u.details.x-tx-10,commonH=h<480?66:80;
 u.common=(Rect){tx,ih-commonH-12,tw,commonH};u.tree=(Rect){tx,54,tw,u.common.y-64};
 u.gridH=u.tree.h;
 /* Mastery uses the 163 breakpoints, independent of the new details pane. */
 int oldTreeW=tw+dw-(w<760?160:244),oldTreeH=u.gridH-34;
 int extent=oldTreeW<oldTreeH?oldTreeW:oldTreeH;
 int ms=extent<215?52:extent<300?74:100;
 u.mastery=(Rect){tx+(tw-ms)/2,u.tree.y+(u.gridH-ms)/2,ms,ms};
 return u;
}
/* Small deterministic trig helper: no new CRT/system import for UI geometry. */
static double btw_ui_sin119(double x){
 const double pi=3.14159265358979323846,tau=6.28318530717958647692;
 while(x>pi)x-=tau;while(x< -pi)x+=tau;
 double z=x*x;return x*(1+z*(-1.0/6+z*(1.0/120+z*(-1.0/5040+z*(1.0/362880+z*(-1.0/39916800+z/6227020800.0))))));
}
static int btw_skills_overlap164(Rect a,Rect b,int gap){
 return a.x<b.x+b.w+gap&&b.x<a.x+a.w+gap&&a.y<b.y+b.h+gap&&b.y<a.y+a.h+gap;
}
static Rect btw_skill_circle164(int cx,int cy,double radius,int size,int i,int n,double phase){
 double angle=6.28318530717958647692*(i+phase)/n;
 double x=btw_ui_sin119(angle)*radius,y=-btw_ui_sin119(angle+1.57079632679489661923)*radius;
 return(Rect){cx+(int)(x+(x<0?-.5:.5))-size/2,cy+(int)(y+(y<0?-.5:.5))-size/2,size,size};
}
/* Find the largest compact size that keeps each icon AND its rank clickable.
 * Small trees use one ring; dense trees split the nodes evenly by arc length. */
static int btw_skills_reference164(BtwSkillsLayout110 u,int count,Rect *cells){
 if(count<=0||count>31)return 0;
 int extent=u.tree.w<u.gridH?u.tree.w:u.gridH;
 int reference=extent/5;if(reference>88)reference=88;
 u.mastery=(Rect){u.tree.x+(u.tree.w-reference)/2,u.tree.y+(u.gridH-reference)/2,reference,reference};
 int cx=u.mastery.x+u.mastery.w/2,cy=u.mastery.y+u.mastery.h/2;
 int max=extent/7+7;if(max>46)max=46;
 for(int size=max;size>=16;size--){
  double outer=(extent-size)*.5-4;
  int preferred=count>12?(count*2+2)/5:0;
  for(int split=-2;split<=2;split++){
   int inner=preferred?preferred+split:0;
   if(!preferred&&split)continue;
   double radius=outer*.59;
   int i=0;
   for(;i<count;i++){
    Rect r=i<inner?btw_skill_circle164(cx,cy,radius,size,i,inner,0):
        btw_skill_circle164(cx,cy,outer,size,i-inner,count-inner,inner?.5:0);
    if(btw_skills_overlap164(r,u.mastery,2))break;
    int j=0;for(;j<i;j++)if(btw_skills_overlap164(r,cells[j],2))break;
    if(j!=i)break;
    cells[i]=r;
   }
   if(i==count)return count;
  }
 }
 return 0;
}
/* Reserve a separate numeric band below every icon, inside its hit target. */
static int btw_skill_rank_h135(Rect r){return r.h>=31?14:r.h>=22?12:10;}
static Rect btw_skill_icon110(Rect r){
 int size=r.h-btw_skill_rank_h135(r);if(size>r.w-2)size=r.w-2;if(size>64)size=64;if(size<6)size=6;
 return(Rect){r.x+(r.w-size)/2,r.y,size,size};
}
static Rect btw_skill_badge110(Rect r){
 int h=btw_skill_rank_h135(r),w=r.w<22?r.w:22;
 return(Rect){r.x+r.w-w,r.y+r.h-h,w,h};
}
/* Skill tiles use their visible width; no horizontal padding in the orbit.
 * The extra ring width comes from the wider middle pane at most resolutions. */
static Rect btw_orbit165(int cx,int cy,double rx,double ry,int tileW,int tileH,int i,int count,double phase){
 double a=6.28318530717958647692*(i+phase)/count;
 double x=btw_ui_sin119(a)*rx,y=-btw_ui_sin119(a+1.57079632679489661923)*ry;
 return(Rect){cx+(int)(x+(x<0?-.5:.5))-tileW/2,cy+(int)(y+(y<0?-.5:.5))-tileH/2,tileW,tileH};
}
static int btw_skills_fit_ring(BtwSkillsLayout110 u,int count,int size,Rect *cells){
 int cx=u.mastery.x+u.mastery.w/2,cy=u.mastery.y+u.mastery.h/2;
  int cellW=size+2,cellH=size+12;
  double ry=(u.gridH-cellH)*.5-4,rx=(u.tree.w-cellW)*.5-4;
  if(ry<=0||rx<=0)return 0;
  if(rx>ry*1.75)rx=ry*1.75;
  for(int k=0;k<13;k++){
   int offset=k%2?(k+1)/2:-k/2;
   int inner=count>12?(count*2+2)/5+offset:0;
   if(count<=12&&k)break;
   if(inner<0||inner>=count)continue;
   for(int radius=0;radius<12;radius++){
    double ratio=.44+.04*radius;
    if(!inner&&radius)break;
    for(int phase=0;phase<4;phase++){
     int i=0;
     for(;i<count;i++){
      Rect r=i<inner?btw_orbit165(cx,cy,rx*ratio,ry*ratio,cellW,cellH,i,inner,.5*(phase&1)):
                     btw_orbit165(cx,cy,rx,ry,cellW,cellH,i-inner,count-inner,.5*(phase>>1));
      if(btw_skills_overlap164(r,u.mastery,2))break;
      int j=0;for(;j<i;j++)if(btw_skills_overlap164(r,cells[j],1))break;
      if(j!=i)break;
      cells[i]=r;
     }
     if(i==count)return count;
    }
   }
  }
 return 0;
}
static int btw_skills_rings164(BtwSkillsLayout110 u,int count,Rect *cells){
 if(btw_skills_reference164(u,count,cells)!=count)return 0;
 int oldImage=btw_skill_icon110(cells[0]).w-4;
 int wanted=(oldImage*6+2)/5+4;
 for(int size=wanted;size>=10;size--)if(btw_skills_fit_ring(u,count,size,cells)==count)return count;
 return 0;
}
static Rect btw_orbit_icon165(Rect r){return(Rect){r.x+1,r.y,r.w-2,r.w-2};}
static Rect btw_orbit_badge165(Rect r){
 int w=r.w<22?r.w:22;
 return(Rect){r.x+r.w-w,r.y+r.h-12,w,12};
}
static int btw_common_art165(Rect panel){
 int size=panel.h-27;
 if(size>48)size=48;
 if(size>panel.w/8-3)size=panel.w/8-3;
 return btw_skill_icon110((Rect){0,0,size,size}).w-6;
}
/* Scale the skill tile from 165 and enlarge the common icons even in
 * branches where their previous layout used the larger visual size. */
static int btw_skills_layout166(BtwSkillsLayout110 *out,int count,Rect *classCells,Rect commonCells[8]){
 BtwSkillsLayout110 base=*out;
 if(btw_skills_rings164(base,count,classCells)!=count)return 0;
 int oldArt=btw_orbit_icon165(classCells[0]).w-4;
 int wanted=(oldArt*115+50)/100+4;
 int commonMin=btw_common_art165(base.common)+5;
 if(wanted<commonMin)wanted=commonMin;
 int mastery=base.mastery.w+(base.mastery.w-20+5)/10;
 for(int size=wanted;size>=10;size--){
  BtwSkillsLayout110 u=base;
  /* Give width to the grid before reducing the requested icon size. Both
   * text panels keep their original minimum widths from the compact UI. */
  int missing=8*(size+4)-u.common.w;
  if(missing>0){
   int details=u.details.w-182;
   if(details>missing)details=missing;
   u.details.x+=details;u.details.w-=details;
   missing-=details;
   int classes=u.classes.w-96;
   if(classes>missing)classes=missing;
   u.classes.w-=classes;
   u.common.x-=classes;u.tree.x-=classes;
   u.common.w+=details+classes;u.tree.w+=details+classes;
  }
  int columns=u.common.w/8>=size+4?8:4;
  int rows=8/columns,commonH=19+rows*(size+12)+(rows-1)*2+3;
  int shift=commonH-u.common.h;
  u.common.y-=shift;u.common.h=commonH;
  u.gridH-=shift;u.tree.h=u.gridH;
  u.mastery=(Rect){u.tree.x+(u.tree.w-mastery)/2,u.tree.y+(u.tree.h-mastery)/2,mastery,mastery};
  if(btw_skills_fit_ring(u,count,size,classCells)!=count)continue;
  for(int i=0;i<8;i++){
   int stride=u.common.w/columns;
   commonCells[i]=(Rect){u.common.x+(i%columns)*stride+(stride-size-2)/2,
                        u.common.y+19+(i/columns)*(size+14),size+2,size+12};
  }
  *out=u;return count;
 }
 return 0;
}
static Rect btw_skills_rune166(Rect tree,Rect mastery,int i){
 int extent=tree.w<tree.h?tree.w:tree.h,size=extent<300?14:18;
 double radius=(mastery.w+size)*.7071067811865475+8;
 double outer=(extent-size)*.5-3;
 if(radius>outer)radius=outer;
 return btw_skill_circle164(mastery.x+mastery.w/2,mastery.y+mastery.h/2,radius,size,i,12,.5);
}
static int btw_hit(Rect r,int x,int y,int round) {
 if(r.w<=0||r.h<=0||x<r.x||y<r.y||x>=r.x+r.w||y>=r.y+r.h)return 0;
 if(!round)return 1;
 double dx=(2.0*(x-r.x)+1-r.w)/r.w,dy=(2.0*(y-r.y)+1-r.h)/r.h;
 return dx*dx+dy*dy<=1.0;
}
#endif
