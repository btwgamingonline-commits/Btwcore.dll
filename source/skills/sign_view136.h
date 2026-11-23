#ifndef BTW_SIGN_VIEW136_H
#define BTW_SIGN_VIEW136_H
/* Interpret anchored world-sign families in the local spell map.
   Removal is handled by the caller after a complete, validated walk. */
typedef struct{int kind,rank;char label[192];} SfSign136;
enum { SIGN_RECORD_CAP194=32 };
typedef struct{const char *records[SIGN_RECORD_CAP194];unsigned count;} SfSignRecords194;
static int sign_space136(unsigned char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
static int sign_sep136(unsigned char c){return sign_space136(c)||c=='.'||c=='_'||c==':';}
static unsigned sign_fold136(const unsigned char**p){
 const unsigned char*s=*p;unsigned a=*s++;if(a>=65&&a<=90)a+=32;
 else if((a==208||a==209)&&*s>=128&&*s<=191){
  unsigned b=*s++;a=(a-192)*64+b-128;
  if(a>=0x410&&a<=0x42f)a+=32;else if(a==0x401)a=0x451;
 }
 *p=s;return a;
}
static const char*sign_prefix136(const char*text,const char*prefix){
 const unsigned char*t=(const unsigned char*)text,*p=(const unsigned char*)prefix;
 while(*p){if(!*t)return 0;unsigned a=sign_fold136(&t),b=sign_fold136(&p);if(a!=b)return 0;}
 return (const char*)t;
}
static int sign_rank136(const char*s,size_t n){
 if(!n)return -1;
 if(s[0]>='0'&&s[0]<='9'){
  unsigned value=0;
  for(size_t i=0;i<n;i++){if(s[i]<'0'||s[i]>'9')return -1;value=10*value+(unsigned)(s[i]-'0');if(value>5)return 6;}
  return (int)value;
 }
 static const char*rom[]={"i","ii","iii","iv","v","vi","vii","viii","ix","x"};
 for(unsigned i=0;i<10;i++){
  if(strlen(rom[i])!=n)continue;size_t j=0;
  for(;j<n;j++){unsigned c=(unsigned char)s[j];if(c>=65&&c<=90)c+=32;if(c!=(unsigned char)rom[i][j])break;}
  if(j==n)return (int)i+1;
 }
 return -1;
}
static int sign_parse136(const char*text,SfSign136*out){
 static const char*prefix[]={"знак","sign","созвездие","созвездия","constellation","o_constellation"};
 while(sign_space136((unsigned char)*text))++text;
 for(int i=0;i<6;i++){
  const char*t=sign_prefix136(text,prefix[i]);int kind=i<2?3:2;
  if(!t||(!sign_sep136((unsigned char)*t)&&(*t||kind==3)))continue;
  const char*before=t;while(sign_sep136((unsigned char)*t))++t;
  size_t n=strlen(t);while(n&&sign_space136((unsigned char)t[n-1]))--n;
  if(kind==3&&!n)return 0;
  const char*name=t;int rank=0;
  if(kind==2&&(*before=='_'&&sign_rank136(t,n)>=0)){
   rank=sign_rank136(t,n);name="Созвездие";n=strlen(name);
  }else{
   size_t split=n;while(split&&t[split-1]!='_')--split;
   if(split){int k=sign_rank136(t+split,n-split);if(k>=0){rank=k;n=split-1;}}
   if(kind==2&&!n&&!rank){name="Созвездие";n=strlen(name);}
  }
  if(rank>5||!n||n>=sizeof(out->label))return 0;
  for(size_t j=0;j<n;j++)if((unsigned char)name[j]<32||name[j]=='#')return 0;
  out->kind=kind;out->rank=rank;memcpy(out->label,name,n);out->label[n]=0;return 1;
 }
 return 0;
}
static int sign_better136(const SfSign136 *a,const SfSign136 *b){
 return !b->kind||a->rank>b->rank||
    (a->rank==b->rank&&(a->kind>b->kind||
     (a->kind==b->kind&&strcmp(a->label,b->label)<0)));
}
static int sign_obsolete194(const SfSign136 *older,const SfSign136 *kept){
 if(!older->kind||older->rank>=kept->rank)return 0;
 const char *tail=sign_prefix136(older->label,kept->label);
 return tail&&!*tail;
}
static int sign_record136(const char *record,SfSign136 *out){
 if(!readable(record,0x50))return 0;
 const NativeString *id=(const NativeString*)(record+0x10),*title=(const NativeString*)(record+0x30);
 const char *s=id->size<192?sf_native_string_data(id):0;
 if(s&&id->size&&s[id->size]==0&&sign_parse136(s,out))return 1;
 if(*(const int*)record!=1&&*(const int*)record!=5)return 0;
 s=title->size<192?sf_native_string_data(title):0;
 return s&&title->size&&s[title->size]==0&&sign_parse136(s,out);
}
/* CreatureStats::getSpells -> +0x98; map head +0x10, size +0x18,
 * record pointer node+0x20 and spell ID +0x10. Matches hasSpell in the
 * pinned EXE and the existing read-only boss spell traversal. */
static int sign_scan136(const void*spells,SfSign136*out,SfSignRecords194 *matches){
 if(!readable(spells,0x20))return 0;
 size_t count=*(const size_t*)((const char*)spells+0x18);
 if(count>2048)return 0;
 void*head=*(void*const*)((const char*)spells+0x10);
 if(!readable(head,0x20)||!*((const unsigned char*)head+0x19))return 0;
 void*node=*(void**)head;SfSign136 best={0};size_t visited=0;
 while(node!=head&&visited<count){
  ++visited;
  if(!readable(node,0x28)||*((const unsigned char*)node+0x19))return 0;
  const char*record=*(const char**)((const char*)node+0x20);
  SfSign136 q={0};
  if(sign_record136(record,&q)){
   if(sign_better136(&q,&best))best=q;
   if(matches&&matches->count<=SIGN_RECORD_CAP194){
    if(matches->count<SIGN_RECORD_CAP194)matches->records[matches->count]=record;
    matches->count++;
   }
  }
  void*right=*(void**)((char*)node+0x10);
  if(!readable(right,0x20))return 0;
  if(!*((const unsigned char*)right+0x19)){
   node=right;
   for(size_t i=0;;i++){
    if(i>=count)return 0;
    void*left=*(void**)node;if(!readable(left,0x20))return 0;
    if(*((const unsigned char*)left+0x19))break;
    node=left;
   }
  }else{
   void*parent=*(void**)((char*)node+8);size_t i=0;
   while(parent!=head){
    if(++i>count||!readable(parent,0x20)||*((const unsigned char*)parent+0x19))return 0;
    if(node!=*(void**)((char*)parent+0x10))break;
    node=parent;parent=*(void**)((char*)parent+8);
   }
   node=parent;
  }
 }
 if(node!=head||visited!=count)return 0;
 *out=best;return 1;
}
#endif
