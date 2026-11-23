#ifndef BTW_CONTAINER_POLICY78_H
#define BTW_CONTAINER_POLICY78_H
/* Predicate BEFORE DragAndDrop/InventoryItemModel transfers anything. This
 * prevents a rejected deposit from first debiting local player inventory. */
void BTWSkills_ContainerDenied78(void);
typedef unsigned char(*ContainerOnDrop78)(void*,const PtrABI*,int);
static ContainerOnDrop78 containerDropOriginal78;
static unsigned containerReady78;
static int container_box78(const char*id,size_t length){
 return id&&length>=4&&(id[0]=='b'||id[0]=='B')&&(id[1]=='o'||id[1]=='O')&&
  (id[2]=='x'||id[2]=='X')&&id[3]=='_';
}
static unsigned char container_on_drop78(void*self,const PtrABI*item,int count){
 if(!containerDropOriginal78)return 0;
 if(!gInstalled)return containerDropOriginal78(self,item,count);
 if(!readable(self,0x18)||*(void**)self!=gHost+0x7ae518u)return 0;
 char*b=*(char**)((char*)self+8),*e=*(char**)((char*)self+0x10);
 if(!b||e<=b||!readable(b,sizeof(PtrABI)))return 0;
 const PtrABI*target=(const PtrABI*)b;
 if(!readable(target->mRef,0x48))return 0;
 void*cl=*(void**)((char*)target->mRef+8);
 if(!readable(cl,8))return 0;
 if(*(void**)cl!=gHost+0x7cb820u)return containerDropOriginal78(self,item,count);
 const NativeString*key=(const NativeString*)((char*)target->mRef+0x28);
 const char*id=ns_data(key);
 if(!id||!readable(id,4)||!container_box78(id,(size_t)key->size)){
  BTWSkills_ContainerDenied78();return 0;
 }
 /* Capacity, organic containers, bound items and other native rules survive. */
 return containerDropOriginal78(self,item,count);
}
static int container_install78(void){
 if(containerReady78)return 1;
 static const unsigned char pro[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x48,0x89,0x70,0x20,0x55,0x57,0x41,0x56};
 if(!readable(gHost+0x19c710,sizeof(pro))||memcmp(gHost+0x19c710,pro,sizeof(pro))||
    !readable(gHost+0x7ae518+10*8,8)||*(void**)(gHost+0x7ae518+10*8)!=gHost+0x19c710)return 0;
 void*tr=make_trampoline(gHost+0x19c710,sizeof(pro));if(!tr)return 0;
 memcpy(&containerDropOriginal78,&tr,sizeof(tr));
 if(!patch_abs_jump(gHost+0x19c710,sizeof(pro),(void*)container_on_drop78))return 0;
 containerReady78=1;return 1;
}
#endif
