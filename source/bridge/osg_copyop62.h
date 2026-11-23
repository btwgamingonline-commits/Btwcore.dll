#ifndef BTW_OSG_COPYOP62_H
#define BTW_OSG_COPYOP62_H
/* osg3.6.5 Win64 CopyOp is polymorphic: vptr at0, CopyFlags at8,
 * sizeof16. Never pass &unsigned flags as AEBVCopyOp. Construct/destroy
 * with the actual provider DLL, including in renderer regression adapters. */
typedef struct __attribute__((aligned(16))) {void *vptr;unsigned flags,pad;} BtwCopyOp62;
typedef char BtwCopyOpSize62[(sizeof(BtwCopyOp62)==16&&__builtin_offsetof(BtwCopyOp62,flags)==8)?1:-1];
typedef void *(*BtwOsgClone62)(const void*,const void*);
static void (*btwCopyCtor62)(void*,unsigned);
static void (*btwCopyDtor62)(void*);
static int btw_copyop_resolve62(HMODULE osg){
 FARPROC c=GetProcAddress(osg,"??0CopyOp@osg@@QEAA@I@Z");
 FARPROC d=GetProcAddress(osg,"??1CopyOp@osg@@UEAA@XZ");
 memcpy(&btwCopyCtor62,&c,sizeof(c));memcpy(&btwCopyDtor62,&d,sizeof(d));
 return btwCopyCtor62&&btwCopyDtor62;
}
static void *btw_osg_clone62(BtwOsgClone62 fn,const void *object){
 if(!fn||!object||!btwCopyCtor62||!btwCopyDtor62)return 0;
 BtwCopyOp62 op;memset(&op,0,sizeof(op));btwCopyCtor62(&op,0u);
 void *result=fn(object,&op);btwCopyDtor62(&op);return result;
}
#endif
