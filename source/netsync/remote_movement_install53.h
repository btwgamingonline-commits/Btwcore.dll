#ifndef BTW_NETSYNC_REMOTE_MOVEMENT_INSTALL53_H
#define BTW_NETSYNC_REMOTE_MOVEMENT_INSTALL53_H
/* One owner per patch site. Weather's Birds hook at 0x28091d still calls the
 * real renderer ENTRY; our hook passes every non-DedicatedPlayer through.
 * Trampolines copy COMPLETE, position-independent instructions only. Each
 * has registered x64 unwind data before any native byte is changed. */
typedef struct {unsigned begin,end,unwind;} NetSyncRuntimeFunction;
typedef unsigned char (*NetSyncAddFunctionTableFn)(NetSyncRuntimeFunction*,DWORD,ULONGLONG);
typedef unsigned char (*NetSyncDeleteFunctionTableFn)(NetSyncRuntimeFunction*);
static int movement_signature53(void){
 static const unsigned char update[]={0x48,0x8b,0x4b,0x30,0x48,0x85,0xc9,0x74,0x08,0x0f,0x28,0xce,0xe8,0x4f,0xf1,0xff,0xff};
 static const unsigned char move[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xca,0x49,0x8b,0xd8,0xe8,0x2f,0xe2,0x26,0x00};
 static const unsigned char rotate[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x89,0x00,0x01,0x00,0x00};
 return readable(gHost+0x3df170u,sizeof(update))&&!memcmp(gHost+0x3df170u,update,sizeof(update))&&
        readable(gHost+0x3f250u,sizeof(move))&&!memcmp(gHost+0x3f250u,move,sizeof(move))&&
        readable(gHost+0x41a70u,sizeof(rotate))&&!memcmp(gHost+0x41a70u,rotate,sizeof(rotate));
}
static void movement_abs_jump53(unsigned char *p,void *destination){
 p[0]=0xff;p[1]=0x25;p[2]=p[3]=p[4]=p[5]=0;memcpy(p+6,&destination,8);
}
static void movement_continue53(unsigned char *p,void *destination){
 /* A RIP-indirect FF25 jump is a legal x64 epilogue terminator. Here the
    copied prologue's stack is still allocated, so do NOT let the unwinder
    classify our continuation as an already-restored epilogue. R11 is volatile
    and neither original renderer body reads it before its first native call. */
 p[0]=0x49;p[1]=0xbb;memcpy(p+2,&destination,8);p[10]=0x41;p[11]=0xff;p[12]=0xe3;
}
static int install_hook(void){
 if(!movement_signature53())return 0;
 HMODULE kernel=GetModuleHandleW(L"kernel32.dll");if(!kernel)return 0;
 NetSyncAddFunctionTableFn add=0;NetSyncDeleteFunctionTableFn remove=0;
 FARPROC proc=GetProcAddress(kernel,"RtlAddFunctionTable");memcpy(&add,&proc,sizeof(add));
 proc=GetProcAddress(kernel,"RtlDeleteFunctionTable");memcpy(&remove,&proc,sizeof(remove));
 if(!add||!remove)return 0;
 unsigned char *page=0;uintptr_t center=(uintptr_t)(gHost+0x3f250u)&~(uintptr_t)0xffff;
 for(uintptr_t distance=0x10000;distance<0x60000000ull&&!page;distance+=0x10000){
  for(unsigned side=0;side<2;side++){
   if(side&&center<distance)continue;
   uintptr_t address=side?center-distance:center+distance;
   page=(unsigned char*)VirtualAlloc((void*)address,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
   if(page)break;
  }
 }
 if(!page)return 0;
 movement_abs_jump53(page,(void*)&netsync_render_move_hook);
 movement_abs_jump53(page+16,(void*)&netsync_render_rotate_hook);
 movement_abs_jump53(page+32,(void*)&netsync_update_hook);
 memcpy(page+64,gHost+0x3f250u,6);movement_continue53(page+70,gHost+0x3f256u);
 memcpy(page+96,gHost+0x41a70u,5);movement_continue53(page+101,gHost+0x41a75u);
 /* move: PUSH RBX ends+2, ALLOC_SMALL(32) ends+6.
    rotate: SAVE_NONVOL RBX at [entry RSP+8] ends+5; RSP unchanged. */
 static const unsigned char unwind[]={1,6,2,0,6,0x32,2,0x30,1,5,2,0,5,0x34,1,0};
 memcpy(page+128,unwind,sizeof(unwind));
 NetSyncRuntimeFunction *table=(NetSyncRuntimeFunction*)(page+160);
 table[0]=(NetSyncRuntimeFunction){64,83,128};table[1]=(NetSyncRuntimeFunction){96,114,136};
 if(!FlushInstructionCache(GetCurrentProcess(),page,184)){VirtualFree(page,0,0x8000u);return 0;}
 if(!add(table,2,(ULONGLONG)(uintptr_t)page)){VirtualFree(page,0,0x8000u);return 0;}
 unsigned char *targets[3]={gHost+0x3f250u,gHost+0x41a70u,gHost+0x3df17cu};
 unsigned sizes[3]={6,5,5},old[3]={0};unsigned protectedCount=0;
 for(;protectedCount<3;protectedCount++)if(!VirtualProtect(targets[protectedCount],sizes[protectedCount],PAGE_EXECUTE_READWRITE,&old[protectedCount]))break;
 if(protectedCount!=3){
  for(unsigned i=0;i<protectedCount;i++){DWORD ignored;VirtualProtect(targets[i],sizes[i],old[i],&ignored);}
  remove(table);VirtualFree(page,0,0x8000u);return 0;
 }
 /* All failure-prone preparation is complete before the first mutation. */
 void *pointer=page+64;memcpy(&gRenderMoveOriginal,&pointer,sizeof(pointer));
 pointer=page+96;memcpy(&gRenderRotateOriginal,&pointer,sizeof(pointer));
 pointer=gHost+0x3de2d0u;memcpy(&gUpdateOriginal,&pointer,sizeof(pointer));
 for(unsigned i=0;i<3;i++){
  unsigned char patch[6]={i==2?0xe8:0xe9,0,0,0,0,0x90};
  int relative=(int)((intptr_t)(page+i*16)-(intptr_t)(targets[i]+5));
  memcpy(patch+1,&relative,4);memcpy(targets[i],patch,sizes[i]);
 }
 for(unsigned i=0;i<3;i++){DWORD ignored;VirtualProtect(targets[i],sizes[i],old[i],&ignored);FlushInstructionCache(GetCurrentProcess(),targets[i],sizes[i]);}
 return 1;
}
#endif
