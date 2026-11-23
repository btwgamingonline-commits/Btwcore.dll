#ifndef BTW_REANIMATE_ASH77_H
#define BTW_REANIMATE_ASH77_H
/* Server lists nearby ash and its ORIGINAL record ID. Search the NPC store,
 * not the generic actor list (ash is a container), so creature ash is skipped.
 * search() is the same nonthrowing native Store lookup used for spell records.
 * RecordHelper::createNpcRecord pins ESMStore::NPC +0x580 and NPC::mFlags +0x3c.
 * World::getStore at 26a200 returns World+0x28. */
#ifndef R77_CALL
#define R77_CALL(T,R) ((T)(host+(R)))
#endif
static int r77Key(int slot,const char*field,int*out){
 char key[64];_snprintf(key,sizeof(key),"btw_r73_a%d%s",slot,field);return global(key,out);
}
static int r77ProbeAsh(float best,unsigned*ref,unsigned*mp,unsigned*flags,int found){
 int count=0;if(!global("btw_r73_ac",&count)||count<1||count>16)return found;
 static const unsigned char offset[]={0x48,0x8d,0x88,0x80,0x05,0,0,0x49,0x8b,0xd6,0xe8,0x94,0xc3,0xed,0xff};
 static const unsigned char store[]={0x48,0x8d,0x41,0x28,0xc3};
 static const unsigned char search[]={0x4c,0x8b,0xdc,0x53,0x55,0x41,0x57,0x48,0x83,0xec,0x70};
 if(!readable(host+0x41920d,sizeof(offset))||memcmp(host+0x41920d,offset,sizeof(offset))||
    memcmp(host+0x26a200,store,sizeof(store))||memcmp(host+0x2f55b0,search,sizeof(search)))return found;
 void*world=current_world();if(!world||!readable((char*)world+0x5a8,64))return found;
 for(int i=1;i<=count;i++){
  int rl,rh,ml,mh,ds,len;
  if(!r77Key(i,"rl",&rl)||!r77Key(i,"rh",&rh)||!r77Key(i,"ml",&ml)||!r77Key(i,"mh",&mh)||
     !r77Key(i,"ds",&ds)||!r77Key(i,"len",&len)||rl<0||rl>65535||rh<0||rh>65535||ml<0||ml>65535||mh<0||mh>65535||
     ds<0||ds>435600||(float)ds>best||len<1||len>192)continue;
  char id[193];int valid=1;
  for(int j=0;j<len;j+=3){char field[16];int packed=0;_snprintf(field,sizeof(field),"b%d",j/3+1);
   if(!r77Key(i,field,&packed)||packed<0||packed>16777215){valid=0;break;}
   for(int k=0;k<3&&j+k<len;k++){id[j+k]=(char)((unsigned)packed>>(8*k));if(!id[j+k])valid=0;}
  }
  if(!valid)continue;id[len]=0;NativeString key=borrowed(id);
  void*npc=R77_CALL(void*(*)(void*,const NativeString*),0x2f55b0)((char*)world+0x5a8,&key);
  if(!readable(npc,0x40))continue;unsigned f=*(unsigned char*)((char*)npc+0x3c);
  unsigned r=(unsigned)rl|((unsigned)rh<<16),m=(unsigned)ml|((unsigned)mh<<16);if(!(r|m))continue;
  best=(float)ds;*ref=r;*mp=m;*flags=f;found=1;
 }
 return found;
}
#endif
