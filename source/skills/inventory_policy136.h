#ifndef BTW_INVENTORY_POLICY136_H
#define BTW_INVENTORY_POLICY136_H
#include "inventory_host136.h"
static int btw_overlap136(BtwInventoryRect136 a,BtwInventoryRect136 b)
{
    const int64_t l=a.x>b.x?a.x:b.x, t=a.y>b.y?a.y:b.y;
    const int64_t ar=(int64_t)a.x+a.w, br=(int64_t)b.x+b.w;
    const int64_t ab=(int64_t)a.y+a.h, bb=(int64_t)b.y+b.h;
    return (ar<br?ar:br)-l>32 && (ab<bb?ab:bb)-t>32;
}
static void btw_inventory136(BtwInventoryRequest136* request)
{
    if(!request || request->size!=sizeof(*request) || request->version!=BTW_INVENTORY136_VERSION)
        return;
    request->processed=1;
    request->changed=0;
    const int w=request->width,h=request->height;
    if(w<640 || h<400 || w>32768 || h>32768) return;
    int repair=0;
    for(int i=0;i<4;++i){
        const BtwInventoryRect136 r=request->rect[i];
        if(r.w<80||r.h<80||r.w>w*2||r.h>h*2||r.x< -w||r.y< -h||r.x>w||r.y>h)
            repair=1;
        for(int j=0;j<i;++j)
            if(btw_overlap136(r,request->rect[j])) repair=1;
    }
    if(!repair) return;
    const int x=w/2,y=(h+44)/2;
    const BtwInventoryRect136 arranged[4]={{8,y+4,x-12,h-y-12},{x+4,44,w-x-12,y-48},{x+4,y+4,w-x-12,h-y-12},{8,44,x-12,y-48}};
    for(int i=0;i<4;++i) request->rect[i]=arranged[i];
    request->changed=1;
}
#endif
