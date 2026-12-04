#ifndef BTW_ATOMIC_REPLACE_REQUEST_H
#define BTW_ATOMIC_REPLACE_REQUEST_H
/* BTA1 + LE32 temporary UTF8 bytes + LE32 target UTF8 bytes + both strings.
   No arguments enter a shell. Only target.btwash20.tmp -> target is allowed. */
#define BTW_REPLACE_PATH_LIMIT 16384u
#define BTW_REPLACE_REQUEST_LIMIT (12u+2u*BTW_REPLACE_PATH_LIMIT)
typedef struct { const unsigned char *source,*target; unsigned sourceLength,targetLength; } BTWReplaceRequest;
static unsigned btw_replace_u32(const unsigned char *b){return (unsigned)b[0]|((unsigned)b[1]<<8)|((unsigned)b[2]<<16)|((unsigned)b[3]<<24);}
static int btw_replace_parse(const unsigned char *raw,size_t size,BTWReplaceRequest *out){
 static const unsigned char suffix[]=".btwash20.tmp";
 if(!raw||!out||size<12||raw[0]!='B'||raw[1]!='T'||raw[2]!='A'||raw[3]!='1')return 0;
 unsigned a=btw_replace_u32(raw+4),b=btw_replace_u32(raw+8);
 if(!a||!b||a>BTW_REPLACE_PATH_LIMIT||b>BTW_REPLACE_PATH_LIMIT||size!=12u+(size_t)a+b)return 0;
 if(a!=b+sizeof(suffix)-1)return 0;
 const unsigned char *source=raw+12,*target=source+a;
 for(unsigned i=0;i<a;i++)if(!source[i]||source[i]=='\r'||source[i]=='\n')return 0;
 for(unsigned i=0;i<b;i++)if(!target[i]||target[i]=='\r'||target[i]=='\n'||source[i]!=target[i])return 0;
 for(unsigned i=0;i<sizeof(suffix)-1;i++)if(source[b+i]!=suffix[i])return 0;
 out->source=source;out->target=target;out->sourceLength=a;out->targetLength=b;return 1;
}
#endif
