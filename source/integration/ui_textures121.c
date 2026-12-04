#include "ui_textures121.h"
#include "../skills/win_min.h"
/* MyGUI 3.4.1 MSVC ABI. TES3MP 0.8.1 manual textures bypass ImageManager's
 * Data Files VFS. Register before Gui::initialise creates any skin widgets.
 * Native RenderManager owns all textures until its normal platform shutdown.
 * No per-frame allocation, file access, copying or destruction of live images.
 */
typedef struct {union {char small[16];char *heap;} data;uint64_t size,capacity;} UI121String;
typedef struct {const char *name;int width,height;const unsigned char *pixels;size_t bytes;} UI121Image;
_Static_assert(sizeof(UI121String)==32,"MSVC release string");
#include "ui_pixels121.h"
static void *ui121_manager;
static unsigned ui121_next;
static int ui121_failed;
static DWORD ui121_owner;
static int ui121_unpack(unsigned char *dst,size_t capacity,const unsigned char *src,size_t size){
 size_t i=0,o=0;
 while(i<size){unsigned token=src[i++],count=(token&127u)+1u;size_t n=(size_t)count*4u;
  if(n>capacity-o)return 0;
  if(token&128u){if(size-i<4)return 0;for(unsigned j=0;j<count;j++)memcpy(dst+o+4u*j,src+i,4);i+=4;}
  else{if(n>size-i)return 0;memcpy(dst+o,src+i,n);i+=n;}
  o+=n;
 }
 return o==capacity;
}
int BTWUITextures121_Initialize(void){
 if(ui121_failed)return 0;
 DWORD thread=GetCurrentThreadId();if(ui121_owner&&thread!=ui121_owner)return 0;
 HMODULE dll=GetModuleHandleW(L"MyGUIEngine.dll");unsigned char *host=GetModuleHandleW(0);
 if(!dll||!host)return 0;
 void *(*instance)(void)=0;FARPROC fp=GetProcAddress(dll,"?getInstancePtr@RenderManager@MyGUI@@SAPEAV12@XZ");
 memcpy(&instance,&fp,sizeof(instance));if(!instance)return 0;
 void *manager=instance();if(!manager)return 0;
 if(ui121_manager){return manager==ui121_manager&&ui121_next==UI121_COUNT;}
 void **vt=*(void ***)manager;
 /* Exact pinned EXE RTTI primary vtable, not MyGUI's second render-target base. */
 if(vt!=(void **)(host+0x7efb68u)||vt[3]!=host+0x5ebf60u){ui121_failed=1;return 0;}
 ui121_owner=thread;ui121_manager=manager;
 void *(*create)(void *,const UI121String *)=0;memcpy(&create,vt+3,sizeof(create));
 for(;ui121_next<UI121_COUNT;ui121_next++){
  const UI121Image *im=ui121_images+ui121_next;UI121String name={0};
  name.size=strlen(im->name);name.capacity=name.size>15?name.size:15;
  if(name.size>15)name.data.heap=(char*)im->name;else memcpy(name.data.small,im->name,(size_t)name.size+1);
  void *texture=create(manager,&name);if(!texture){ui121_failed=1;return 0;}
  void **tv=*(void ***)texture;
  if(tv!=(void **)(host+0x7e15f0u)||tv[2]!=host+0x52bcd0u||tv[8]!=host+0x52c150u||tv[9]!=host+0x52c490u){ui121_failed=1;return 0;}
  void (*manual)(void *,int,int,int,int)=0;void *(*lock)(void *,int)=0;void (*unlock)(void *)=0;
  memcpy(&manual,tv+2,sizeof(manual));memcpy(&lock,tv+8,sizeof(lock));memcpy(&unlock,tv+9,sizeof(unlock));
  manual(texture,im->width,im->height,1,4);/* Static; R8G8B8A8. Both enum wrappers are four bytes. */
  unsigned char *data=lock(texture,16);/* Write; OSG upload owns vertical flip. */
  if(!data){ui121_failed=1;return 0;}
  int ok=ui121_unpack(data,(size_t)im->width*(size_t)im->height*4u,im->pixels,im->bytes);
  unlock(texture);if(!ok){ui121_failed=1;return 0;}
 }
 return 1;
}
