#ifndef BTW_ACTION_EVENT_CODEC_H
#define BTW_ACTION_EVENT_CODEC_H
/* Small visual events over the existing cosmetic Cast envelope. Receivers
   select their own 1P/3P KF; no matrices, resource changes or damage travel. */
#define BTW_ACTION_PREFIX "@AN34:"
#define BTW_ACTION_PREFIX_LEN 6u
#define BTW_ACTION_TEXT_CAP 40u
#define BTW_ACTION_SEQ_MAX 2000000000u
enum { BTW_ACTION_DRINK=1, BTW_ACTION_EAT=2 };
typedef struct { unsigned kind,sequence; } BtwActionEvent;
static int btw_action_decode(const char *text,unsigned length,BtwActionEvent *event){
 if(!text||length<BTW_ACTION_PREFIX_LEN||memcmp(text,BTW_ACTION_PREFIX,BTW_ACTION_PREFIX_LEN))return 0;
 if(length>=BTW_ACTION_TEXT_CAP)return -1;
 unsigned i=BTW_ACTION_PREFIX_LEN,value=0;
 if(i+2>=length||text[i]<'1'||text[i]>'2'||text[i+1]!=':')return -1;
 unsigned kind=(unsigned)(text[i]-'0');i+=2;
 for(;i<length;i++){
  if(text[i]<'0'||text[i]>'9')return -1;
  unsigned digit=(unsigned)(text[i]-'0');if(value>(BTW_ACTION_SEQ_MAX-digit)/10u)return -1;
  value=value*10u+digit;
 }
 if(!value)return -1;event->kind=kind;event->sequence=value;return 1;
}
static int btw_action_sequence_newer(unsigned incoming,unsigned previous){
 return !previous||incoming>previous||(previous>=BTW_ACTION_SEQ_MAX-1024u&&incoming<=1024u);
}
#endif
