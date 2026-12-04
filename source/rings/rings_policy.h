#ifndef BTW_RINGS_POLICY_H
#define BTW_RINGS_POLICY_H
#include "models.h"
#include "default_model.h"
/* Only normalized ASCII model paths/record IDs; player names are untouched. */
static char ring_lower(char c){return c>='A'&&c<='Z'?c+32:c;}
static int ring_equal(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int ring_contains(const char*s,const char*p){for(;*s;s++){const char*a=s,*b=p;while(*b&&*a==*b){a++;b++;}if(!*b)return 1;}return 0;}
static int ring_normalize(const char *src,char *out,unsigned cap){
 unsigned n=0;if(!src||cap<2)return 0;
 for(;*src;src++){
  unsigned char c=(unsigned char)*src;if(c<32||c>=127||n+1>=cap)return 0;
  out[n++]=c=='\\'?'/':ring_lower((char)c);
 }
 out[n]=0;if(n>=7&&out[0]=='m'&&out[1]=='e'&&out[2]=='s'&&out[3]=='h'&&out[4]=='e'&&out[5]=='s'&&out[6]=='/'){
  for(unsigned i=0;i+7<=n;i++)out[i]=out[i+7];n-=7;
 }
 if(!n||out[0]=='/'||ring_contains(out,"..")||ring_contains(out,":"))return 0;
 if(n>=8&&ring_equal(out+n-8,"_gnd.nif")){out[n-8]='.';out[n-7]='n';out[n-6]='i';out[n-5]='f';out[n-4]=0;}
 return 1;
}
static unsigned ring_model(const char *path){
 char key[256];if(!ring_normalize(path,key,sizeof(key)))return RING_DEFAULT_INDEX;
 unsigned lo=0,hi=(unsigned)RING_MODEL_COUNT;
 while(lo<hi){unsigned mid=(lo+hi)/2;const char*a=key,*b=ringModels[mid].model;
  while(*a&&*a==*b){a++;b++;}int cmp=(unsigned char)*a-(unsigned char)*b;
  if(!cmp)return ringModels[mid].index;if(cmp<0)hi=mid;else lo=mid+1;
 }
 return RING_DEFAULT_INDEX;
}
/* Both views' exact author offsets exist for BB/RB/VS; VB uses VS in 3P.
   Gauntlet classifications preserve the original Lua rules, case-insensitively. */
static const char *ring_size(const char *id,unsigned view,const char *bare,int bareOnly){
 if(!id||!*id)return bare;if(bareOnly)return 0;
 char text[192];unsigned n=0;for(;id[n]&&n<191;n++)text[n]=ring_lower(id[n]);text[n]=0;
 if(ring_contains(text,"bm bear")||ring_contains(text,"darkbrotherhood")||ring_contains(text,"helsethguard")||
    ring_contains(text,"iron")||ring_contains(text,"indoril")||ring_contains(text,"guardtown1"))return view?"60":"55";
 if(ring_contains(text,"bm_ice_")||ring_contains(text,"bm_nordicmail"))return view?"50":"45";
 if(ring_contains(text,"bm wolf"))return "60";
 if(ring_contains(text,"fur_gauntlet")||ring_contains(text,"gauntlet_of_glory"))return "70";
 if(ring_contains(text,"steel"))return view?"70":"60";
 if(ring_contains(text,"brace"))return bare;
 return "50";
}
static int ring_valid_size(const char *s,unsigned view){
 return ring_equal(s,"BB")||ring_equal(s,"RB")||ring_equal(s,"VS")||ring_equal(s,"50")||ring_equal(s,"60")||ring_equal(s,"70")||
   (view?ring_equal(s,"VB"):(ring_equal(s,"55")||ring_equal(s,"45")));
}
/* Remove-before-add, with per-hand independence and no per-frame reattachment. */
typedef struct {unsigned index;const char *size;int present;} RingChoice;
static int ring_choice_equal(const RingChoice*a,const RingChoice*b){
 return a->present==b->present&&(!a->present||(a->index==b->index&&ring_equal(a->size,b->size)));
}
#endif
