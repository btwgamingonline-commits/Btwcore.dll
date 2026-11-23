/* TES3MP 0.8.1 ClassicGrid: live Camera setting and native cfg persistence. */
typedef struct ViewSettingNode212 {
 struct ViewSettingNode212 *left,*parent,*right;
 unsigned char color,nil;
 NativeString category,key;
} ViewSettingNode212;
typedef struct {ViewSettingNode212 *head; size_t count;} ViewSettings212;
_Static_assert(offsetof(ViewSettingNode212,category)==0x20,"MSVC settings tree node");
_Static_assert(sizeof(ViewSettingNode212)==0x60,"MSVC settings tree value");

static int view_value212(const char *data,size_t size,GuiCfgField170 *value){
 const char *end=data+size,*at=data;
 if(size>=3&&!memcmp(data,"\xef\xbb\xbf",3))at+=3;
 int camera=0,sections=0;
 const char *insertion=0;
 *value=(GuiCfgField170){0};
 while(at<end){
  const char *tail=at;
  while(tail<end&&*tail!='\n')tail++;
  const char *p=gui_cfg_skip170(at,tail);
  if(p<tail&&*p=='['){
   if(camera)insertion=at;
   camera=gui_cfg_section175(p,tail,"[Camera]",8);
   if(camera&&++sections>1)return 0;
  }else if(camera&&tail-p>=16&&!memcmp(p,"viewing distance",16)){
   p=gui_cfg_skip170(p+16,tail);
   if(p<tail&&*p=='='){
    if(value->begin)return 0;
    const char *first=gui_cfg_skip170(p+1,tail),*last=first;
    while(last<tail&&*last!='#')last++;
    while(last>first&&gui_cfg_space170(last[-1]))last--;
    *value=(GuiCfgField170){first,last};
   }
  }
  at=tail<end?tail+1:end;
 }
 if(value->begin)return 1;
 if(camera)insertion=end;
 *value=(GuiCfgField170){insertion?insertion:end,insertion?insertion:end};
 return insertion?2:3;
}

static int view_save212(int distance){
 if(!gui_cfg_paths170())return 0;
 DWORD length=0;
 char *data=gui_cfg_load170(&length);
 if(!data)return 0;
 GuiCfgField170 value;
 int mode=view_value212(data,length,&value),ok=0;
 if(mode){
  const char *eol="\n";
  for(DWORD i=1;i<length;i++)if(data[i-1]=='\r'&&data[i]=='\n'){eol="\r\n";break;}
  char line[64];
  int n;
  if(mode==1)n=_snprintf(line,sizeof(line),"%d",distance);
  else{
   const char *prefix=value.begin>data&&value.begin[-1]!='\n'?eol:"";
   n=_snprintf(line,sizeof(line),"%s%s%sviewing distance = %d%s",
               prefix,mode==3?"[Camera]":"",mode==3?eol:"",distance,eol);
  }
  HANDLE f=CreateFileW(guiCfg170.temporary,0x40000000u,0,0,2u,FILE_ATTRIBUTE_NORMAL,0);
  if(f!=INVALID_HANDLE_VALUE){
   ok=n>0&&n<(int)sizeof(line)&&gui_cfg_write_bytes170(f,data,(size_t)(value.begin-data))&&
      gui_cfg_write_bytes170(f,line,(size_t)n)&&
      gui_cfg_write_bytes170(f,value.end,(size_t)(data+length-value.end))&&FlushFileBuffers(f);
   CloseHandle(f);
   /* Keep external changes made after the first read. */
   if(ok){
    DWORD currentLength=0;
    char *current=gui_cfg_load170(&currentLength);
    ok=current&&currentLength==length&&!memcmp(current,data,length);
    if(current)HeapFree(GetProcessHeap(),0,current);
   }
   if(ok)ok=MoveFileExW(guiCfg170.temporary,guiCfg170.path,1u|8u)!=0;
   if(!ok)DeleteFileW(guiCfg170.temporary);
  }
 }
 HeapFree(GetProcessHeap(),0,data);
 return ok;
}

static const unsigned viewStartup212=0x3a6adu,viewRuntime212=0x409e9u;
static int viewNative212;

static void view_probe212(void){
 static const unsigned char getter[]={0x4c,0x8b,0xdc,0x48,0x81,0xec,0x88,0x01,0,0};
 static const unsigned char worldForward[]={0x48,0x8b,0x89,0x60,0x0b,0,0,0xe9,0x44,0x17,0xdd,0xff};
 static const unsigned char renderer[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54};
 static const unsigned char startup[]={0xc7,0x87,0x84,0x01,0,0,0,0,0x7a,0x45,0x0f,0x57,0xc0};
 static const unsigned char runtime[]={0x41,0xc7,0x87,0x84,0x01,0,0,0,0,0x7a,0x45,0x0f,0x57,0xc0};
 static const unsigned char refresh[]={0x49,0x8b,0xcf,0xe8,0x6a,0x2c,0,0};
 viewNative212=guiSetFloat181&&sig_at(0x4a9810u,getter,sizeof(getter))&&
   sig_at(0x26ef90u,worldForward,sizeof(worldForward))&&sig_at(0x406e0u,renderer,sizeof(renderer))&&
   sig_at(viewStartup212,startup,sizeof(startup))&&sig_at(viewRuntime212,runtime,sizeof(runtime))&&
   sig_at(0x40afeu,refresh,sizeof(refresh))&&
   readable(host+0x7b7268u+0x3f0u,sizeof(void*))&&*(void**)(host+0x7b7268u+0x3f0u)==host+0x26ef90u;
}

static int view_apply212(void *world,float distance){
 unsigned char *startup=host+viewStartup212+6,*runtime=host+viewRuntime212+7;
 DWORD oldStartup,oldRuntime,ignored;
 if(!readable((char*)world+0xb60u,sizeof(void*))||
    !readable(*(void**)((char*)world+0xb60u),sizeof(void*)))return 0;
 /* ClassicGrid replaced both native setting reads with literal 4000. The
    normal engine refresh still runs fog and camera/projection updates. */
 if(!VirtualProtect(startup,4,PAGE_EXECUTE_READWRITE,&oldStartup))return 0;
 if(!VirtualProtect(runtime,4,PAGE_EXECUTE_READWRITE,&oldRuntime)){
  VirtualProtect(startup,4,oldStartup,&ignored);
  return 0;
 }
 memcpy(startup,&distance,4);memcpy(runtime,&distance,4);
 VirtualProtect(startup,4,oldStartup,&ignored);VirtualProtect(runtime,4,oldRuntime,&ignored);
 FlushInstructionCache(GetCurrentProcess(),startup,4);FlushInstructionCache(GetCurrentProcess(),runtime,4);
 /* The renderer only iterates this const set. Use a single isolated setting
    without clearing unrelated pending stock settings. */
 ViewSettingNode212 sentinel={0},setting={0};
 sentinel.left=sentinel.parent=sentinel.right=&setting;sentinel.color=sentinel.nil=1;
 setting.left=setting.parent=setting.right=&sentinel;setting.color=1;
 setting.category=borrowed("Camera");setting.key=borrowed("viewing distance");
 const ViewSettings212 changes={&sentinel,1};
 ((void(*)(void*,const ViewSettings212*))(host+0x26ef90u))(world,&changes);
 return 1;
}

static float view_native_value212(void){
 NativeString key=borrowed("viewing distance"),category=borrowed("Camera");
 return ((float(*)(const NativeString*,const NativeString*))(host+0x4a9810u))(&key,&category);
}

static void view_initialize212(void){
 if(viewNative212!=1)return;
 void *world=current_world();
 if(!world)return;
 float distance=view_native_value212();
 if(!(distance>=1.f&&distance<=1000000.f))return;
 if(view_apply212(world,(float)gui_cfg_clamp170((int)distance,2048,163840)))viewNative212=2;
}

int BTWViewDistance212(int direction,int repeat){
 if(!enabled||!BTWCore_IsReady()||!uiThread||uiThread!=GetCurrentThreadId()||!viewNative212)return 0;
 void *world=current_world();
 if(!world||is_modal(input_instance()))return 0;
 if(repeat)return 1;
 float present=view_native_value212();
 if(!(present>=1.f&&present<=1000000.f))return 1;
 int next=gui_cfg_clamp170((int)present+(direction<0?-4096:4096),2048,163840);
 if(!view_save212(next)){log_line("VIEW212: settings.cfg write failed");return 1;}
 NativeString key=borrowed("viewing distance"),category=borrowed("Camera");
 guiSetFloat181(&key,&category,(float)next);
 if(!view_apply212(world,(float)next)){log_line("VIEW212: renderer update failed");return 1;}
 viewNative212=2;
 char message[64];
 _snprintf(message,sizeof(message),"VIEW212: viewing distance = %d",next);
 log_line(message);
 return 1;
}
