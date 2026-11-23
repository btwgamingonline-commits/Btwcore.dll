#ifndef BTW_CAST_HAND_SYNC_CODEC_H
#define BTW_CAST_HAND_SYNC_CODEC_H

/*
   Compact, cosmetic cast transition descriptor carried by the existing
   SFC7 PlayerCast envelope.  This header is deliberately freestanding: the
   Linux codec harness and the Win64 Skills runtime compile the same parser.
   It contains no actor pointers, animation addresses, damage, or target data.
*/
#include <stddef.h>
#include <stdint.h>

#define BTW_CAST_HAND_SYNC_PREFIX "@H30:"
#define BTW_CAST_HAND_SYNC_PREFIX_LEN 5u
#define BTW_CAST_HAND_SYNC_TEXT_MAX 64u
#define BTW_CAST_HAND_SYNC_SEQ_MAX 2000000000u

enum {
    BTW_CAST_HAND_RIGHT = 0,
    BTW_CAST_HAND_LEFT = 1,
    BTW_CAST_HAND_RANGE_SELF = 0,
    BTW_CAST_HAND_RANGE_TOUCH = 1,
    BTW_CAST_HAND_RANGE_TARGET = 2,
    BTW_CAST_HAND_PHASE_BEGIN = 1,
    BTW_CAST_HAND_PHASE_RELEASE = 2,
    BTW_CAST_HAND_PHASE_CANCEL = 3
};

typedef struct {
    uint8_t hand;
    uint8_t range;
    uint16_t speed;
    uint8_t phase;
    uint32_t sequence;
} BtwCastHandSyncFrame;

static int btw_cast_hand_sync_valid(const BtwCastHandSyncFrame *f){
    return f && f->hand<=BTW_CAST_HAND_LEFT && f->range<=BTW_CAST_HAND_RANGE_TARGET &&
        f->speed>=100u && f->speed<=300u &&
        f->phase>=BTW_CAST_HAND_PHASE_BEGIN && f->phase<=BTW_CAST_HAND_PHASE_CANCEL &&
        f->sequence>0u && f->sequence<=BTW_CAST_HAND_SYNC_SEQ_MAX;
}

static int btw_cast_hand_sync_digit(char c){return c>='0'&&c<='9'?(int)(c-'0'):-1;}

static int btw_cast_hand_sync_read_uint(const char **cursor,const char *end,
                                        unsigned min,unsigned max,unsigned *out,
                                        int requireColon){
    const char *p=*cursor;unsigned value=0;unsigned digits=0;
    while(p<end){int d=btw_cast_hand_sync_digit(*p);if(d<0)break;
        if(value>(max-(unsigned)d)/10u)return 0;
        value=value*10u+(unsigned)d;p++;digits++;
    }
    if(!digits||value<min||value>max)return 0;
    if(requireColon){if(p>=end||*p!=':')return 0;p++;}
    *cursor=p;*out=value;return 1;
}

/* Return the byte count excluding the terminating NUL, or zero on bad input. */
static size_t btw_cast_hand_sync_put_uint(char *out,size_t at,unsigned value){
    char reverse[16];size_t n=0;if(!value)reverse[n++]='0';
    while(value){reverse[n++]=(char)('0'+value%10u);value/=10u;}
    while(n)out[at++]=reverse[--n];
    return at;
}
static size_t btw_cast_hand_sync_encode(char out[BTW_CAST_HAND_SYNC_TEXT_MAX],
                                         const BtwCastHandSyncFrame *frame){
    if(!out||!btw_cast_hand_sync_valid(frame))return 0;
    /* Maximum is @H30:1:2:300:3:2000000000 plus NUL. */
    size_t n=0;const char prefix[]=BTW_CAST_HAND_SYNC_PREFIX;
    for(unsigned i=0;i<BTW_CAST_HAND_SYNC_PREFIX_LEN;i++)out[n++]=prefix[i];
    n=btw_cast_hand_sync_put_uint(out,n,frame->hand);out[n++]=':';
    n=btw_cast_hand_sync_put_uint(out,n,frame->range);out[n++]=':';
    n=btw_cast_hand_sync_put_uint(out,n,frame->speed);out[n++]=':';
    n=btw_cast_hand_sync_put_uint(out,n,frame->phase);out[n++]=':';
    n=btw_cast_hand_sync_put_uint(out,n,frame->sequence);out[n]=0;
    return n<BTW_CAST_HAND_SYNC_TEXT_MAX?n:0;
}

/* Strict parser: no signs, whitespace, trailing bytes, NULs, or overflow. */
static int btw_cast_hand_sync_decode(const char *data,size_t length,
                                     BtwCastHandSyncFrame *out){
    if(!data||!out||length<BTW_CAST_HAND_SYNC_PREFIX_LEN+9u||
       length>=BTW_CAST_HAND_SYNC_TEXT_MAX)return 0;
    static const char prefix[] = BTW_CAST_HAND_SYNC_PREFIX;
    for(unsigned i=0;i<BTW_CAST_HAND_SYNC_PREFIX_LEN;i++)if(data[i]!=prefix[i])return 0;
    const char *p=data+BTW_CAST_HAND_SYNC_PREFIX_LEN,*end=data+length;unsigned v[5];
    if(!btw_cast_hand_sync_read_uint(&p,end,0,1,&v[0],1) ||
       !btw_cast_hand_sync_read_uint(&p,end,0,2,&v[1],1) ||
       !btw_cast_hand_sync_read_uint(&p,end,100,300,&v[2],1) ||
       !btw_cast_hand_sync_read_uint(&p,end,1,3,&v[3],1) ||
       !btw_cast_hand_sync_read_uint(&p,end,1,BTW_CAST_HAND_SYNC_SEQ_MAX,&v[4],0) || p!=end)return 0;
    BtwCastHandSyncFrame f={(uint8_t)v[0],(uint8_t)v[1],(uint16_t)v[2],(uint8_t)v[3],(uint32_t)v[4]};
    if(!btw_cast_hand_sync_valid(&f))return 0;
    *out=f;return 1;
}

#endif
