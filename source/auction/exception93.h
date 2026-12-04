#ifndef BTW_AUCTION_EXCEPTION93_H
#define BTW_AUCTION_EXCEPTION93_H
#ifdef _WIN32
void* _exception_info(void);
/* Scope: external native UI/temporary tooltip calls, never game damage/state. */
static int auction_exception93(unsigned code,void*info,const char*stage){
 if(code!=0xe06d7363u&&code!=0xc0000005u)return 0;
 typedef struct{unsigned code,flags;void*next,*address;}Record93;
 typedef struct{Record93*record;void*context;}Pointers93;
 Pointers93*p=(Pointers93*)info;void*address=p&&p->record?p->record->address:0;
 char row[320];_snprintf(row,sizeof(row),"Auction93 exception code=%08x address=%p stage=%s",code,address,stage?stage:"unknown");row[sizeof(row)-1]=0;BTWCore_Log(row);return 1;
}
#endif
#endif
