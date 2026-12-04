#ifndef BTW_PARTY_HEALTH_WIDGETS183_H
#define BTW_PARTY_HEALTH_WIDGETS183_H
#include "party_health183.h"
static void *party_crystal183(void *parent,const char *name,int y,int height){
 void *w=make(parent,"ImageBox","ImageBox",name,2,y+2,1,height-4);
 if(w){
  NativeString key=borrowed("ImageTexture"),val=borrowed(BTW_HEALTH_CRYSTAL183);
  property(w,&key,&val);
  widget_visible(w,0);
 }
 return w;
}
static void party_health_draw183(void *bar,void *crystal,int y,int width,int height,int hp,int base,int bonus,int cap,int fallback){
 if(!bar)return;
 if(base<=0){progress_range(bar,100);progress_pos(bar,(size_t)fallback);if(crystal)widget_visible(crystal,0);return;}
 BtwHealthBar183 fill=btw_health_bar183(hp,base,bonus,cap,width-4);
 progress_range(bar,10000);progress_pos(bar,(size_t)fill.position);
 if(!crystal)return;
 if(fill.width>0)set_coord(crystal,2+fill.start,y+2,fill.width,height-4);
 widget_visible(crystal,(unsigned char)(fill.width>0));
}
#endif
