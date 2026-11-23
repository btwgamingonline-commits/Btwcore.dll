#ifndef BTW_FOG_POLICY94_H
#define BTW_FOG_POLICY94_H
/* Exact atmospheric meshes only. Never match spell names, texture names,
 * arbitrary substrings, or the whole weather ID. Allocation-free load path. */
#define BTW_FOG_PATHS129(X) X("f/furn_mist256.nif") \
 X("f/furn_mist512.nif") \
 X("x/ex_waterfall_mist_01.nif") \
 X("x/ex_waterfall_mist_s_01.nif") \
 X("tew/vapourmist/vapourmist.nif") \
 X("tew/vapourmist/vapourint.nif")
#define BTW_STEAM_PATHS129(X) X("lavasteam.nif") \
 X("steam_bluegreen.nif") \
 X("steam_lavariver.nif") \
 X("f/active_akhul_steam.nif") \
 X("i/act_sotha_fabsteam.nif") \
 X("i/xact_sotha_fabsteam.nif") \
 X("x/ex_dwrv_steamstack00.nif") \
 X("x/ex_volcano_steam.nif")
#define BTW_PATH129(path) path,
static const char *const fog_meshes94[]={BTW_FOG_PATHS129(BTW_PATH129)};
static const char *const steam_meshes94[]={BTW_STEAM_PATHS129(BTW_PATH129)};
#undef BTW_PATH129
#define BTW_LENGTH129(path) | (1ull << (sizeof(path)-1u)) | (1ull << (sizeof(path)+6u))
static const unsigned long long fog_lengths129=0 BTW_FOG_PATHS129(BTW_LENGTH129);
static const unsigned long long steam_lengths129=0 BTW_STEAM_PATHS129(BTW_LENGTH129);
#undef BTW_LENGTH129
#undef BTW_FOG_PATHS129
#undef BTW_STEAM_PATHS129
static int fog_candidate129(size_t n,int fog,int steam){
 return n<64u&&(((fog?fog_lengths129:0)|(steam?steam_lengths129:0))&(1ull<<n));
}
static const unsigned fog_sites94[]={
 0x4da4eu,0x4dd4du,0x691cdu,0x69bfeu,0x6fa0au,0x70cb8u,
 0x994e4u,0x4e04bdu
};
static const unsigned fog_template_sites94[]={
 0x3e725u,0x4f739u,0xa6eadu,0xac260u,0x27b54au,
 0x314627u,0x4df629u,0x4e0403u,0x4e618du,0x5932bcu
};
static const char fog_empty94[]="meshes/btw/performance94/empty_atmosphere.nif";
static int fog_ascii94(unsigned char c){
 return c=='\\'?'/' : c>='A'&&c<='Z'?c+32:c;
}
static int fog_path94(const char *s,size_t n,const char *key){
 size_t k=strlen(key);if(n!=k)return 0;
 for(size_t i=0;i<n;++i)if(fog_ascii94((unsigned char)s[i])!=(unsigned char)key[i])return 0;
 return 1;
}
static int fog_match94(const char *s,size_t n,int fog,int steam){
 if(!s||!n||n>512u)return 0;
 if(n>=7u){int prefix=1;const char *m="meshes/";
  for(unsigned i=0;i<7u;++i)if(fog_ascii94((unsigned char)s[i])!=m[i])prefix=0;
  if(prefix){s+=7;n-=7;}}
 if(fog)for(unsigned i=0;i<sizeof(fog_meshes94)/sizeof(*fog_meshes94);++i)
  if(fog_path94(s,n,fog_meshes94[i]))return 1;
 if(steam)for(unsigned i=0;i<sizeof(steam_meshes94)/sizeof(*steam_meshes94);++i)
  if(fog_path94(s,n,steam_meshes94[i]))return 1;
 return 0;
}
#endif
