#include "../skills/win_min.h"
#include "audio119.h"
/* Bounded WinMM one-shots. No callback, worker, allocations, loop, global
 * volume changes or per-frame file IO. PCM storage stays alive even when a
 * faulty driver refuses reset/unprepare/close; failed slots cannot be reused.
 * WAVEHDR lifecycle: Microsoft mmeapi + Managing Data Blocks by Polling. */
#pragma pack(push,1)
typedef struct{WORD format,channels;DWORD rate,bytesPerSecond;WORD align,bits,extra;}AudioFormat119;
#pragma pack(pop)
typedef struct AudioHeader119{char*data;DWORD length,recorded;ULONG_PTR user;volatile DWORD flags;DWORD loops;struct AudioHeader119*next;ULONG_PTR reserved;}AudioHeader119;
UINT waveOutOpen(void**,UINT,const AudioFormat119*,ULONG_PTR,ULONG_PTR,DWORD);
UINT waveOutPrepareHeader(void*,AudioHeader119*,UINT);
UINT waveOutWrite(void*,AudioHeader119*,UINT);
UINT waveOutReset(void*);
UINT waveOutUnprepareHeader(void*,AudioHeader119*,UINT);
UINT waveOutClose(void*);
typedef struct{const short*source;short*pcm;DWORD samples;int attempted;}AudioClip119;
#include "pcm121.h"
typedef struct{void*device;AudioHeader119 header;int prepared,queued,clip,softGain;}AudioVoice119;
static AudioVoice119 audioVoices119[8];
static DWORD audioOwner119;static int audioClosed119,audioVolume119=80;static unsigned audioRandom119;
/* Driver fallback owns its PCM per voice until WHDR_DONE. */
static short audioSoft125[8][110250];
static UINT (*audioSetVolume125)(void*,DWORD);
static unsigned audioGain125=65535;
#if defined(_WIN32) || defined(BTW_AUDIO132_FIXTURE)
static int audioReadable125(const void*p,size_t n){
 MEMORY_BASIC_INFORMATION m;uintptr_t x=(uintptr_t)p;
 if(!p||VirtualQuery(p,&m,sizeof(m))!=sizeof(m)||m.State!=MEM_COMMIT||
    (m.Protect&(PAGE_NOACCESS|PAGE_GUARD))||x<(uintptr_t)m.BaseAddress)return 0;
 uintptr_t offset=x-(uintptr_t)m.BaseAddress;
 return offset<m.RegionSize&&n<=m.RegionSize-offset;
}
static BYTE*audioHost125;
static unsigned audioGameGain125(void){
 /* The pinned Environment::getSoundManager returns env[1]. Use the exact
  * RTTI vtable and VolumeSettings layout; missing data is not slider zero. */
 BYTE*h=audioHost125;if(!h||!audioReadable125(h+0x98a010u,8))return audioGain125;
 void**env=*(void***)(h+0x98a010u);if(!audioReadable125(env,16))return audioGain125;
 BYTE*s=env[1];
 if(!audioReadable125(s,0xc0)||*(void**)s!=h+0x7b51f8u)return audioGain125;
 float master=*(float*)(s+0xb8),sfx=*(float*)(s+0xbc);
 if(!(master>=0.f&&master<=1.f&&sfx>=0.f&&sfx<=1.f))return audioGain125;
 return (unsigned)(65535.f*master*sfx+.5f);
}
#else
static unsigned audioGameGain125(void){return 65535u;}
#endif
static int audioApplyGain125(void*device,unsigned gain){
 return audioSetVolume125&&audioSetVolume125(device,gain|(gain<<16))==0;
}
static ULONGLONG audioLast119[4];
/* The source and exact-size mutable caches are compiled into this DLL.
 * Only a first-use gain copy is needed; WAV paths/VFS/CWD cannot silence it. */
static int audioLoad119(int clip){
 if(clip<0||clip>=AUDIO_CLIPS121)return 0;
 AudioClip119*c=audioClips119+clip;
 if(!c->source||!c->pcm||!c->samples||c->samples>110250u)return 0;
 if(c->attempted)return 1;
 for(DWORD i=0;i<c->samples;i++)c->pcm[i]=(short)((int)c->source[i]*audioVolume119/100);
 c->attempted=1;return 1;
}
static int audioRelease119(AudioVoice119*v,int force){
 if(!v->device)return 1;
 if(v->queued&&!(v->header.flags&1u)){
  if(!force||waveOutReset(v->device)||!(v->header.flags&1u))return 0;
 }
 if(v->prepared){if(waveOutUnprepareHeader(v->device,&v->header,sizeof(v->header)))return 0;v->prepared=0;v->queued=0;}
 if(waveOutClose(v->device))return 0;memset(v,0,sizeof(*v));return 1;
}
void BTWAudio119_Initialize(void){
 /* Called only by the established GUI owner. Do not capture arbitrary audio
  * callback threads, and never touch a device from DllMain. Configuration is
  * optional: failure to locate the EXE/INI leaves playable default volume. */
 if(audioOwner119)return;audioOwner119=GetCurrentThreadId();audioRandom119=(unsigned)GetTickCount64()^audioOwner119^0xa19f763bu;if(!audioRandom119)audioRandom119=1;
#ifdef _WIN32
 audioHost125=(BYTE*)GetModuleHandleW(0);
 HMODULE wave=GetModuleHandleW(L"winmm.dll");if(wave){FARPROC fn=GetProcAddress(wave,"waveOutSetVolume");memcpy(&audioSetVolume125,&fn,sizeof(fn));}
#endif
 wchar_t ini[MAX_PATH];DWORD n=GetModuleFileNameW(0,ini,MAX_PATH);wchar_t*s=n&&n<MAX_PATH?wcsrchr(ini,L'\\'):0;
 if(!s||s-ini>MAX_PATH-32)return;wcscpy(s+1,L"BTWCore.ini");
 int volume=(int)GetPrivateProfileIntW(L"Audio119",L"VolumePercent",80,ini);audioVolume119=volume<0?0:volume>100?100:volume;
 if(!GetPrivateProfileIntW(L"Audio119",L"Enabled",1,ini))audioVolume119=0;
}

void BTWAudio119_Frame(void){
 if(!audioOwner119||GetCurrentThreadId()!=audioOwner119)return;
 unsigned gain=audioGameGain125();
 for(unsigned i=0;i<8;i++){AudioVoice119*v=audioVoices119+i;if(audioRelease119(v,0)||gain==audioGain125)continue;
  if(v->softGain||!audioApplyGain125(v->device,gain)){if(gain<audioGain125)audioRelease119(v,1);}
 }
 audioGain125=gain;
}
static void audioPlay132(int clip,unsigned spatialGain){
 if(!audioOwner119||GetCurrentThreadId()!=audioOwner119||audioClosed119||!audioVolume119||!spatialGain||spatialGain>65535u||clip<0||clip>=AUDIO_CLIPS121)return;
 BTWAudio119_Frame();if(!audioGain125)return;unsigned i;for(i=0;i<8;i++)if(!audioVoices119[i].device)break;if(i==8||!audioLoad119(clip))return;
 AudioVoice119*v=audioVoices119+i;AudioClip119*c=audioClips119+clip;
 AudioFormat119 format={1,1,22050,44100,2,16,0};
 if(waveOutOpen(&v->device,0xffffffffu,&format,0,0,0)){v->device=0;return;}
 v->clip=clip;v->header.data=(char*)c->pcm;v->header.length=c->samples*2u;
 if(!audioApplyGain125(v->device,audioGain125))v->softGain=1;
 /* Distance belongs to this voice, not to the wave device mixer. */
 unsigned gain=spatialGain;
 if(v->softGain)gain=gain*audioGain125/65535u;
 if(gain<65535u){
  for(DWORD j=0;j<c->samples;j++)audioSoft125[i][j]=(short)((int)c->pcm[j]*(int)gain/65535);
  v->header.data=(char*)audioSoft125[i];
 }
 if(waveOutPrepareHeader(v->device,&v->header,sizeof(v->header))){audioRelease119(v,0);return;}v->prepared=1;
 if(waveOutWrite(v->device,&v->header,sizeof(v->header))){audioRelease119(v,1);return;}v->queued=1;
}
void BTWAudio119_Play(int clip){audioPlay132(clip,65535u);}
static unsigned audioPick119(unsigned count){unsigned x=audioRandom119;x^=x<<13;x^=x>>17;x^=x<<5;audioRandom119=x;return x%count;}
static int audioRate119(unsigned index,unsigned delay){if(!audioOwner119||GetCurrentThreadId()!=audioOwner119||audioClosed119)return 0;ULONGLONG n=GetTickCount64();if(audioLast119[index]&&n-audioLast119[index]<delay)return 0;audioLast119[index]=n;return 1;}
void BTWAudio119_Critical(void){if(audioRate119(0,150))BTWAudio119_Play(3+(int)audioPick119(3));}
void BTWAudio119_TrapAt132(unsigned gain){if(gain&&audioRate119(1,120))audioPlay132(1+(int)audioPick119(2),gain);}
void BTWAudio119_Trap(void){BTWAudio119_TrapAt132(65535u);}
void BTWAudio119_Stop(int clip){if(!audioOwner119||GetCurrentThreadId()!=audioOwner119)return;for(unsigned i=0;i<8;i++)if(audioVoices119[i].device&&(clip<0||audioVoices119[i].clip==clip))audioRelease119(audioVoices119+i,1);}
int BTWAudio119_Shutdown(void){if(!audioOwner119)return 1;if(GetCurrentThreadId()!=audioOwner119)return 0;audioClosed119=1;BTWAudio119_Stop(-1);for(unsigned i=0;i<8;i++)if(audioVoices119[i].device)return 0;return 1;}

void BTWAudio119_MagicCritical124(void){if(audioRate119(0,150))BTWAudio119_Play(14);}
void BTWAudio119_Deny124(void){if(audioRate119(3,200))BTWAudio119_Play(15);}

void BTWAudio119_TrapTriggerAt132(unsigned kind,unsigned gain){
 if(!gain)return;
 if(kind==1){audioPlay132(8,gain);return;}
 if(kind==2){static const int fire[]={9,16,17,18};audioPlay132(fire[audioPick119(4)],gain);}
 else if(kind==3){static const int poison[]={10,19};audioPlay132(poison[audioPick119(2)],gain);}
}
void BTWAudio119_TrapTrigger125(unsigned kind){BTWAudio119_TrapTriggerAt132(kind,65535u);}
