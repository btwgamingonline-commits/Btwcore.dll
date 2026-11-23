#ifndef BTW_CLASSIC_INVENTORY133_H
#define BTW_CLASSIC_INVENTORY133_H
/* Repair inherited full-size window positions when the four native panels
 * first open together. The EXE owns visibility and tab selection. */
static void*classicManager133;
static int classicWidth133,classicHeight133;
static int classicOverlap133(Rect a,Rect b){
 int x=(a.x>b.x?a.x:b.x),y=(a.y>b.y?a.y:b.y);
 int ex=(a.x+a.w<b.x+b.w?a.x+a.w:b.x+b.w),ey=(a.y+a.h<b.y+b.h?a.y+a.h:b.y+b.h);
 return ex-x>32&&ey-y>32;
}
static void classicPresent133(void *wm){
 int w=view_width(gui_instance()),h=view_height(gui_instance());
 if(w<640||h<400||(wm==classicManager133&&w==classicWidth133&&h==classicHeight133))return;
 void*views[4];Rect bounds[4];int overlap=0;
 for(int i=0;i<4;i++){
  views[i]=window(wm,i);
  if(!widget_alive(views[i]))return;
  const Rect *r=get_coord((char*)views[i]+8);if(!r)return;bounds[i]=*r;
  if(r->w<80||r->h<80||r->w>w*2||r->h>h*2||r->x< -w||r->y< -h||r->x>w||r->y>h)overlap=1;
 }
 for(int i=0;i<4;i++)for(int j=0;j<i;j++)if(classicOverlap133(bounds[i],bounds[j]))overlap=1;
 if(overlap){
  /* Inventory lower left, map upper right, magic lower right, stats upper left.
   * Only repair an overlapping layout once per viewport; preserve user drags. */
  const int x=w/2,y=(h+44)/2;
  Rect r[4]={{8,y+4,x-12,h-y-12},{x+4,44,w-x-12,y-48},{x+4,y+4,w-x-12,h-y-12},{8,44,x-12,y-48}};
  for(int i=0;i<4;i++)rect_set(views[i],r[i]);
 }
 classicManager133=wm;classicWidth133=w;classicHeight133=h;
}
#endif
