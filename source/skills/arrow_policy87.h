#ifndef BTW_ARROW_POLICY87_H
#define BTW_ARROW_POLICY87_H
/* One conserved physical pool. Stacked conversions share it proportionally. */
static int arrow_level87(int n){return n<0?0:n>10?10:n;}
static float arrow_shares87(const int levels[3],float shares[3]){
 float sum=0.f;for(unsigned i=0;i<3;i++){shares[i]=.1f*arrow_level87(levels[i]);sum+=shares[i];}
 if(sum>1.f){for(unsigned i=0;i<3;i++)shares[i]/=sum;return 1.f;}return sum;
}
static unsigned arrow_visual87(const int l[3]){
 unsigned count=0,best=0;for(unsigned i=0;i<3;i++){if(l[i]>0)count++;if(l[i]>l[best])best=i;}
 return count>1?4u:count?best+1u:0u;
}
#endif
