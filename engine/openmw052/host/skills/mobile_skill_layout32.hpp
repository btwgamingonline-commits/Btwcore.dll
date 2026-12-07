#pragma once
#include <algorithm>
namespace BTW::Skills::MobileLayout32 {
struct Layout {
 int pad,bh,left,rx,rw,masterY,master,gridTop,gridBottom,detailTop,cols,rows,cellW,cellH,tile,pageSize,nav;
 bool compact;
};
inline Layout calculate(int w,int h) {
 Layout l{};
 l.pad=std::clamp(h/90,4,8);l.bh=std::clamp(h/12,22,44);
 l.left=w*62/100;l.rx=l.left+l.pad;l.rw=w-l.rx-l.pad;
 l.masterY=l.bh+2*l.pad;l.gridBottom=h-2*l.bh-3*l.pad;
 l.master=std::min({std::clamp(h*22/100,44,112),l.left/2,l.gridBottom-l.masterY-l.pad-36});
 l.gridTop=l.masterY+l.master+l.pad;
 l.detailTop=2*l.bh+3*l.pad;
 l.cols=std::clamp((l.left-2*l.pad)/85,2,5);
 l.rows=std::clamp((l.gridBottom-l.gridTop)/82,1,3);
 l.cellW=(l.left-2*l.pad)/l.cols;l.cellH=(l.gridBottom-l.gridTop)/l.rows;
 l.tile=std::min({l.cellW-l.pad,l.cellH-l.pad,96});
 l.pageSize=l.cols*l.rows;l.nav=std::min(44,(l.left-4*l.pad)/4);
 l.compact=l.gridBottom-l.detailTop<l.bh+30;
 return l;
}
}
