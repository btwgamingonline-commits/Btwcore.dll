#ifndef BTW_AUCTION_TIP_LAYOUT130_H
#define BTW_AUCTION_TIP_LAYOUT130_H

#define AG_TIP_PAD130 12
typedef struct {
 char text[512];
 int effect,currency,gap,white,h;
} AGTipLine130;

static AGSize126 agMeasure130(const char*text,int width){
 int columns=0;
 for(const BYTE*p=(const BYTE*)text;*p;p++){
  if(p[0]=='#'&&p[1]=='{'){const char*end=agFind128((const char*)p,'}');
   if(end){p=(const BYTE*)end;columns+=12;continue;}}
  if((*p&0xc0)!=0x80)columns++;
 }
 int limit=width/8;if(limit<1)limit=1;
 AGSize126 size={columns*8,16*((columns+limit-1)/limit)};
 if(agTipMeasure126&&agTextSize126){
  AGSize126 live={0};agCoord80(agTipMeasure126,0,0,width,4096);
  agText80(agTipMeasure126,text);agTextSize126(agTipMeasure126,&live);
  if(live.w>=0&&live.h>=10&&live.h<=4096)size=live;
 }
 if(size.h<16)size.h=16;
 return size;
}

static void agTipIcon130(unsigned i,const char*path,int size){
 void*w=agTipIcons130[i];if(!w)return;
 agCoord80(w,AG_TIP_PAD130,0,size,size);
 if(strcmp(agTipPaths130[i],path)){
  if(agTexture128){BtwUiString t=agBorrow80(path);agTexture128(w,&t);}
  else agProperty80(w,"ImageTexture",path);
  memcpy(agTipPaths130[i],path,strlen(path)+1);
 }
 agShow80(w,1);
}

static void agTipRow130(unsigned i,const AGTipLine130*line,int y,int width,int icon){
 void*w=agTipRows130[i];if(!w)return;
 if(agTipWhite130[i]!=line->white){
  const float white[4]={1,1,1,1},sand[4]={.82f,.77f,.62f,1};
  if(agColour128)agColour128(w,line->white?white:sand);
  agTipWhite130[i]=line->white;
 }
 int left=AG_TIP_PAD130;char path[80];
 if(line->effect>=0||line->currency>=0){
  if(line->effect>=0)_snprintf(path,sizeof(path),BA_EFFECT_ICON_FORMAT126,(unsigned)line->effect);
  else _snprintf(path,sizeof(path),"textures/btwauction/tooltip130/currency_%d.png",line->currency+1);
  agTipIcon130(i,path,icon);left+=icon+6;
 }else agShow80(agTipIcons130[i],0);
 agCoord80(agTipLines131[i],0,y,width,line->h);
 agCoord80(w,left,0,width-left-AG_TIP_PAD130,line->h);
 agText80(w,line->text);agShow80(w,1);agShow80(agTipLines131[i],1);
}

static unsigned agBuildTip130(const BAItem*it,int market,AGTipLine130*lines,unsigned*footer,unsigned*charge,unsigned*current){
 unsigned count=0;*charge=*current=0;
 char stats[sizeof(it->stats)];memcpy(stats,it->stats,sizeof(stats));stats[sizeof(stats)-1]=0;
 if(agCharge125&&agChargeText125)*charge=agChargeLine125(stats,current);
 BAEffect126 effects[BA_EFFECT_MAX126];unsigned ne=BTWAuctionPreview_Effects126(it,effects),e=0;
 int previousEffect=0;
 for(const char*p=it->stats;*p&&count<AG_TIP_ROWS130-8;){
  const char*end=p;while(*end&&*end!='\n'&&*end!='\r')end++;size_t n=(size_t)(end-p);
  unsigned offset=(unsigned)(p-it->stats);
  while(e<ne&&effects[e].offset<offset)e++;
  int effect=e<ne&&effects[e].offset==offset?(int)effects[e].id:-1;
  if(n>0&&n<sizeof(lines[0].text)&&!(*charge&&n>=13&&!memcmp(p,"#{sCharges}: ",13))){
   AGTipLine130*l=&lines[count++];memcpy(l->text,p,n);l->text[n]=0;l->effect=effect;l->currency=-1;
   l->gap=count==1?0:((effect>=0&&previousEffect)?5:3);l->white=0;
   previousEffect=effect>=0;
  }
  if(!*end)break;
  p=end+1;if(*end=='\r'&&*p=='\n')p++;
 }
 *footer=count;
 if(market){
  AGTipLine130*l=&lines[count++];memcpy(l->text,it->mode?"Минимальная ставка":"Цена",it->mode?sizeof("Минимальная ставка"):sizeof("Цена"));
  l->effect=l->currency=-1;l->gap=9;l->white=1;
  unsigned listed=0;
  for(unsigned i=0;i<5;i++){
   uint32_t cost=it->mode?(it->currency==i+1?it->minBid:0):it->costs116[i];
   if(!cost)continue;
   l=&lines[count++];_snprintf(l->text,sizeof(l->text),"%s: %u",agCurrencies80[i],cost);
   l->effect=-1;l->currency=(int)i;l->gap=2;l->white=1;listed++;
  }
  if(!listed&&it->currency>=1&&it->currency<=5){
   l=&lines[count++];_snprintf(l->text,sizeof(l->text),"%s: %u",agCurrencies80[it->currency-1],it->mode?it->minBid:it->price);
   l->effect=-1;l->currency=(int)it->currency-1;l->gap=2;l->white=1;
  }
 }
 if((market&&it->busy)||(!market&&it->blocked)){
  AGTipLine130*l=&lines[count++];const char*status=market?"Лот зарезервирован":"Предмет нельзя продать";
  memcpy(l->text,status,strlen(status)+1);l->effect=l->currency=-1;l->gap=5;l->white=0;
 }
 return count;
}

static int agTipChanged130(const BAItem*it,int hover,int maxw){
 if(agTooltipSet90&&hover==agTipHover126&&agTipViewport126==maxw
  &&!strcmp(it->name,agTipKey130.name)&&!strcmp(it->stats,agTipKey130.stats)
  &&!memcmp(it->costs116,agTipKey130.costs,sizeof(it->costs116))
  &&it->count==agTipKey130.amount&&it->mode==agTipKey130.mode
  &&it->currency==agTipKey130.currency&&it->price==agTipKey130.price
  &&it->minBid==agTipKey130.bid&&it->busy==agTipKey130.busy&&it->blocked==agTipKey130.blocked)return 0;
 memcpy(agTipKey130.name,it->name,sizeof(it->name));memcpy(agTipKey130.stats,it->stats,sizeof(it->stats));
 memcpy(agTipKey130.costs,it->costs116,sizeof(it->costs116));
 agTipKey130.amount=it->count;agTipKey130.mode=it->mode;agTipKey130.currency=it->currency;agTipKey130.price=it->price;
 agTipKey130.bid=it->minBid;agTipKey130.busy=it->busy;agTipKey130.blocked=it->blocked;
 agTipHover126=hover;agTipViewport126=maxw;agTooltipSet90=1;return 1;
}

static void agHover90(const BAFrame*f,int hover,const AGPoint80*m){
 if(!agTooltip90)return;
 (void)m;const BAItem*it=0;
 if(hover>=0&&hover<14&&(unsigned)hover<f->marketCount)it=f->market+hover;
 else if(hover>=14&&hover<28&&(unsigned)(hover-14)<f->inventoryCount)it=f->inventory+hover-14;
 if(!it||f->quoteToken||agReserving90||f->syncSeconds){agShow80(agTooltip90,0);return;}
 int edge=BtwUiLeft(agRoot80)-8,maxw=edge-6,maxh=agHeight80-12;
 if(maxw>agTipLane130)maxw=agTipLane130;
 if(maxw<76||maxh<90){agShow80(agTooltip90,0);return;}
 if(agTipChanged130(it,hover,maxw)){
  static AGTipLine130 lines[AG_TIP_ROWS130];unsigned footer,charge,current;
  unsigned count=agBuildTip130(it,hover<14,lines,&footer,&charge,&current);
  char title[320];_snprintf(title,sizeof(title),"%s · %u шт.",it->name,it->count);title[sizeof(title)-1]=0;
  int icon=agMeasure130("Ag",4096).h;if(icon>24)icon=24;
  int width=agMeasure130(title,4096).w+2*AG_TIP_PAD130;
  for(unsigned i=0;i<count;i++){
   int w=agMeasure130(lines[i].text,4096).w+2*AG_TIP_PAD130;
   if(lines[i].effect>=0||lines[i].currency>=0)w+=icon+6;
   if(w>width)width=w;
  }
  if(width<138)width=138;if(width>maxw)width=maxw;
  int titleh=agMeasure130(title,width-2*AG_TIP_PAD130).h;
  if(titleh>maxh/4)titleh=maxh/4;
  agCoord80(agTipTitle126,AG_TIP_PAD130,8,width-2*AG_TIP_PAD130,titleh);agText80(agTipTitle126,title);
  int y=8+titleh+8,remaining=maxh-8-(charge?icon+8:0),footH=0;
  for(unsigned i=0;i<count;i++){
   int inset=(lines[i].effect>=0||lines[i].currency>=0)?icon+6:0;
   lines[i].h=agMeasure130(lines[i].text,width-2*AG_TIP_PAD130-inset).h;
   if(lines[i].h<icon)lines[i].h=icon;
   if(i>=footer)footH+=lines[i].gap+lines[i].h;
  }
  /* On small viewports fit prices first and indicate clipped detail. */
  int limit=remaining-footH;unsigned row=0;
  for(unsigned i=0;i<footer;i++){
   int bottom=y+lines[i].gap+lines[i].h;
   if(bottom+(i+1<footer?icon:0)>limit){
    if(y+icon<=limit){AGTipLine130 ellipsis={"…",-1,-1,0,0,icon};agTipRow130(row++,&ellipsis,y,width,icon);y+=icon;}
    break;
   }
   y+=lines[i].gap;agTipRow130(row++,&lines[i],y,width,icon);y+=lines[i].h;
  }
  int haveCharge=agCharge125&&agChargeText125&&charge!=0&&y+icon+8+footH<=maxh-8;
  if(haveCharge){
   char value[96];_snprintf(value,sizeof(value),"#{sCharges}: %u / %u",current,charge);
   y+=5;agCoord80(agCharge125,AG_TIP_PAD130,y,width-2*AG_TIP_PAD130,icon);
   agCoord80(agChargeText125,AG_TIP_PAD130,y,width-2*AG_TIP_PAD130,icon);
   agChargeRange125(agCharge125,charge);agChargePos125(agCharge125,current);agText80(agChargeText125,value);y+=icon+3;
  }
  agShow80(agCharge125,haveCharge);agShow80(agChargeText125,haveCharge);
  for(unsigned i=footer;i<count;i++){
   int bottom=y+lines[i].gap+lines[i].h;
   if(bottom>maxh-8)break;
   y+=lines[i].gap;agTipRow130(row++,&lines[i],y,width,icon);y+=lines[i].h;
  }
  for(unsigned i=row;i<AG_TIP_ROWS130;i++){agShow80(agTipLines131[i],0);agShow80(agTipRows130[i],0);agShow80(agTipIcons130[i],0);}
  agTipWidth126=width;agTipHeight126=y+8;
  agCoord80(agTipBacking126,2,2,width-4,agTipHeight126-4);
 }
 int x=edge-agTipWidth126,y=BtwUiTop(agRoot80);
 if(y>agHeight80-agTipHeight126-6)y=agHeight80-agTipHeight126-6;
 if(y<6)y=6;
 const AGRect80*r=agRect80((BYTE*)agTooltip90+8);
 if(r->x!=x||r->y!=y||r->w!=agTipWidth126||r->h!=agTipHeight126)agCoord80(agTooltip90,x,y,agTipWidth126,agTipHeight126);
 agShow80(agTooltip90,1);
}
#endif
