#ifndef BTW_GUI_CFG170_H
#define BTW_GUI_CFG170_H

/* Geometry is stored as fractions of the GUI viewport. The order of the
 * first four entries is the native WindowManager order. */
DWORD GetLastError(void);
BOOL FlushFileBuffers(HANDLE);
BOOL MoveFileExW(const wchar_t*,const wchar_t*,DWORD);
BOOL DeleteFileW(const wchar_t*);

enum { GUI_INVENTORY, GUI_MAP, GUI_SPELLS, GUI_STATS, GUI_SPELLFORGE, GUI_WINDOW_COUNT };
enum { GUI_STOCK_WINDOW_COUNT = GUI_SPELLFORGE };
#define GUI_CFG_UNIT 1000000
#define GUI_CFG_LIMIT (256u*1024u)
#include "../integration/gui_preferences175.h"
static const char *const guiCfgNames170[]={"inventory","map","spells","stats","spellforge"};
static const char *const guiCfgPrefNames175[]={"btw quick access visible","btw chat tabs expanded","btw emoji picker open"};
#define GUI_PREF_BIT175(i) (1u<<(GUI_WINDOW_COUNT+(i)))

typedef struct { const char *begin,*end; } GuiCfgField170;
typedef struct { GuiCfgField170 field; int value,present; } GuiCfgDiskPref175;
typedef struct {
 Rect value, maximized;
 GuiCfgField170 fields[4];
 unsigned mask,maximizedMask;
} GuiCfgDiskWindow170;
typedef struct {
 GuiCfgDiskWindow170 windows[GUI_WINDOW_COUNT];
 GuiCfgDiskPref175 prefs[GUI_PREF_COUNT];
 const char *insertAt,*insertGui;
} GuiCfgDisk170;
typedef struct {
 Rect desired,saved,maximized,observed;
 void *widget;
 int ready,hasFile,hasMaximized,apply,viewWidth,viewHeight;
} GuiCfgWindow170;
typedef struct { int desired,saved,hasFile,ready; } GuiCfgPref175;

/* WIN32_FILE_ATTRIBUTE_DATA uses nine DWORDs, including three FILETIMEs. */
typedef struct {
 DWORD attributes,created[2],accessed[2],written[2],sizeHigh,sizeLow;
} GuiCfgFileInfo;
BOOL WINAPI GetFileAttributesExW(const wchar_t*,int,GuiCfgFileInfo*);
_Static_assert(sizeof(GuiCfgFileInfo)==36,"Win64 file attribute layout");

static struct {
 GuiCfgWindow170 windows[GUI_WINDOW_COUNT];
 GuiCfgPref175 prefs[GUI_PREF_COUNT];
 unsigned dirty,written;
 ULONGLONG readAt,saveAt,verifyContentsAt;
 GuiCfgFileInfo lastFile;
 wchar_t path[MAX_PATH],temporary[MAX_PATH];
} guiCfg170;

static int gui_cfg_equal170(Rect a,Rect b){
 return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h;
}
static int gui_cfg_space170(char c){return c==' '||c=='\t'||c=='\r';}
static const char *gui_cfg_skip170(const char *p,const char *end){
 while(p<end&&gui_cfg_space170(*p))p++;
 return p;
}
static int gui_cfg_fraction170(const char *p,const char *end,int *value){
 int negative=p<end&&*p=='-';
 if(negative)p++;
 int digits=0,whole=0,fraction=0,place=GUI_CFG_UNIT;
 while(p<end&&*p>='0'&&*p<='9'){
  digits=1;whole=whole*10+(*p++-'0');
  if(whole>4)return 0;
 }
 if(p<end&&*p=='.'){
  p++;
  while(p<end&&*p>='0'&&*p<='9'){
   digits=1;place/=10;fraction+=(*p++-'0')*place;
  }
 }
 if(!digits||p!=end)return 0;
 *value=(whole*GUI_CFG_UNIT+fraction)*(negative?-1:1);
 return 1;
}
static int *gui_cfg_component170(Rect *r,int component){
 switch(component){
 case 0:return &r->x;
 case 1:return &r->y;
 case 2:return &r->w;
 default:return &r->h;
 }
}
static void gui_cfg_parse_line170(GuiCfgDisk170 *disk,const char *p,const char *end){
 const char *equals=p;
 while(equals<end&&*equals!='=')equals++;
 if(equals==end)return;
 const char *keyEnd=equals;
 while(keyEnd>p&&gui_cfg_space170(keyEnd[-1]))keyEnd--;
 const char *value=gui_cfg_skip170(equals+1,end),*valueEnd=value;
 while(valueEnd<end&&!gui_cfg_space170(*valueEnd)&&*valueEnd!='#')valueEnd++;
 const char *rest=gui_cfg_skip170(valueEnd,end);
 if(rest<end&&*rest!='#')return;
 for(int i=0;i<GUI_WINDOW_COUNT;i++){
  size_t n=strlen(guiCfgNames170[i]);
  if(keyEnd-p<(int)n+2||memcmp(p,guiCfgNames170[i],n)||p[n]!=' ')continue;
  const char *suffix=p+n+1;
  int maximized=keyEnd-suffix==11&&!memcmp(suffix,"maximized ",10);
  if(maximized)suffix+=10;
  if(keyEnd-suffix!=1)return;
  int field=0;
  for(;field<4;field++)if(*suffix=="xywh"[field])break;
  if(field==4)return;
  GuiCfgDiskWindow170 *window=&disk->windows[i];
  unsigned *mask=maximized?&window->maximizedMask:&window->mask;
  unsigned bit=1u<<field;
  if(*mask&bit){*mask|=16;return;}
  if(!gui_cfg_fraction170(value,valueEnd,gui_cfg_component170(maximized?&window->maximized:&window->value,field))){
   *mask|=16;
   return;
  }
  *mask|=bit;
  if(!maximized)window->fields[field]=(GuiCfgField170){value,valueEnd};
  return;
 }
}
static void gui_cfg_parse_pref175(GuiCfgDisk170 *disk,const char *p,const char *end){
 const char *equals=p;
 while(equals<end&&*equals!='=')equals++;
 if(equals==end)return;
 const char *keyEnd=equals;
 while(keyEnd>p&&gui_cfg_space170(keyEnd[-1]))keyEnd--;
 for(int i=0;i<GUI_PREF_COUNT;i++){
  size_t n=strlen(guiCfgPrefNames175[i]);
  if((size_t)(keyEnd-p)!=n||memcmp(p,guiCfgPrefNames175[i],n))continue;
  GuiCfgDiskPref175 *pref=&disk->prefs[i];
  const char *value=gui_cfg_skip170(equals+1,end),*tail=value;
  while(tail<end&&!gui_cfg_space170(*tail)&&*tail!='#')tail++;
  const char *rest=gui_cfg_skip170(tail,end);
  if(pref->present||(rest<end&&*rest!='#')){pref->present=-1;return;}
  if(tail-value==4&&!memcmp(value,"true",4))pref->value=1;
  else if(tail-value==5&&!memcmp(value,"false",5))pref->value=0;
  else{pref->present=-1;return;}
  pref->field=(GuiCfgField170){value,tail};pref->present=1;return;
 }
}
static int gui_cfg_section175(const char *p,const char *tail,const char *name,size_t n){
 if((size_t)(tail-p)<n||memcmp(p,name,n))return 0;
 const char *rest=gui_cfg_skip170(p+n,tail);
 return rest==tail||*rest=='#';
}
static void gui_cfg_parse170(const char *data,size_t size,GuiCfgDisk170 *disk){
 *disk=(GuiCfgDisk170){0};
 const char *p=data,*end=data+size;
 int inWindows=0,inGui=0;
 if(size>=3&&(unsigned char)p[0]==0xef&&(unsigned char)p[1]==0xbb&&(unsigned char)p[2]==0xbf)p+=3;
 while(p<end){
  const char *line=p,*tail=p;
  while(tail<end&&*tail!='\n')tail++;
  p=gui_cfg_skip170(p,tail);
  if(p<tail&&*p=='['){
   if(inWindows)disk->insertAt=line;
   if(inGui)disk->insertGui=line;
   inWindows=gui_cfg_section175(p,tail,"[Windows]",9);
   inGui=gui_cfg_section175(p,tail,"[GUI]",5);
  }else if(inWindows)gui_cfg_parse_line170(disk,p,tail);
  else if(inGui)gui_cfg_parse_pref175(disk,p,tail);
  p=tail<end?tail+1:end;
 }
 if(inWindows)disk->insertAt=end;
 if(inGui)disk->insertGui=end;
}
static int gui_cfg_valid170(Rect r,unsigned mask){return mask==15&&r.w>0&&r.h>0;}
static int gui_cfg_clamp170(int v,int low,int high){
 if(v<low)return low;
 return v>high?high:v;
}
static Rect gui_cfg_pixels170(Rect r,int vw,int vh){
 return (Rect){(int)((int64_t)r.x*vw/GUI_CFG_UNIT),(int)((int64_t)r.y*vh/GUI_CFG_UNIT),
               (int)((int64_t)r.w*vw/GUI_CFG_UNIT),(int)((int64_t)r.h*vh/GUI_CFG_UNIT)};
}
static Rect gui_cfg_fitted170(Rect r,int vw,int vh,int minWidth,int minHeight){
 /* Rounded conversion avoids losing a pixel after normalize/save/reopen. */
 r.w=gui_cfg_clamp170((int)(((int64_t)r.w*vw+GUI_CFG_UNIT/2)/GUI_CFG_UNIT),minWidth,vw);
 r.h=gui_cfg_clamp170((int)(((int64_t)r.h*vh+GUI_CFG_UNIT/2)/GUI_CFG_UNIT),minHeight,vh);
 r.x=gui_cfg_clamp170((int)(((int64_t)r.x*vw+GUI_CFG_UNIT/2)/GUI_CFG_UNIT),0,vw-r.w);
 r.y=gui_cfg_clamp170((int)(((int64_t)r.y*vh+GUI_CFG_UNIT/2)/GUI_CFG_UNIT),0,vh-r.h);
 return r;
}
static Rect gui_cfg_normalized170(Rect r,int vw,int vh){
 return (Rect){(int)((int64_t)r.x*GUI_CFG_UNIT/vw),(int)((int64_t)r.y*GUI_CFG_UNIT/vh),
               (int)((int64_t)r.w*GUI_CFG_UNIT/vw),(int)((int64_t)r.h*GUI_CFG_UNIT/vh)};
}
static int gui_cfg_paths170(void){
 if(guiCfg170.path[0])return 1;
 wchar_t path[MAX_PATH];
 DWORD n=GetModuleFileNameW(0,path,MAX_PATH);
 if(!n||n>=MAX_PATH)return 0;
 wchar_t *slash=wcsrchr(path,L'\\');
 if(!slash||slash-path>MAX_PATH-48)return 0;
 wcscpy(slash+1,L"config\\settings.cfg");
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|4u,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(file==INVALID_HANDLE_VALUE){
  DWORD error=GetLastError();
  if(error!=2&&error!=3)return 0;
  wcscpy(slash+1,L"config\\setting.cfg");
  file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|4u,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
  if(file==INVALID_HANDLE_VALUE)return 0;
 }
 CloseHandle(file);
 wcscpy(guiCfg170.path,path);wcscpy(guiCfg170.temporary,path);
 _snwprintf(guiCfg170.temporary+wcslen(path),20,L".%u.tmp",GetCurrentProcessId());
 return 1;
}
static char *gui_cfg_load170(DWORD *length){
 HANDLE file=CreateFileW(guiCfg170.path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|4u,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(file==INVALID_HANDLE_VALUE)return 0;
 DWORD size=GetFileSize(file,0),got=0;
 HANDLE heap=GetProcessHeap();
 char *data=size>0&&size<GUI_CFG_LIMIT?HeapAlloc(heap,0,size):0;
 int ok=data&&ReadFile(file,data,size,&got,0)&&got==size;
 CloseHandle(file);
 if(!ok){if(data)HeapFree(heap,0,data);return 0;}
 *length=size;return data;
}
static void gui_cfg_reload170(const GuiCfgDisk170 *disk){
 for(int i=0;i<GUI_WINDOW_COUNT;i++){
  GuiCfgWindow170 *window=&guiCfg170.windows[i];
  const GuiCfgDiskWindow170 *source=&disk->windows[i];
  window->hasMaximized=gui_cfg_valid170(source->maximized,source->maximizedMask);
  window->maximized=source->maximized;
  if(!gui_cfg_valid170(source->value,source->mask))continue;
  if(!window->hasFile||!gui_cfg_equal170(window->saved,source->value)){
   window->saved=window->desired=source->value;
   window->hasFile=window->ready=window->apply=1;
   guiCfg170.dirty&=~(1u<<i);
   /* A newer external edit owns this rectangle, including at shutdown. */
   guiCfg170.written&=~(1u<<i);
  }
 }
 for(int i=0;i<GUI_PREF_COUNT;i++){
  const GuiCfgDiskPref175 *row=&disk->prefs[i];GuiCfgPref175 *pref=&guiCfg170.prefs[i];
  if(row->present!=1||(pref->hasFile&&pref->saved==row->value))continue;
  pref->desired=pref->saved=row->value;pref->hasFile=pref->ready=1;
  guiCfg170.dirty&=~GUI_PREF_BIT175(i);guiCfg170.written&=~GUI_PREF_BIT175(i);
 }
}
static int gui_cfg_write_bytes170(HANDLE file,const char *data,size_t size){
 if(!size)return 1;
 DWORD wrote=0;
 return WriteFile(file,data,(DWORD)size,&wrote,0)&&wrote==(DWORD)size;
}
static int gui_cfg_number170(HANDLE file,int value){
 int magnitude=value<0?-value:value;
 char number[32];
 int len=_snprintf(number,sizeof(number),"%s%d.%06d",value<0?"-":"",magnitude/GUI_CFG_UNIT,magnitude%GUI_CFG_UNIT);
 return len>0&&len<(int)sizeof(number)&&gui_cfg_write_bytes170(file,number,(size_t)len);
}
static int gui_cfg_bool175(HANDLE file,int value){return gui_cfg_write_bytes170(file,value?"true":"false",value?4u:5u);}
static const char *gui_cfg_eol175(const char *start,const char *end){
 for(const char *p=start;p<end;p++)if(*p=='\n')return p>start&&p[-1]=='\r'?"\r\n":"\n";
 return "\n";
}
static int gui_cfg_append_spellforge170(HANDLE file,const char *start,const char *at,const char *end){
 const char *eol=gui_cfg_eol175(start,end);
 size_t n=strlen(eol);
 if(at>start&&at[-1]!='\n'&&!gui_cfg_write_bytes170(file,eol,n))return 0;
 Rect value=guiCfg170.windows[GUI_SPELLFORGE].desired;
 for(int i=0;i<4;i++){
  char line[]="spellforge x = ";
  line[11]="xywh"[i];
  if(!gui_cfg_write_bytes170(file,line,sizeof(line)-1)||
     !gui_cfg_number170(file,*gui_cfg_component170(&value,i))||!gui_cfg_write_bytes170(file,eol,n))return 0;
 }
 return 1;
}
static int gui_cfg_append_prefs175(HANDLE file,const char *start,const char *at,const char *end,unsigned mask,int section){
 const char *eol=gui_cfg_eol175(start,end);size_t n=strlen(eol);
 if(at>start&&at[-1]!='\n'&&!gui_cfg_write_bytes170(file,eol,n))return 0;
 if(section&&(!gui_cfg_write_bytes170(file,"[GUI]",5)||!gui_cfg_write_bytes170(file,eol,n)))return 0;
 for(int i=0;i<GUI_PREF_COUNT;i++)if(mask&GUI_PREF_BIT175(i)){
  const char *name=guiCfgPrefNames175[i];
  if(!gui_cfg_write_bytes170(file,name,strlen(name))||!gui_cfg_write_bytes170(file," = ",3)||
     !gui_cfg_bool175(file,guiCfg170.prefs[i].desired)||!gui_cfg_write_bytes170(file,eol,n))return 0;
 }
 return 1;
}
static int gui_cfg_write170(const char *data,DWORD n,const GuiCfgDisk170 *disk,unsigned changes){
 HANDLE file=CreateFileW(guiCfg170.temporary,0x40000000u,0,0,2u,FILE_ATTRIBUTE_NORMAL,0);
 if(file==INVALID_HANDLE_VALUE)return 0;
 const char *p=data,*end=data+n;
 const char *insert=(changes&(1u<<GUI_SPELLFORGE))&&!disk->windows[GUI_SPELLFORGE].mask?disk->insertAt:0;
 unsigned appendPrefs=0;
 for(int i=0;i<GUI_PREF_COUNT;i++)if(!disk->prefs[i].present)appendPrefs|=changes&GUI_PREF_BIT175(i);
 const char *insertGui=appendPrefs?(disk->insertGui?disk->insertGui:end):0;
 int ok=1;
 while(ok){
  const GuiCfgField170 *next=0;
  int value=0,boolean=0;
  for(int i=0;i<GUI_WINDOW_COUNT;i++)if(changes&(1u<<i)){
   for(int k=0;k<4;k++){
    const GuiCfgField170 *field=&disk->windows[i].fields[k];
    if(field->begin&&field->begin>=p&&(!next||field->begin<next->begin)){
     next=field;value=*gui_cfg_component170(&guiCfg170.windows[i].desired,k);
    }
   }
  }
  for(int i=0;i<GUI_PREF_COUNT;i++)if(changes&GUI_PREF_BIT175(i)){
   const GuiCfgField170 *field=&disk->prefs[i].field;
   if(field->begin&&field->begin>=p&&(!next||field->begin<next->begin)){
    next=field;value=guiCfg170.prefs[i].desired;boolean=1;
   }
  }
  if(insert&&(!insertGui||insert<=insertGui)&&(!next||insert<=next->begin)){
   ok=gui_cfg_write_bytes170(file,p,(size_t)(insert-p))&&gui_cfg_append_spellforge170(file,data,insert,end);
   p=insert;insert=0;
  }else if(insertGui&&(!next||insertGui<=next->begin)){
   ok=gui_cfg_write_bytes170(file,p,(size_t)(insertGui-p))&&gui_cfg_append_prefs175(file,data,insertGui,end,appendPrefs,!disk->insertGui);
   p=insertGui;insertGui=0;
  }else if(next){
   ok=gui_cfg_write_bytes170(file,p,(size_t)(next->begin-p))&&(boolean?gui_cfg_bool175(file,value):gui_cfg_number170(file,value));
   p=next->end;
  }else{
   ok=gui_cfg_write_bytes170(file,p,(size_t)(end-p));
   break;
  }
 }
 if(ok)ok=FlushFileBuffers(file)!=0;
 CloseHandle(file);
 if(ok&&MoveFileExW(guiCfg170.temporary,guiCfg170.path,1u|8u))return 1;
 DeleteFileW(guiCfg170.temporary);
 return 0;
}
static void gui_cfg_file_tick170(ULONGLONG now,int force,int monitor){
 unsigned pending=guiCfg170.dirty|(force?guiCfg170.written:0);
 if(!monitor&&!pending)return;
 int save=pending&&(force||now>=guiCfg170.saveAt);
 if(!save&&(force||now<guiCfg170.readAt))return;
 guiCfg170.readAt=now+350;
 if(!gui_cfg_paths170()){if(save)guiCfg170.saveAt=now+500;return;}
 GuiCfgFileInfo info;
 int stamped=GetFileAttributesExW(guiCfg170.path,0,&info)!=0;
 if(!save&&stamped&&now<guiCfg170.verifyContentsAt){
  const GuiCfgFileInfo *last=&guiCfg170.lastFile;
  if(info.sizeHigh==last->sizeHigh&&info.sizeLow==last->sizeLow&&
     !memcmp(info.created,last->created,sizeof(info.created))&&
     !memcmp(info.written,last->written,sizeof(info.written)))return;
 }
 DWORD n=0;char *data=gui_cfg_load170(&n);
 if(!data){guiCfg170.verifyContentsAt=0;if(save)guiCfg170.saveAt=now+500;return;}
 if(stamped)guiCfg170.lastFile=info;
 /* A periodic reread also observes editors that explicitly preserve timestamps.
    Pending writes always merge with fresh bytes, including final shutdown. */
 guiCfg170.verifyContentsAt=stamped?now+30000:0;
 GuiCfgDisk170 disk;
 gui_cfg_parse170(data,n,&disk);
 if(!force)gui_cfg_reload170(&disk);
 if(save){
  unsigned changes=0,accepted=0;
  pending=guiCfg170.dirty|(force?guiCfg170.written:0);
  for(int i=0;i<GUI_WINDOW_COUNT;i++)if(pending&(1u<<i)){
   GuiCfgDiskWindow170 *source=&disk.windows[i];
   if(gui_cfg_valid170(source->value,source->mask)){
    accepted|=1u<<i;
    if(!gui_cfg_equal170(source->value,guiCfg170.windows[i].desired))changes|=1u<<i;
   }else if(i==GUI_SPELLFORGE&&!source->mask&&disk.insertAt){
    accepted|=1u<<i;changes|=1u<<i;
   }
  }
  for(int i=0;i<GUI_PREF_COUNT;i++)if(pending&GUI_PREF_BIT175(i)){
   const GuiCfgDiskPref175 *row=&disk.prefs[i];
   if(row->present<0)continue;
   accepted|=GUI_PREF_BIT175(i);
   if(!row->present||row->value!=guiCfg170.prefs[i].desired)changes|=GUI_PREF_BIT175(i);
  }
  if(!changes||gui_cfg_write170(data,n,&disk,changes)){
   for(int i=0;i<GUI_WINDOW_COUNT;i++)if(accepted&(1u<<i)){
    GuiCfgWindow170 *window=&guiCfg170.windows[i];
    window->saved=window->desired;window->hasFile=1;
   }
   for(int i=0;i<GUI_PREF_COUNT;i++)if(accepted&GUI_PREF_BIT175(i)){
    GuiCfgPref175 *pref=&guiCfg170.prefs[i];pref->saved=pref->desired;pref->hasFile=1;
   }
   guiCfg170.written|=accepted;
   guiCfg170.dirty&=~accepted;
  }
  guiCfg170.saveAt=now+500;
 }
 HeapFree(GetProcessHeap(),0,data);
}
static void gui_cfg_pref_change175(int id,int value,ULONGLONG now){
 GuiCfgPref175 *pref=&guiCfg170.prefs[id];
 pref->desired=value!=0;pref->ready=1;
 guiCfg170.dirty|=GUI_PREF_BIT175(id);guiCfg170.saveAt=now+250;
}
static int gui_cfg_near170(Rect a,Rect b){
 return a.x-b.x>=-1&&a.x-b.x<=1&&a.y-b.y>=-1&&a.y-b.y<=1&&
        a.w-b.w>=-1&&a.w-b.w<=1&&a.h-b.h>=-1&&a.h-b.h<=1;
}
/* Only native window-coordinate input can change the saved map rectangle.
 * Reconnect, load, and pin/layout changes can move the native widget too. */
static int gui_cfg_coord_changed183(int id,Rect r,int vw,int vh,ULONGLONG now){
 GuiCfgWindow170 *map=&guiCfg170.windows[id];
 if(vw<40||vh<40||r.w<40||r.h<40||
    (map->hasMaximized&&gui_cfg_near170(r,gui_cfg_pixels170(map->maximized,vw,vh))))return 0;
 Rect next=gui_cfg_normalized170(r,vw,vh);
 if(map->ready&&gui_cfg_equal170(next,map->desired))return 0;
 map->desired=next;map->ready=1;
 guiCfg170.dirty|=1u<<id;guiCfg170.saveAt=now+250;
 return 1;
}
static void gui_cfg_restore183(int id,void *widget,int vw,int vh){
 GuiCfgWindow170 *map=&guiCfg170.windows[id];
 if(!map->ready||!widget||vw<40||vh<40)return;
 const Rect *coord=get_coord((char*)widget+8);
 if(!coord||(map->hasMaximized&&gui_cfg_near170(*coord,gui_cfg_pixels170(map->maximized,vw,vh))))return;
 Rect fitted=gui_cfg_fitted170(map->desired,vw,vh,40,40);
 if(!gui_cfg_equal170(*coord,fitted))rect_set(widget,fitted);
}
static void gui_cfg_observe170(int id,void *widget,int vw,int vh,ULONGLONG now){
 GuiCfgWindow170 *window=&guiCfg170.windows[id];
 if(!widget){window->widget=0;return;}
 const Rect *coord=get_coord((char*)widget+8);
 if(!coord)return;
 Rect r=*coord;
 int changedView=window->viewWidth!=vw||window->viewHeight!=vh||widget!=window->widget;
 int maximized=window->hasMaximized&&gui_cfg_near170(r,gui_cfg_pixels170(window->maximized,vw,vh));
 if(!maximized&&window->ready&&(window->apply||changedView)){
  Rect fitted=gui_cfg_fitted170(window->desired,vw,vh,40,40);
  if(!gui_cfg_near170(r,fitted)){
   rect_set(widget,fitted);
   coord=get_coord((char*)widget+8);
   if(coord)r=*coord;
  }
  window->apply=0;
 }else if(!maximized&&!changedView&&window->hasFile&&!gui_cfg_equal170(r,window->observed)&&r.w>=40&&r.h>=40){
  window->desired=gui_cfg_normalized170(r,vw,vh);
  guiCfg170.dirty|=1u<<id;guiCfg170.saveAt=now+250;
 }
 window->observed=r;window->widget=widget;window->viewWidth=vw;window->viewHeight=vh;
}
static void gui_cfg_spellforge_changed170(Rect r,int vw,int vh,ULONGLONG now){
 GuiCfgWindow170 *window=&guiCfg170.windows[GUI_SPELLFORGE];
 window->desired=gui_cfg_normalized170(r,vw,vh);
 window->ready=1;
 guiCfg170.dirty|=1u<<GUI_SPELLFORGE;guiCfg170.saveAt=now+250;
}
#endif
