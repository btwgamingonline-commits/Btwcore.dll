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
#ifdef BTW_QUEST_EMBEDDED72
#define Q_INI_NAME72 L"BTWCore.ini"
#else
#define Q_INI_NAME72 L"BTWQuest.ini"
#endif
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
typedef long long intptr_t;
#define FILE_APPEND_DATA 0x00000004u
#define GENERIC_READ 0x80000000u
#define FILE_SHARE_READ 0x00000001u
#define FILE_SHARE_WRITE 0x00000002u
#define OPEN_ALWAYS 4u
#define OPEN_EXISTING 3u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define PAGE_NOACCESS 0x01u
#define PAGE_GUARD 0x100u
#define PAGE_READONLY 0x02u
#define PAGE_EXECUTE 0x10u
#define PAGE_EXECUTE_READ 0x20u
#define PAGE_EXECUTE_WRITECOPY 0x80u
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define PAGE_EXECUTE_READWRITE 0x40u
#define FILE_MAP_READ 0x0004u
#define DLL_PROCESS_ATTACH 1u
#define CP_UTF8 65001u
#define SND_ASYNC 0x0001u
#define SND_NODEFAULT 0x0002u
#define SND_FILENAME 0x00020000u
#define BCRYPT_SHA256_ALGORITHM L"SHA256"
#define BCRYPT_OBJECT_LENGTH L"ObjectLength"

#ifndef offsetof
#define offsetof(type, member) ((size_t)&(((type *)0)->member))
#endif
#define INT_MAX 2147483647
#define PAGE_READWRITE 0x04u
#define IMAGE_DOS_SIGNATURE 0x5A4Du
#define IMAGE_NT_SIGNATURE 0x00004550u
#define IMAGE_FILE_MACHINE_AMD64 0x8664u
#define IMAGE_DIRECTORY_ENTRY_IMPORT 1
#define IMAGE_ORDINAL_FLAG64 0x8000000000000000ull
#pragma pack(push,1)
typedef struct { WORD e_magic; BYTE pad[58]; int e_lfanew; } IMAGE_DOS_HEADER;
typedef struct { WORD Machine; WORD NumberOfSections; DWORD TimeDateStamp; DWORD PointerToSymbolTable; DWORD NumberOfSymbols; WORD SizeOfOptionalHeader; WORD Characteristics; } IMAGE_FILE_HEADER;
typedef struct { DWORD VirtualAddress; DWORD Size; } IMAGE_DATA_DIRECTORY;
typedef struct {
 WORD Magic; BYTE MajorLinkerVersion,MinorLinkerVersion; DWORD SizeOfCode,SizeOfInitializedData,SizeOfUninitializedData,AddressOfEntryPoint,BaseOfCode; uint64_t ImageBase; DWORD SectionAlignment,FileAlignment; WORD MajorOperatingSystemVersion,MinorOperatingSystemVersion,MajorImageVersion,MinorImageVersion,MajorSubsystemVersion,MinorSubsystemVersion; DWORD Win32VersionValue,SizeOfImage,SizeOfHeaders,CheckSum; WORD Subsystem,DllCharacteristics; uint64_t SizeOfStackReserve,SizeOfStackCommit,SizeOfHeapReserve,SizeOfHeapCommit; DWORD LoaderFlags,NumberOfRvaAndSizes; IMAGE_DATA_DIRECTORY DataDirectory[16];
} IMAGE_OPTIONAL_HEADER64;
typedef struct { DWORD Signature; IMAGE_FILE_HEADER FileHeader; IMAGE_OPTIONAL_HEADER64 OptionalHeader; } IMAGE_NT_HEADERS64;
typedef struct { BYTE Name[8]; union{DWORD PhysicalAddress;DWORD VirtualSize;} Misc; DWORD VirtualAddress,SizeOfRawData,PointerToRawData,PointerToRelocations,PointerToLinenumbers; WORD NumberOfRelocations,NumberOfLinenumbers; DWORD Characteristics; } IMAGE_SECTION_HEADER;
typedef struct { union { DWORD Characteristics; DWORD OriginalFirstThunk; }; DWORD TimeDateStamp,ForwarderChain,Name,FirstThunk; } IMAGE_IMPORT_DESCRIPTOR;
typedef struct { union { uint64_t ForwarderString,Function,Ordinal,AddressOfData; } u1; } IMAGE_THUNK_DATA64;
typedef struct { WORD Hint; char Name[1]; } IMAGE_IMPORT_BY_NAME;
#pragma pack(pop)
#define IMAGE_FIRST_SECTION(nt) ((IMAGE_SECTION_HEADER *)((BYTE *)&((nt)->OptionalHeader) + (nt)->FileHeader.SizeOfOptionalHeader))

#ifndef L
#define BTW_WIDEN2(x) L##x
#define BTW_WIDEN(x) BTW_WIDEN2(x)
#endif

/* kernel32 */
HANDLE CreateFileW(const wchar_t*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
BOOL CloseHandle(HANDLE);
SIZE_T VirtualQuery(LPCVOID,MEMORY_BASIC_INFORMATION*,SIZE_T);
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
DWORD GetLastError(void);
LONG InterlockedCompareExchange(volatile LONG*,LONG,LONG);
LONG InterlockedExchange(volatile LONG*,LONG);
HANDLE CreateThread(void*,SIZE_T,LPTHREAD_START_ROUTINE,LPVOID,DWORD,DWORD*);
BOOL DisableThreadLibraryCalls(HMODULE);
DWORD GetCurrentProcessId(void);
void Sleep(DWORD);
BOOL VirtualProtect(LPVOID,SIZE_T,DWORD,DWORD*);
LPVOID VirtualAlloc(LPVOID,SIZE_T,DWORD,DWORD);
HANDLE GetCurrentProcess(void);
BOOL FlushInstructionCache(HANDLE,LPCVOID,SIZE_T);
HANDLE CreateFileMappingW(HANDLE,void*,DWORD,DWORD,DWORD,const wchar_t*);
LPVOID MapViewOfFile(HANDLE,DWORD,DWORD,DWORD,SIZE_T);
BOOL UnmapViewOfFile(LPCVOID);
/* user32 */
void *GetForegroundWindow(void);
DWORD GetWindowThreadProcessId(void*,DWORD*);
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
size_t strlen(const char*); int strcmp(const char*,const char*); void *memcpy(void*,const void*,size_t); void *memset(void*,int,size_t); int memcmp(const void*,const void*,size_t);
int _snprintf(char*,size_t,const char*,...);
wchar_t *wcsrchr(const wchar_t*,wchar_t); size_t wcslen(const wchar_t*); wchar_t *wcscpy(wchar_t*,const wchar_t*); wchar_t *wcscat(wchar_t*,const wchar_t*);
int _snwprintf(wchar_t*,size_t,const wchar_t*,...);
char *strstr(const char*,const char*); int _stricmp(const char*,const char*);
#endif
