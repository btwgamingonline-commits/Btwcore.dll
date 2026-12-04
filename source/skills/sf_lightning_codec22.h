#ifndef BTW_SF_LIGHTNING_CODEC22_H
#define BTW_SF_LIGHTNING_CODEC22_H
#include <stddef.h>
#include <stdint.h>
#define SF22_DESCRIPTOR_MAX 512
typedef struct {unsigned type;uint32_t refNum,mpNum;uint64_t guid;char refId[192];} Sf22Identity;
static int sf22_hex_digit(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
static char *sf22_hex_write(char *p,uint64_t value,unsigned digits){const char *h="0123456789abcdef";for(unsigned i=0;i<digits;i++)p[i]=h[(value>>(4*(digits-i-1)))&15u];return p+digits;}
static int sf22_hex_read(const char **p,const char *end,unsigned digits,uint64_t *out){
 if((size_t)(end-*p)<digits+1)return 0;uint64_t v=0;
 for(unsigned i=0;i<digits;i++){int d=sf22_hex_digit((*p)[i]);if(d<0)return 0;v=(v<<4)|(unsigned)d;}
 if((*p)[digits]!=':')return 0;*p+=digits+1;*out=v;return 1;
}
static size_t sf22_bounded_len(const char *p){if(!p)return 192;size_t n=0;for(;n<192&&p[n];n++){}return n;}
static size_t sf22_descriptor_encode(char out[SF22_DESCRIPTOR_MAX],const char *spell,const Sf22Identity *id){
 if(!out||!id||id->type>2)return 0;size_t s=sf22_bounded_len(spell),r=sf22_bounded_len(id->refId);
 if(!s||s>191||r>191||(id->type==1&&!r)||(id->type!=1&&r)||
    (id->type!=1&&(id->refNum||id->mpNum))||(id->type!=2&&id->guid))return 0;
 char *p=out;const char *prefix="@L22:";for(int i=0;i<5;i++)*p++=prefix[i];*p++=(char)('0'+id->type);*p++=':';
 p=sf22_hex_write(p,id->refNum,8);*p++=':';p=sf22_hex_write(p,id->mpNum,8);*p++=':';
 p=sf22_hex_write(p,id->guid,16);*p++=':';p=sf22_hex_write(p,s,3);*p++=':';p=sf22_hex_write(p,r,3);*p++=':';
 for(size_t i=0;i<s;i++)*p++=spell[i];for(size_t i=0;i<r;i++)*p++=id->refId[i];*p=0;return (size_t)(p-out);
}
static int sf22_descriptor_decode(const char *data,size_t len,char spell[192],Sf22Identity *out){
 if(!data||!spell||!out||len<51||len>=SF22_DESCRIPTOR_MAX)return 0;
 const char *prefix="@L22:";for(int i=0;i<5;i++)if(data[i]!=prefix[i])return 0;
 if(data[5]<'0'||data[5]>'2'||data[6]!=':')return 0;
 unsigned type=(unsigned)(data[5]-'0');const char *p=data+7,*end=data+len;uint64_t ref,mp,guid,s,r;
 if(!sf22_hex_read(&p,end,8,&ref)||!sf22_hex_read(&p,end,8,&mp)||!sf22_hex_read(&p,end,16,&guid)||
    !sf22_hex_read(&p,end,3,&s)||!sf22_hex_read(&p,end,3,&r))return 0;
 if(!s||s>191||r>191||(uint64_t)(end-p)!=s+r||(type==1&&!r)||(type!=1&&r)||
    (type!=1&&(ref||mp))||(type!=2&&guid))return 0;
 for(uint64_t i=0;i<s+r;i++)if(!p[i])return 0;
 out->type=type;out->refNum=(uint32_t)ref;out->mpNum=(uint32_t)mp;out->guid=guid;
 for(uint64_t i=0;i<s;i++)spell[i]=p[i];spell[s]=0;p+=s;
 for(uint64_t i=0;i<r;i++)out->refId[i]=p[i];out->refId[r]=0;return 1;
}
#endif
