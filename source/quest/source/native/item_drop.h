#ifndef BTW_QUEST_ITEM_DROP_H
#define BTW_QUEST_ITEM_DROP_H
_Static_assert(QF_ITEM_COUNT==QI_ITEM_COUNT,"item protocol catalogs must agree");
#ifndef QD_VERSION
static int qdVersion(void){int v=0;return global("btw_q_items_version",&v)?v:0;}
#define QD_VERSION() qdVersion()
#endif
#ifndef QD_FINISH
#define QD_FINISH(d) ((void(*)(void*,BYTE))(host+0x1b8330))(d,0)
#endif
static void(*qdHudOriginal)(void*,void*);
static unsigned qdStatus,qdPending;
/* Runs only on a HUD click, never per frame/input poll. No world spawn and no
 * local inventory debit: a verified server SET owns the actual destruction. */
static void qdHud(void*hud,void*sender){
 if(!readable((BYTE*)hud+0x280,8)){qdHudOriginal(hud,sender);return;}
 BYTE*drag=*(BYTE**)((BYTE*)hud+0x280);
 if(!readable(drag,0x60)||!drag[0]){qdHudOriginal(hud,sender);return;}
 BYTE*ref=*(BYTE**)(drag+0x40);char id[161];
 if(!readable(ref,0xe0)||!copyString((QStr*)(ref+0x28),id,160)){qdStatus|=8;return;}
 unsigned item=qiItemId(id);if(item==QI_ITEM_COUNT){qdHudOriginal(hud,sender);return;}
 if(GetCurrentThreadId()!=mainThread||!serverReady||QD_VERSION()!=702){qdStatus|=4;return;}
 if(qdPending&&walAck<qdPending)return;
 char soul[81],hex[161],payload[201];int n=*(int*)(drag+0x58);
 if(n<=0||(*(unsigned*)(drag+0x2c)&2)||!copyString((QStr*)(ref+0x90),soul,80)){qdStatus|=8;return;}
 unsigned enchant=*(unsigned*)(ref+0xdc);
 if((enchant&0x7f800000)==0x7f800000){qdStatus|=8;return;}
 if(!(enchant&0x7fffffff))enchant=0;encodeHex(soul,hex);
 int len=_snprintf(payload,sizeof(payload),"702:%d:%08x:%s",*(int*)(ref+0xd4),enchant,hex);
 if(len<0||len>=200){qdStatus|=8;return;}
 if(!append('D',item+1,n,payload)){qdStatus|=4;return;}
 qdPending=nextSeq;qdStatus=3;QD_FINISH(drag);qmInvalidate();
}
static int qdPrevious(BYTE saved[15],void**chain){
 BYTE*s=host+0x1418e0;*chain=0;
 static const BYTE finish[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xf9,0xc6,0x01,0x00};
 if(memcmp(host+0x1b8330,finish,sizeof(finish)))return 0;memcpy(saved,s,15);
 if(s[0]!=0xe9)return !memcmp(s,signatures[3],15);
 /* Oblivion 1.1.1 E9/NOP detour is preserved and chained for nonquest items.
  * Activate Quest LAST; any other hook form is a refusal, not an overwrite. */
 if(s[5]!=0x90||s[6]!=0x90||memcmp(s+7,signatures[3]+7,8))return 0;
 int displacement;memcpy(&displacement,s+1,4);BYTE*p=s+5+displacement;
 if(!readable(p,14)||p[0]!=0xff||p[1]!=0x25||p[2]||p[3]||p[4]||p[5])return 0;
 void*target;memcpy(&target,p+6,8);MEMORY_BASIC_INFORMATION info;
 if(!target||!VirtualQuery(target,&info,sizeof(info))||info.State!=MEM_COMMIT||!(info.Protect&0xf0)||(info.Protect&PAGE_GUARD))return 0;
 *chain=target;return 1;
}
#endif
