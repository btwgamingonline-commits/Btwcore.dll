#ifndef BTW_WIN_MIN_H
#define BTW_WIN_MIN_H
#ifndef __stdcall
#define __stdcall __attribute__((stdcall))
#endif
#define WINAPI __stdcall
#define CALLBACK __stdcall
#ifndef __cdecl
#define __cdecl __attribute__((cdecl))
#endif
#define TRUE 1
#define FALSE 0
#define NULL ((void*)0)
typedef unsigned char BYTE, UCHAR, *PUCHAR;
typedef unsigned short WORD;
typedef unsigned int UINT, DWORD, ULONG;
typedef int BOOL;
typedef long LONG;
typedef unsigned long long ULONGLONG, ULONG_PTR, SIZE_T;
typedef long long LONGLONG;
typedef unsigned long long uintptr_t, uint64_t;
typedef unsigned int uint32_t;
typedef unsigned short uint16_t;
typedef unsigned char uint8_t;
typedef long long int64_t;
typedef unsigned long long size_t;
typedef void *PVOID,*LPVOID,*HANDLE,*HMODULE,*HINSTANCE,*FARPROC;
typedef const void *LPCVOID;
typedef unsigned short wchar_t;
typedef struct { LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct {
 PVOID BaseAddress; PVOID AllocationBase; DWORD AllocationProtect; WORD PartitionId; WORD _pad0;
 SIZE_T RegionSize; DWORD State; DWORD Protect; DWORD Type; DWORD _pad1;
} MEMORY_BASIC_INFORMATION;
typedef HANDLE BCRYPT_ALG_HANDLE, BCRYPT_HASH_HANDLE;
typedef DWORD (__stdcall *LPTHREAD_START_ROUTINE)(LPVOID);
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
typedef long long intptr_t;
#define FILE_APPEND_DATA 0x00000004u
#define GENERIC_READ 0x80000000u
#define FILE_SHARE_READ 0x00000001u
#define FILE_SHARE_WRITE 0x00000002u
#define OPEN_ALWAYS 4u
#define OPEN_EXISTING 3u
#define CREATE_ALWAYS 2u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define PAGE_NOACCESS 0x01u
#define PAGE_GUARD 0x100u
#define PAGE_READONLY 0x02u
#define PAGE_READWRITE 0x04u
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define PAGE_EXECUTE_READWRITE 0x40u
#ifndef offsetof
#define offsetof(type,member) ((size_t)&(((type*)0)->member))
#endif
#define FILE_MAP_READ 0x0004u
#define DLL_PROCESS_ATTACH 1u
#define CP_UTF8 65001u
#define SND_ASYNC 0x0001u
#define SND_NODEFAULT 0x0002u
#define SND_FILENAME 0x00020000u
#define BCRYPT_SHA256_ALGORITHM L"SHA256"
#define BCRYPT_OBJECT_LENGTH L"ObjectLength"
#ifndef L
#define BTW_WIDEN2(x) L##x
#define BTW_WIDEN(x) BTW_WIDEN2(x)
#endif

/* kernel32 */
HMODULE LoadLibraryW(const wchar_t *);
BOOL CreateDirectoryW(const wchar_t*,void*);
HANDLE CreateFileW(const wchar_t*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
BOOL CloseHandle(HANDLE);
SIZE_T VirtualQuery(LPCVOID,MEMORY_BASIC_INFORMATION*,SIZE_T);
LPVOID VirtualAlloc(LPVOID,SIZE_T,DWORD,DWORD);
BOOL VirtualProtect(LPVOID,SIZE_T,DWORD,DWORD*);
BOOL FlushInstructionCache(HANDLE,LPCVOID,SIZE_T);
HANDLE GetCurrentProcess(void);
HANDLE GetProcessHeap(void);
LPVOID HeapAlloc(HANDLE,DWORD,SIZE_T);
BOOL HeapFree(HANDLE,DWORD,LPVOID);
DWORD GetModuleFileNameW(HMODULE,wchar_t*,DWORD);
BOOL GetFileSizeEx(HANDLE,LARGE_INTEGER*);
DWORD GetFileSize(HANDLE,DWORD*);
HMODULE GetModuleHandleW(const wchar_t*);
FARPROC GetProcAddress(HMODULE,const char*);
int WideCharToMultiByte(UINT,DWORD,const wchar_t*,int,char*,int,const char*,BOOL*);
UINT GetPrivateProfileIntW(const wchar_t*,const wchar_t*,int,const wchar_t*);
DWORD GetPrivateProfileStringW(const wchar_t*,const wchar_t*,const wchar_t*,wchar_t*,DWORD,const wchar_t*);
ULONGLONG GetTickCount64(void);
DWORD GetCurrentThreadId(void);
void Sleep(DWORD);
HANDLE CreateThread(void*,SIZE_T,LPTHREAD_START_ROUTINE,LPVOID,DWORD,DWORD*);
BOOL DisableThreadLibraryCalls(HMODULE);
/* bcrypt */
LONG BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE*,const wchar_t*,const wchar_t*,ULONG);
LONG BCryptGetProperty(BCRYPT_ALG_HANDLE,const wchar_t*,PUCHAR,ULONG,ULONG*,ULONG);
LONG BCryptCreateHash(BCRYPT_ALG_HANDLE,BCRYPT_HASH_HANDLE*,PUCHAR,ULONG,PUCHAR,ULONG,ULONG);
LONG BCryptHashData(BCRYPT_HASH_HANDLE,PUCHAR,ULONG,ULONG);
LONG BCryptFinishHash(BCRYPT_HASH_HANDLE,PUCHAR,ULONG,ULONG);
LONG BCryptDestroyHash(BCRYPT_HASH_HANDLE);
LONG BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE,ULONG);
/* winmm */
BOOL PlaySoundW(const wchar_t*,HMODULE,DWORD);
/* msvcrt */
size_t strlen(const char*); int strcmp(const char*,const char*); int _stricmp(const char*,const char*); void *memcpy(void*,const void*,size_t); void *memset(void*,int,size_t); int memcmp(const void*,const void*,size_t);
int _snprintf(char*,size_t,const char*,...);
wchar_t *wcsrchr(const wchar_t*,wchar_t); size_t wcslen(const wchar_t*); wchar_t *wcscpy(wchar_t*,const wchar_t*); wchar_t *wcscat(wchar_t*,const wchar_t*);
int _snwprintf(wchar_t*,size_t,const wchar_t*,...);
#endif
