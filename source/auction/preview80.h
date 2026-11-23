#ifndef BTW_AUCTION_PREVIEW80_H
#define BTW_AUCTION_PREVIEW80_H
#include "client/BTWAuction.h"
#define BA_EFFECT_MAX126 48
#define BA_EFFECT_ICON_FORMAT126 "textures/btwauction/tooltip130/effect_%03u.png"
typedef struct {unsigned offset,id;} BAEffect126;
unsigned BTWAuctionPreview_Effects126(const BAItem*,BAEffect126 out[BA_EFFECT_MAX126]);
int BTWAuctionPreview_EffectIcon126(unsigned,char out[256]);
int BTWAuctionPreview_Start80(void);
int BTWAuctionPreview_Resolve80(BAItem *);
unsigned BTWAuctionPreview_Category90(const char *refId);
void BTWAuctionPreview_Frame80(const BAFrame *,void **images,int hoverIndex,float dt);
void BTWAuctionPreview_Shutdown80(void);
#endif
