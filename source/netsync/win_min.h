#ifndef BTW_NETSYNC_WIN_MIN_H
#define BTW_NETSYNC_WIN_MIN_H
#ifndef __stdcall
#define __stdcall __attribute__((stdcall))
#endif
#define WINAPI __stdcall
#define TRUE 1
#define FALSE 0
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int UINT,DWORD,ULONG;
typedef long LONG;
typedef unsigned long long ULONGLONG,SIZE_T,uintptr_t,uint64_t,size_t;
typedef unsigned int uint32_t;
typedef unsigned short uint16_t;
typedef unsigned char uint8_t;
typedef long long intptr_t;
typedef int BOOL;
typedef void *PVOID,*LPVOID,*HANDLE,*HMODULE,*HINSTANCE,*FARPROC;
typedef const void *LPCVOID;
typedef unsigned short wchar_t;
typedef struct {PVOID BaseAddress;PVOID AllocationBase;DWORD AllocationProtect;WORD PartitionId;WORD _pad0;SIZE_T RegionSize;DWORD State;DWORD Protect;DWORD Type;DWORD _pad1;} MEMORY_BASIC_INFORMATION;
typedef DWORD (__stdcall *LPTHREAD_START_ROUTINE)(LPVOID);
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define FILE_APPEND_DATA 0x00000004u
#define GENERIC_READ 0x80000000u
#define FILE_SHARE_READ 0x00000001u
#define FILE_SHARE_WRITE 0x00000002u
#define OPEN_ALWAYS 4u
#define OPEN_EXISTING 3u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define PAGE_NOACCESS 0x01u
#define PAGE_GUARD 0x100u
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define PAGE_EXECUTE_READWRITE 0x40u
#define DLL_PROCESS_ATTACH 1u
HANDLE CreateFileW(const wchar_t*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
BOOL CloseHandle(HANDLE);
SIZE_T VirtualQuery(LPCVOID,MEMORY_BASIC_INFORMATION*,SIZE_T);
HANDLE GetProcessHeap(void);
LPVOID HeapAlloc(HANDLE,DWORD,SIZE_T);
BOOL HeapFree(HANDLE,DWORD,LPVOID);
DWORD GetModuleFileNameW(HMODULE,wchar_t*,DWORD);
HMODULE GetModuleHandleW(const wchar_t*);
FARPROC GetProcAddress(HMODULE,const char*);
UINT GetPrivateProfileIntW(const wchar_t*,const wchar_t*,int,const wchar_t*);
ULONGLONG GetTickCount64(void);
DWORD GetCurrentThreadId(void);
DWORD GetCurrentProcessId(void);
BOOL VirtualProtect(LPVOID,SIZE_T,DWORD,DWORD*);
LPVOID VirtualAlloc(LPVOID,SIZE_T,DWORD,DWORD);
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
HANDLE GetCurrentProcess(void);
BOOL FlushInstructionCache(HANDLE,LPCVOID,SIZE_T);
size_t strlen(const char*);
void *memcpy(void*,const void*,size_t);
void *memset(void*,int,size_t);
int memcmp(const void*,const void*,size_t);
int _snprintf(char*,size_t,const char*,...);
wchar_t *wcsrchr(const wchar_t*,wchar_t);
size_t wcslen(const wchar_t*);
wchar_t *wcscpy(wchar_t*,const wchar_t*);
wchar_t *wcscat(wchar_t*,const wchar_t*);
#endif
