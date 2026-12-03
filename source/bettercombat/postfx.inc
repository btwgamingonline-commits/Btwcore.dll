/* Local screen-space camera shake + lethal slow-motion postprocess.
   Hook is installed by replacing only the EXE's SDL_GL_SwapWindow IAT entry.
   No camera/physics/network state is modified. */

typedef unsigned int GLenum,GLuint,GLbitfield;
typedef int GLint,GLsizei;
typedef float GLfloat;
typedef char GLchar;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_TEXTURE_2D 0x0DE1u
#define GL_TEXTURE0 0x84C0u
#define GL_TEXTURE_MIN_FILTER 0x2801u
#define GL_TEXTURE_MAG_FILTER 0x2800u
#define GL_TEXTURE_WRAP_S 0x2802u
#define GL_TEXTURE_WRAP_T 0x2803u
#define GL_LINEAR 0x2601u
#define GL_CLAMP_TO_EDGE 0x812Fu
#define GL_RGBA 0x1908u
#define GL_UNSIGNED_BYTE 0x1401u
#define GL_VIEWPORT 0x0BA2u
#define GL_CURRENT_PROGRAM 0x8B8Du
#define GL_VERTEX_SHADER 0x8B31u
#define GL_FRAGMENT_SHADER 0x8B30u
#define GL_COMPILE_STATUS 0x8B81u
#define GL_LINK_STATUS 0x8B82u
#define GL_TRIANGLE_STRIP 0x0005u
#define GL_DEPTH_TEST 0x0B71u
#define GL_CULL_FACE 0x0B44u
#define GL_BLEND 0x0BE2u
#define GL_ZERO 0u
#define GL_ONE 1u
#define GL_SRC_ALPHA 0x0302u
#define GL_ONE_MINUS_SRC_ALPHA 0x0303u
#define GL_FUNC_ADD 0x8006u
#define GL_SCISSOR_TEST 0x0C11u
#define GL_ALL_ATTRIB_BITS 0x000fffffu
#define GL_BACK 0x0405u

typedef void *(*SDLGetProcFn)(const char *);
typedef void (*SDLGetDrawableSizeFn)(void *window,int *w,int *h);
typedef void (*SDLSwapFn)(void *window);
typedef void (*PFNGLGETINTEGERV)(GLenum,GLint*);
typedef void (*PFNGLGENTEXTURES)(GLsizei,GLuint*);
typedef void (*PFNGLDELETETEXTURES)(GLsizei,const GLuint*);
typedef void (*PFNGLBINDTEXTURE)(GLenum,GLuint);
typedef void (*PFNGLTEXPARAMETERI)(GLenum,GLenum,GLint);
typedef void (*PFNGLTEXIMAGE2D)(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);
typedef void (*PFNGLCOPYTEXSUBIMAGE2D)(GLenum,GLint,GLint,GLint,GLint,GLint,GLsizei,GLsizei);
typedef void (*PFNGLREADBUFFER)(GLenum);
typedef void (*PFNGLACTIVETEXTURE)(GLenum);
typedef void (*PFNGLENABLE)(GLenum);
typedef void (*PFNGLDISABLE)(GLenum);
typedef void (*PFNGLPUSHATTRIB)(GLbitfield);
typedef void (*PFNGLPOPATTRIB)(void);
typedef void (*PFNGLBEGIN)(GLenum);
typedef void (*PFNGLEND)(void);
typedef void (*PFNGLTEXCOORD2F)(GLfloat,GLfloat);
typedef void (*PFNGLVERTEX2F)(GLfloat,GLfloat);
typedef GLuint (*PFNGLCREATESHADER)(GLenum);
typedef void (*PFNGLSHADERSOURCE)(GLuint,GLsizei,const GLchar* const*,const GLint*);
typedef void (*PFNGLCOMPILESHADER)(GLuint);
typedef void (*PFNGLGETSHADERIV)(GLuint,GLenum,GLint*);
typedef void (*PFNGLGETSHADERINFOLOG)(GLuint,GLsizei,GLsizei*,GLchar*);
typedef void (*PFNGLDELETESHADER)(GLuint);
typedef GLuint (*PFNGLCREATEPROGRAM)(void);
typedef void (*PFNGLATTACHSHADER)(GLuint,GLuint);
typedef void (*PFNGLLINKPROGRAM)(GLuint);
typedef void (*PFNGLGETPROGRAMIV)(GLuint,GLenum,GLint*);
typedef void (*PFNGLGETPROGRAMINFOLOG)(GLuint,GLsizei,GLsizei*,GLchar*);
typedef void (*PFNGLDELETEPROGRAM)(GLuint);
typedef void (*PFNGLUSEPROGRAM)(GLuint);
typedef GLint (*PFNGLGETUNIFORMLOCATION)(GLuint,const GLchar*);
typedef void (*PFNGLUNIFORM1I)(GLint,GLint);
typedef void (*PFNGLUNIFORM1F)(GLint,GLfloat);
typedef void (*PFNGLUNIFORM2F)(GLint,GLfloat,GLfloat);
typedef void (*PFNGLVIEWPORT)(GLint,GLint,GLsizei,GLsizei);

static SDLSwapFn gSwapOriginal;
static SDLGetProcFn pSDLGetProc;
static SDLGetDrawableSizeFn pSDLGetDrawableSize;
static PFNGLGETINTEGERV pglGetIntegerv;
static PFNGLGENTEXTURES pglGenTextures;
static PFNGLDELETETEXTURES pglDeleteTextures;
static PFNGLBINDTEXTURE pglBindTexture;
static PFNGLTEXPARAMETERI pglTexParameteri;
static PFNGLTEXIMAGE2D pglTexImage2D;
static PFNGLCOPYTEXSUBIMAGE2D pglCopyTexSubImage2D;
static PFNGLREADBUFFER pglReadBuffer;
static PFNGLACTIVETEXTURE pglActiveTexture;
static PFNGLENABLE pglEnable;
static PFNGLDISABLE pglDisable;
static void (*pglBlendFuncSeparate)(GLenum,GLenum,GLenum,GLenum);
static void (*pglBlendEquation)(GLenum);
static PFNGLPUSHATTRIB pglPushAttrib;
static PFNGLPOPATTRIB pglPopAttrib;
static PFNGLBEGIN pglBegin;
static PFNGLEND pglEnd;
static PFNGLTEXCOORD2F pglTexCoord2f;
static PFNGLVERTEX2F pglVertex2f;
static PFNGLCREATESHADER pglCreateShader;
static PFNGLSHADERSOURCE pglShaderSource;
static PFNGLCOMPILESHADER pglCompileShader;
static PFNGLGETSHADERIV pglGetShaderiv;
static PFNGLGETSHADERINFOLOG pglGetShaderInfoLog;
static PFNGLDELETESHADER pglDeleteShader;
static PFNGLCREATEPROGRAM pglCreateProgram;
static PFNGLATTACHSHADER pglAttachShader;
static PFNGLLINKPROGRAM pglLinkProgram;
static PFNGLGETPROGRAMIV pglGetProgramiv;
static PFNGLGETPROGRAMINFOLOG pglGetProgramInfoLog;
static PFNGLDELETEPROGRAM pglDeleteProgram;
static PFNGLUSEPROGRAM pglUseProgram;
static PFNGLGETUNIFORMLOCATION pglGetUniformLocation;
static PFNGLUNIFORM1I pglUniform1i;
static PFNGLUNIFORM1F pglUniform1f;
static PFNGLUNIFORM2F pglUniform2f;
static PFNGLVIEWPORT pglViewport;

static GLuint gPostProgram,gPostTexture;
static int gPostW,gPostH,gPostTried,gPostReady;
static GLint gULocScene=-1,gULocFlash=-1,gULocShake=-1,gULocRoll=-1,gULocInvSize=-1,gULocStealth=-1,gULocBoss83=-1,gULocTimeVeil=-1,gULocOnlyVeil=-1;
#include "../skills/boss_policy83.h"
static volatile unsigned boss83LevelFx;static volatile ULONGLONG boss83FxAt;
void BetterCombat_Boss83(unsigned level){if(level>10)level=0;if(level!=boss83LevelFx){boss83LevelFx=level;boss83FxAt=GetTickCount64();}}
/* Local-only stealth presentation.  The TES3MP 0.8.1 renderer cannot consume
   OpenMW's .omwfx effect graph, so the graph asset is shipped as documentation
   and this bounded post-process is the runtime fallback.  Keep the transition
   on the render thread: a hard 0/1 switch is visible as a one-frame flash when
   the animation state changes. */
static volatile int gStealthFxTarget;
static volatile float gStealthFxValue;
static volatile ULONGLONG gStealthFxChangedAt;
static int gCameraShakeEnabled;
static volatile ULONGLONG gShakeStartedAt,gShakeDurationMs;
static volatile float gShakeStrengthRad;
static volatile float gShakeSeed;
static volatile ULONGLONG gFlashStartedAt,gFlashDurationMs;
static volatile float gFlashStrength;
static volatile unsigned gShakeCount,gFlashCount;

static const char *kPostVS=
"#version 120\n"
"varying vec2 vUv;\n"
"void main(){gl_Position=gl_Vertex;vUv=gl_MultiTexCoord0.xy;}\n";

/* Lethal-hit finish filter: radial blur, warm golden bloom and tint.
   The independent purple stealth presentation remains unchanged. */
static const char *kPostFS=
"#version 120\n"
"uniform sampler2D uScene;uniform float uFlash;uniform vec2 uShake;uniform float uRoll;uniform vec2 uInvSize;uniform float uStealth;uniform float uBoss83;uniform float uTimeVeil;uniform int uOnlyVeil;varying vec2 vUv;\n"
"const vec3 L=vec3(0.2126,0.7152,0.0722);\n"
"vec3 tone(vec3 c,float s){c*=1.0+0.25*s;return max(c,vec3(0.0));}\n"
"void main(){if(uOnlyVeil!=0){gl_FragColor=vec4(1.0,1.0,1.0,uTimeVeil);return;}float cr=cos(uRoll),sr=sin(uRoll);vec2 p=vUv-vec2(0.5);p=mat2(cr,-sr,sr,cr)*p;vec2 uv=vec2(0.5)+p+uShake;\n"
"float s=clamp(uFlash,0.0,1.0);vec3 base=texture2D(uScene,uv).rgb;vec3 color=base;if(s>0.0001){vec3 blur=vec3(0.0);float tw=0.0;\n"
"for(int i=0;i<6;i++){float f=float(i)/5.0;float w=1.0-0.55*f;blur+=texture2D(uScene,mix(uv,vec2(0.5),f*0.10*s)).rgb*w;tw+=w;}blur/=max(tw,0.0001);color=tone(blur,s);\n"
"vec3 bloom=vec3(0.0);float bw=0.0;for(int j=0;j<8;j++){float a=float(j)*0.78539816;vec2 o=vec2(cos(a),sin(a))*(3.0+14.0*s)*uInvSize;vec3 q=tone(texture2D(uScene,uv+o).rgb,s);float l=dot(q,L);float k=clamp((l-0.55)/0.45,0.0,2.0);bloom+=q*k;bw+=1.0;}bloom/=max(bw,1.0);float bl=dot(bloom,L);bloom=mix(bloom,vec3(bl),0.9)*vec3(1.30,0.92,0.28);color+=bloom*1.7*s;\n"
"float lum=dot(color,L);color=mix(vec3(lum),color,1.0+0.35*s);float lit=smoothstep(0.12,0.57,lum);color+=vec3(1.30,0.92,0.28)*0.10*s*lit;color=mix(color,vec3(1.18,0.92,0.42)*max(lum,0.0),0.35*s*lit);\n"
"}float st=clamp(uStealth,0.0,1.0);vec2 q=vUv-vec2(0.5);float vign=smoothstep(0.95,0.18,length(q));float edge=smoothstep(0.18,0.92,length(q));if(st>0.0001){vec2 dir=normalize(q+vec2(0.0001));vec2 px=uInvSize*dir;vec3 edgeBlur=(texture2D(uScene,uv+px*2.0).rgb+texture2D(uScene,uv-px*2.0).rgb+texture2D(uScene,uv+vec2(-px.y,px.x)*2.0).rgb+texture2D(uScene,uv-vec2(-px.y,px.x)*2.0).rgb)*0.25;float edgeMix=st*edge*0.30;color=mix(color,edgeBlur,edgeMix);float pulse=0.5+0.5*sin((vUv.x+vUv.y)*18.0+uStealth*3.0);vec3 veil=vec3(0.22,0.06,0.36);float atmosphere=st*(0.08+0.035*pulse)*(0.35+0.65*edge);color=mix(color,color*0.72+veil*0.22,st*(0.40+0.38*(1.0-vign)));color=mix(color,color*0.86+veil*0.18,atmosphere);}float danger=clamp(uBoss83,0.0,0.30)*(0.35+0.65*edge);color=mix(color,vec3(max(color.r,0.60),color.g*0.32,color.b*0.25),danger);color=mix(color,vec3(1.0),uTimeVeil);gl_FragColor=vec4(color,1.0);}\n";

static void **find_import_iat(const char *dll,const char *name){
 unsigned char *base=gHost;IMAGE_DOS_HEADER *dos=(IMAGE_DOS_HEADER*)base;
 if(!base||!readable(base,sizeof(*dos))||dos->e_magic!=IMAGE_DOS_SIGNATURE)return 0;
 IMAGE_NT_HEADERS64 *nt=(IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
 if(!readable(nt,sizeof(*nt))||nt->Signature!=IMAGE_NT_SIGNATURE)return 0;
 IMAGE_DATA_DIRECTORY dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
 if(!dir.VirtualAddress)return 0;
 IMAGE_IMPORT_DESCRIPTOR *d=(IMAGE_IMPORT_DESCRIPTOR*)(base+dir.VirtualAddress);
 for(;readable(d,sizeof(*d))&&d->Name;d++){
  const char *dn=(const char*)(base+d->Name);if(!readable(dn,2)||_stricmp(dn,dll))continue;
  IMAGE_THUNK_DATA64 *oft=(IMAGE_THUNK_DATA64*)(base+(d->OriginalFirstThunk?d->OriginalFirstThunk:d->FirstThunk));
  IMAGE_THUNK_DATA64 *ft=(IMAGE_THUNK_DATA64*)(base+d->FirstThunk);
  for(unsigned i=0;readable(&oft[i],sizeof(oft[i]))&&oft[i].u1.AddressOfData;i++){
   uint64_t v=oft[i].u1.AddressOfData;if(v&IMAGE_ORDINAL_FLAG64)continue;
   IMAGE_IMPORT_BY_NAME *ibn=(IMAGE_IMPORT_BY_NAME*)(base+(DWORD)v);
   if(readable(ibn,4)&&!strcmp(ibn->Name,name))return (void**)&ft[i].u1.Function;
  }
 }
 return 0;
}
static int patch_pointer(void **slot,void *value){DWORD old=0,tmp=0;if(!slot||!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return 0;*slot=value;VirtualProtect(slot,sizeof(void*),old,&tmp);FlushInstructionCache(GetCurrentProcess(),slot,sizeof(void*));return 1;}

#define GL_LOAD(var,type,name) do{var=(type)pSDLGetProc(name);if(!var){log_line("POSTFX: missing " name);return 0;}}while(0)
static int init_gl_api(void){
 if(gPostReady)return 1;if(gPostTried)return 0;gPostTried=1;
 HMODULE sdl=GetModuleHandleW(L"SDL2.dll");if(!sdl){log_line("POSTFX: SDL2.dll not loaded.");return 0;}
 pSDLGetProc=(SDLGetProcFn)GetProcAddress(sdl,"SDL_GL_GetProcAddress");if(!pSDLGetProc){log_line("POSTFX: SDL_GL_GetProcAddress unavailable.");return 0;}pSDLGetDrawableSize=(SDLGetDrawableSizeFn)GetProcAddress(sdl,"SDL_GL_GetDrawableSize");
 GL_LOAD(pglGetIntegerv,PFNGLGETINTEGERV,"glGetIntegerv");GL_LOAD(pglViewport,PFNGLVIEWPORT,"glViewport");GL_LOAD(pglGenTextures,PFNGLGENTEXTURES,"glGenTextures");GL_LOAD(pglDeleteTextures,PFNGLDELETETEXTURES,"glDeleteTextures");
 GL_LOAD(pglBindTexture,PFNGLBINDTEXTURE,"glBindTexture");GL_LOAD(pglTexParameteri,PFNGLTEXPARAMETERI,"glTexParameteri");GL_LOAD(pglTexImage2D,PFNGLTEXIMAGE2D,"glTexImage2D");GL_LOAD(pglCopyTexSubImage2D,PFNGLCOPYTEXSUBIMAGE2D,"glCopyTexSubImage2D");GL_LOAD(pglReadBuffer,PFNGLREADBUFFER,"glReadBuffer");
 GL_LOAD(pglActiveTexture,PFNGLACTIVETEXTURE,"glActiveTexture");GL_LOAD(pglEnable,PFNGLENABLE,"glEnable");GL_LOAD(pglDisable,PFNGLDISABLE,"glDisable");GL_LOAD(pglPushAttrib,PFNGLPUSHATTRIB,"glPushAttrib");GL_LOAD(pglPopAttrib,PFNGLPOPATTRIB,"glPopAttrib");
 pglBlendFuncSeparate=(void(*)(GLenum,GLenum,GLenum,GLenum))pSDLGetProc("glBlendFuncSeparate");
 pglBlendEquation=(void(*)(GLenum))pSDLGetProc("glBlendEquation");
 GL_LOAD(pglBegin,PFNGLBEGIN,"glBegin");GL_LOAD(pglEnd,PFNGLEND,"glEnd");GL_LOAD(pglTexCoord2f,PFNGLTEXCOORD2F,"glTexCoord2f");GL_LOAD(pglVertex2f,PFNGLVERTEX2F,"glVertex2f");
 GL_LOAD(pglCreateShader,PFNGLCREATESHADER,"glCreateShader");GL_LOAD(pglShaderSource,PFNGLSHADERSOURCE,"glShaderSource");GL_LOAD(pglCompileShader,PFNGLCOMPILESHADER,"glCompileShader");GL_LOAD(pglGetShaderiv,PFNGLGETSHADERIV,"glGetShaderiv");GL_LOAD(pglGetShaderInfoLog,PFNGLGETSHADERINFOLOG,"glGetShaderInfoLog");GL_LOAD(pglDeleteShader,PFNGLDELETESHADER,"glDeleteShader");
 GL_LOAD(pglCreateProgram,PFNGLCREATEPROGRAM,"glCreateProgram");GL_LOAD(pglAttachShader,PFNGLATTACHSHADER,"glAttachShader");GL_LOAD(pglLinkProgram,PFNGLLINKPROGRAM,"glLinkProgram");GL_LOAD(pglGetProgramiv,PFNGLGETPROGRAMIV,"glGetProgramiv");GL_LOAD(pglGetProgramInfoLog,PFNGLGETPROGRAMINFOLOG,"glGetProgramInfoLog");GL_LOAD(pglDeleteProgram,PFNGLDELETEPROGRAM,"glDeleteProgram");GL_LOAD(pglUseProgram,PFNGLUSEPROGRAM,"glUseProgram");GL_LOAD(pglGetUniformLocation,PFNGLGETUNIFORMLOCATION,"glGetUniformLocation");GL_LOAD(pglUniform1i,PFNGLUNIFORM1I,"glUniform1i");GL_LOAD(pglUniform1f,PFNGLUNIFORM1F,"glUniform1f");GL_LOAD(pglUniform2f,PFNGLUNIFORM2F,"glUniform2f");
 GLuint vs=pglCreateShader(GL_VERTEX_SHADER),fs=pglCreateShader(GL_FRAGMENT_SHADER);GLint ok=0;char msg[512];GLsizei got=0;
 pglShaderSource(vs,1,&kPostVS,0);pglCompileShader(vs);pglGetShaderiv(vs,GL_COMPILE_STATUS,&ok);if(!ok){pglGetShaderInfoLog(vs,sizeof(msg)-1,&got,msg);if(got<0)got=0;if(got>(GLsizei)sizeof(msg)-1)got=sizeof(msg)-1;msg[got]=0;log_line(msg);return 0;}
 pglShaderSource(fs,1,&kPostFS,0);pglCompileShader(fs);pglGetShaderiv(fs,GL_COMPILE_STATUS,&ok);if(!ok){pglGetShaderInfoLog(fs,sizeof(msg)-1,&got,msg);if(got<0)got=0;if(got>(GLsizei)sizeof(msg)-1)got=sizeof(msg)-1;msg[got]=0;log_line(msg);return 0;}
 gPostProgram=pglCreateProgram();pglAttachShader(gPostProgram,vs);pglAttachShader(gPostProgram,fs);pglLinkProgram(gPostProgram);pglGetProgramiv(gPostProgram,GL_LINK_STATUS,&ok);pglDeleteShader(vs);pglDeleteShader(fs);if(!ok){pglGetProgramInfoLog(gPostProgram,sizeof(msg)-1,&got,msg);if(got<0)got=0;if(got>(GLsizei)sizeof(msg)-1)got=sizeof(msg)-1;msg[got]=0;log_line(msg);return 0;}
 gULocScene=pglGetUniformLocation(gPostProgram,"uScene");gULocFlash=pglGetUniformLocation(gPostProgram,"uFlash");gULocShake=pglGetUniformLocation(gPostProgram,"uShake");gULocRoll=pglGetUniformLocation(gPostProgram,"uRoll");gULocInvSize=pglGetUniformLocation(gPostProgram,"uInvSize");gULocStealth=pglGetUniformLocation(gPostProgram,"uStealth");gULocBoss83=pglGetUniformLocation(gPostProgram,"uBoss83");gULocTimeVeil=pglGetUniformLocation(gPostProgram,"uTimeVeil");gULocOnlyVeil=pglGetUniformLocation(gPostProgram,"uOnlyVeil");
 pglGenTextures(1,&gPostTexture);pglBindTexture(GL_TEXTURE_2D,gPostTexture);pglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);pglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);pglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);pglTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 gPostReady=1;gStatus|=BC_STATUS_POSTFX_READY;log_line("POSTFX: GLSL kill filter initialized on live SDL/OpenGL context.");return 1;
}
#undef GL_LOAD

static float bc_noise(float t){return (float)(sin((double)t*12.9898)*0.6+sin((double)t*27.7+1.3)*0.3+sin((double)t*53.3+2.1)*0.1);}
static void start_shake(float strengthMult,float durationMult){
 if(!gCameraShakeEnabled||strengthMult<=0||durationMult<=0)return;
 gShakeStartedAt=GetTickCount64();gShakeDurationMs=(ULONGLONG)(300.0f*durationMult);if(gShakeDurationMs<60)gShakeDurationMs=60;gShakeStrengthRad=0.01745329252f*strengthMult;gShakeSeed=(float)((gShakeStartedAt^(gShakeStartedAt>>17))%10000u)*0.01f;gShakeCount++;gStatus|=BC_STATUS_SHAKE;
}
static float flash_envelope_at(ULONGLONG now){
 ULONGLONG st=gFlashStartedAt,d=gFlashDurationMs;if(!st||!d||now<st)return 0;ULONGLONG age=now-st;if(age>=d){gFlashStartedAt=0;gFlashDurationMs=0;gFlashStrength=0;gStatus&=~BC_STATUS_FLASH;return 0;}float t=(float)age/(float)d;if(t<SLOW_IN_FRAC){float x=t/SLOW_IN_FRAC;return gFlashStrength*ease_out_cubic(x);}if(t<SLOW_IN_FRAC+SLOW_HOLD_FRAC)return gFlashStrength;{float x=(t-(SLOW_IN_FRAC+SLOW_HOLD_FRAC))/SLOW_OUT_FRAC;if(x>1)x=1;return gFlashStrength*(1.0f-ease_in_cubic(x));}
}
static void start_flash(ULONGLONG duration){if(!duration)return;gFlashStartedAt=GetTickCount64();gFlashDurationMs=duration;gFlashStrength=1.0f;gFlashCount++;gStatus|=BC_STATUS_FLASH;}
static void shake_values_at(ULONGLONG now,float *sx,float *sy,float *roll){
 *sx=*sy=*roll=0;ULONGLONG st=gShakeStartedAt,d=gShakeDurationMs;if(!st||!d||now<st)return;ULONGLONG age=now-st;if(age>=d){gShakeStartedAt=0;gShakeDurationMs=0;gStatus&=~BC_STATUS_SHAKE;return;}float t=(float)age/(float)d;float decay=(1.0f-t)*(1.0f-t);float amp=gShakeStrengthRad*decay;float sec=(float)age*0.001f;float f=38.0f*sec;float pitch=amp*bc_noise(f+gShakeSeed),yaw=amp*bc_noise(f*0.83f+gShakeSeed+17.3f),r=amp*bc_noise(f*1.17f+gShakeSeed+41.7f)*1.35f;*sx=yaw*0.14f;*sy=-pitch*0.14f;*roll=r;
}
void BTW_SetStealthFx(int enabled){
 int target=enabled?1:0;
 if(gStealthFxTarget==target)return;
 gStealthFxTarget=target;
 gStealthFxChangedAt=GetTickCount64();
}
static float stealth_value_at(ULONGLONG now){
 float value=gStealthFxValue,target=(float)(gStealthFxTarget?1:0);
 ULONGLONG changed=gStealthFxChangedAt;
 if(!changed){gStealthFxValue=target;return target;}
 float duration=target>value?0.18f:0.24f;
 float dt=now>changed?(float)(now-changed)*0.001f:0.f;
 float step=duration>0.f?dt/duration:1.f;
 if(step>1.f)step=1.f;
 float eased=step*step*(3.f-2.f*step);
 value=value+(target-value)*eased;
 if((target-value<0.001f&&target>=value)||(value-target<0.001f&&value>=target))value=target;
 gStealthFxValue=value;
 if(value==target)gStealthFxChangedAt=0;
 return value;
}
static volatile ULONGLONG timeVeilUntil;
void BetterCombat_SetTimeVeil(unsigned durationMs)
{
    __atomic_store_n(&timeVeilUntil, durationMs ? GetTickCount64() + durationMs : 0,
                     __ATOMIC_RELEASE);
}
static float time_veil(ULONGLONG now)
{
    ULONGLONG end = __atomic_load_n(&timeVeilUntil, __ATOMIC_ACQUIRE);
    if (end <= now)
        return 0.f;
    ULONGLONG remaining = end - now;
    return remaining >= 220 ? 0.16f : 0.16f * (float)remaining / 220.f;
}
static void postfx_draw(void *window){
 ULONGLONG now=GetTickCount64();float sx=0,sy=0,roll=0;shake_values_at(now,&sx,&sy,&roll);float flash=flash_envelope_at(now);float stealth=stealth_value_at(now);float boss=boss_red83(boss83LevelFx,(unsigned)(now-boss83FxAt));float veil=time_veil(now);if(veil<=0&&boss<=0&&flash<=0&&sx==0&&sy==0&&roll==0&&stealth<=0.0001f)return;if(!init_gl_api())return;
 GLint oldVp[4]={0,0,0,0},oldProg=0;pglGetIntegerv(GL_VIEWPORT,oldVp);int dw=oldVp[2],dh=oldVp[3];if(pSDLGetDrawableSize&&window){int w=0,h=0;pSDLGetDrawableSize(window,&w,&h);if(w>0&&h>0){dw=w;dh=h;}}if(dw<=0||dh<=0)return;
 pglGetIntegerv(GL_CURRENT_PROGRAM,&oldProg);pglPushAttrib(GL_ALL_ATTRIB_BITS);pglViewport(0,0,dw,dh);pglDisable(GL_SCISSOR_TEST);
 int veilOnly=pglBlendFuncSeparate&&pglBlendEquation&&gULocOnlyVeil>=0&&
              veil>0&&boss<=0&&flash<=0&&sx==0&&sy==0&&roll==0&&stealth<=0.0001f;
 if(!veilOnly){
 pglActiveTexture(GL_TEXTURE0);pglEnable(GL_TEXTURE_2D);pglBindTexture(GL_TEXTURE_2D,gPostTexture);
 if(gPostW!=dw||gPostH!=dh){gPostW=dw;gPostH=dh;pglTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,gPostW,gPostH,0,GL_RGBA,GL_UNSIGNED_BYTE,0);}
 pglReadBuffer(GL_BACK);pglCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,gPostW,gPostH);
 }
 pglDisable(GL_DEPTH_TEST);pglDisable(GL_CULL_FACE);
 if(veilOnly){pglEnable(GL_BLEND);pglBlendEquation(GL_FUNC_ADD);pglBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);}
 else pglDisable(GL_BLEND);
 pglUseProgram(gPostProgram);
 if(gULocOnlyVeil>=0)pglUniform1i(gULocOnlyVeil,veilOnly);
 if(gULocScene>=0)pglUniform1i(gULocScene,0);if(gULocFlash>=0)pglUniform1f(gULocFlash,flash);if(gULocShake>=0)pglUniform2f(gULocShake,sx,sy);if(gULocRoll>=0)pglUniform1f(gULocRoll,roll);if(!veilOnly&&gULocInvSize>=0)pglUniform2f(gULocInvSize,1.0f/(float)gPostW,1.0f/(float)gPostH);if(gULocStealth>=0)pglUniform1f(gULocStealth,stealth);if(gULocBoss83>=0)pglUniform1f(gULocBoss83,boss);if(gULocTimeVeil>=0)pglUniform1f(gULocTimeVeil,veil);
 pglBegin(GL_TRIANGLE_STRIP);pglTexCoord2f(0,0);pglVertex2f(-1,-1);pglTexCoord2f(1,0);pglVertex2f(1,-1);pglTexCoord2f(0,1);pglVertex2f(-1,1);pglTexCoord2f(1,1);pglVertex2f(1,1);pglEnd();pglUseProgram((GLuint)oldProg);pglPopAttrib();pglViewport(oldVp[0],oldVp[1],oldVp[2],oldVp[3]);
}
static void hook_sdl_swap(void *window){postfx_draw(window);if(gSwapOriginal)gSwapOriginal(window);}
static int install_swap_hook(void){void **slot=find_import_iat("SDL2.dll","SDL_GL_SwapWindow");if(!slot||!readable(slot,sizeof(void*))){log_line("POSTFX: SDL_GL_SwapWindow IAT not found.");return 0;}gSwapOriginal=(SDLSwapFn)*slot;if(!gSwapOriginal)return 0;if(!patch_pointer(slot,(void*)hook_sdl_swap))return 0;gStatus|=BC_STATUS_POSTFX_HOOKED;log_line("POSTFX: SDL_GL_SwapWindow IAT hook installed; shader compiles lazily on first effect.");return 1;}
