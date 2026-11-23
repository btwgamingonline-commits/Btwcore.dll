/* Bounded MSVC x64 RTTI lookup. Every RVA stays in the guarded host image.
 * No fixed new EXE RVAs and no process-wide signature/heap scans. */
static unsigned qmHostSize;
static int qmImageRange(const void*p,size_t n,BYTE*base,unsigned size){uintptr_t a=(uintptr_t)p,b=(uintptr_t)base;
 return a>=b&&n<=size&&a-b<=size-n&&readable(p,n);}
static int qmHostRange(const void*p,size_t n){uintptr_t a=(uintptr_t)p,b=(uintptr_t)host;
 return a>=b&&n<=qmHostSize&&a-b<=qmHostSize-n&&readable(p,n);}
static const char*qmTypeAt(void*object,BYTE*image,unsigned size){
 if(!readable(object,8))return 0;void**vt=*(void***)object;
 if((uintptr_t)vt<8||!qmImageRange((void*)((uintptr_t)vt-8),16,image,size))return 0;unsigned*col=vt[-1];
 if(!qmImageRange(col,24,image,size)||col[0]!=1||col[5]!=(unsigned)((BYTE*)col-image))return 0;
 const char*name=(const char*)image+col[3]+16;
 if(!qmImageRange(name,160,image,size))return 0;for(unsigned i=0;i<160;i++)if(!name[i])return name;return 0;
}
static const char*qmType(void*object){return qmTypeAt(object,host,qmHostSize);}
static int qmIs(void*object,const char*type){const char*s=qmType(object);return s&&!strcmp(s,type);}
static void*qmCastAt(void*object,const char*type,BYTE*image,unsigned size){
 if(!qmTypeAt(object,image,size))return 0;void**vt=*(void***)object;unsigned*col=vt[-1];
 unsigned*hier=(unsigned*)(image+col[4]);if(!qmImageRange(hier,16,image,size)||hier[2]>64)return 0;
 unsigned*base=(unsigned*)(image+hier[3]);if(!qmImageRange(base,hier[2]*4,image,size))return 0;
 for(unsigned i=0;i<hier[2];i++){
  int*desc=(int*)(image+base[i]);if(!qmImageRange(desc,24,image,size))return 0;
  const char*name=(const char*)image+(unsigned)desc[0]+16;
  if(!qmImageRange(name,160,image,size))return 0;
  unsigned n=0;while(n<160&&name[n])n++;if(n==160)return 0;
  if(!strcmp(name,type)&&desc[3]==-1&&desc[2]>=0&&desc[2]<4096)return (BYTE*)object-col[1]+desc[2];
 }return 0;
}
static void*qmCast(void*object,const char*type){return qmCastAt(object,type,host,qmHostSize);}
