#ifndef BTW_CRAFT_PROTOCOL186_H
#define BTW_CRAFT_PROTOCOL186_H
/* Private local-player chat transport. Fixed storage, no receive-hook GUI calls. */
#include <stdint.h>
#include "client/BTWAuction.h"
typedef struct {
    BAItem item;
    unsigned value, spheres, gold, origin;
} BCCell186;
typedef struct {
    unsigned tab, page, total, nonce, spheres, count, mask;
    BCCell186 cells[14];
} BCPage186;
typedef struct {
    BCPage186 page, staging;
    unsigned request, receiving, open, ready, dirty, completed, failed;
    unsigned rewardCount;
    char reward[161], message[512];
} BCProtocol186;
static int bcUint186(const char *s,unsigned *out,unsigned max){
    uint64_t value=0;
    if(!s[0])return 0;
    for(;*s;s++){
        if(*s<'0'||*s>'9')return 0;
        value=value*10+(unsigned)(*s-'0');
        if(value>max)return 0;
    }
    *out=(unsigned)value;return 1;
}
static int bcHex186(const char *s,char *out,size_t cap){
    size_t n=strlen(s);
    if(n%2||n/2>=cap)return 0;
    for(size_t i=0;i<n;i+=2){
        unsigned a=(unsigned char)s[i],b=(unsigned char)s[i+1];
        a=a>='0'&&a<='9'?a-'0':a>='a'&&a<='f'?a-'a'+10:16;
        b=b>='0'&&b<='9'?b-'0':b>='a'&&b<='f'?b-'a'+10:16;
        if(a>15||b>15||(!a&&!b))return 0;
        out[i/2]=(char)(a*16+b);
    }
    out[n/2]=0;return 1;
}
static int bcParse186(BCProtocol186 *p,const char *text,size_t size){
    if(size<8||size>=1800||memcmp(text,"@BC1|",5))return 0;
    char buffer[1800];memcpy(buffer,text,size);buffer[size]=0;
    while(size&&(buffer[size-1]=='\n'||buffer[size-1]=='\r'))buffer[--size]=0;
    char *fields[16];unsigned count=1;fields[0]=buffer;
    for(char *c=buffer;*c;c++){
        if(*c=='|'){if(count==16)return 1;*c=0;fields[count++]=c+1;}
    }
    unsigned req;
    if(count<3||!bcUint186(fields[1],&req,2147483647))return 1;
    if(req==0){
        if(count==4&&!strcmp(fields[2],"O")){
            unsigned tab;
            if(bcUint186(fields[3],&tab,2)&&tab>0)p->open=tab;
        }else if(count==3&&!strcmp(fields[2],"V"))p->ready=1;
        return 1;
    }
    if(req!=p->request)return 1;
    if(!strcmp(fields[2],"B")&&count==9){
        BCPage186 next={0};
        if(!bcUint186(fields[3],&next.tab,2)||!next.tab
           ||!bcUint186(fields[4],&next.page,100000)
           ||!bcUint186(fields[5],&next.total,200000)
           ||!bcUint186(fields[6],&next.nonce,2147483647)||!next.nonce
           ||!bcUint186(fields[7],&next.spheres,2147483647)
           ||!bcUint186(fields[8],&next.count,14)
           ||next.count!=(next.total>next.page*14?(next.total-next.page*14<14?next.total-next.page*14:14):0))return 1;
        p->staging=next;p->receiving=req;
    }else if(!strcmp(fields[2],"I")&&count==13&&p->receiving==req){
        BCCell186 cell={0};unsigned index;
        unsigned rawCharge=0;
        if(!bcUint186(fields[3],&index,14)||!index||index>p->staging.count
           ||!bcHex186(fields[4],cell.item.refId,sizeof(cell.item.refId))||!cell.item.refId[0]
           ||!bcUint186(fields[5],&cell.item.count,2147483647)||!cell.item.count
           ||!bcHex186(fields[8],cell.item.soul,sizeof(cell.item.soul))
           ||!bcUint186(fields[9],&cell.value,2147483647)
           ||!bcUint186(fields[10],&cell.spheres,100)||cell.spheres<10
           ||!bcUint186(fields[11],&cell.gold,10000000)||cell.gold<250000
           ||!bcUint186(fields[12],&cell.origin,4))return 1;
        if(!strcmp(fields[6],"-1"))cell.item.charge=-1;
        else if(bcUint186(fields[6],&rawCharge,1000000000))cell.item.charge=(int)rawCharge;
        else return 1;
        const char *number=fields[7];int negative=0;
        if(*number=='-'){negative=1;number++;}
        double value=0,divisor=1;unsigned digits=0,fraction=0;
        while(*number>='0'&&*number<='9'){
            if(++digits>10)return 1;
            value=value*10+(*number++-'0');
        }
        if(!digits)return 1;
        if(*number=='.'){
            number++;
            while(*number>='0'&&*number<='9'){
                if(++fraction>9)return 1;
                divisor*=10;
                value+=(*number++-'0')/divisor;
            }
            if(!fraction)return 1;
        }
        if(*number)return 1;
        cell.item.enchantmentCharge=negative?-value:value;
        if(cell.item.enchantmentCharge < -1||cell.item.enchantmentCharge>1000000000)return 1;
        unsigned bit=1u<<(index-1);
        if(p->staging.mask&bit){p->receiving=0;return 1;}
        p->staging.cells[index-1]=cell;p->staging.mask|=bit;
    }else if(!strcmp(fields[2],"Z")&&count==3&&p->receiving==req){
        if(p->staging.mask==((1u<<p->staging.count)-1u)){
            p->page=p->staging;p->dirty=1;p->completed=1;
        }
        p->receiving=0;
    }else if(!strcmp(fields[2],"E")&&count==4){
        char message[512];
        if(bcHex186(fields[3],message,sizeof(message))){
            memcpy(p->message,message,strlen(message)+1);
            p->failed=1;p->completed=1;p->receiving=0;p->page.nonce=0;p->dirty=1;
        }
    }else if(!strcmp(fields[2],"D")&&count==5){
        char ref[161];unsigned amount;
        if(bcHex186(fields[3],ref,sizeof(ref))&&bcUint186(fields[4],&amount,2147483647)
           &&((ref[0]&&amount>0)||(!ref[0]&&!amount))){
            memcpy(p->reward,ref,strlen(ref)+1);p->rewardCount=amount;
            p->completed=2;p->receiving=0;p->page.nonce=0;p->dirty=1;
        }
    }
    return 1;
}
#endif
