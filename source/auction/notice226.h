#ifndef BTW_INVENTORY_NOTICE226_H
#define BTW_INVENTORY_NOTICE226_H
/* Cosmetic confirmation only. Input is a trimmed, NUL-terminated chat row.
 * The server has already committed the receipt before it announces success. */
static unsigned ba226Notice(const char *b,size_t size)
{
 const char*prefix="[Аукцион] Аукцион: ",*gift="[Boosty] Коробка Gift №";
 const char*p;unsigned flag=0;size_t n=strlen(gift);
 const char*buy="покупка лота №",*sale="лот №",*win="вы выиграли лот №";
 if(size>n&&!memcmp(b,gift,n)){flag=4;p=b+n;}
 else{
  n=strlen(prefix);if(size<=n||memcmp(b,prefix,n))return 0;p=b+n;
  if(strlen(p)>=strlen(buy)&&!memcmp(p,buy,strlen(buy))){flag=1;p+=strlen(buy);}
  else if(strlen(p)>=strlen(sale)&&!memcmp(p,sale,strlen(sale))){flag=2;p+=strlen(sale);}
  else if(strlen(p)>=strlen(win)&&!memcmp(p,win,strlen(win))){flag=1;p+=strlen(win);}
  else return 0;
 }
 const char*digits=p;unsigned long long id=0;
 while(*p>='0'&&*p<='9'){id=id*10+(unsigned)(*p++-'0');if(id>2147483647u)return 0;}
 if(p==digits||!id)return 0;
 if(flag==4){if(strcmp(p," открыта."))return 0;}
 else if(flag==2){if(strcmp(p," продан. Оплата зачислена в инвентарь."))return 0;}
 else if(strcmp(p," завершена. Предмет выдан в инвентарь.")&&strcmp(p,". Предмет выдан в инвентарь."))return 0;
 return flag;
}
#endif
