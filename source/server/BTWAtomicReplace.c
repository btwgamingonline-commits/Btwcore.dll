/* Server-only Win64 helper. Invoked synchronously, zero command arguments.
   Not loaded by the client, not a Lua extension. Local files are trusted admin
   inputs; malformed requests fail without touching target. */
#include "../skills/win_min.h"
#include "atomic_replace_request.h"
BOOL FlushFileBuffers(HANDLE);
BOOL MoveFileExW(const wchar_t*,const wchar_t*,DWORD);
BOOL DeleteFileW(const wchar_t*);
int MultiByteToWideChar(UINT,DWORD,const char*,int,wchar_t*,int);
__attribute__((noreturn)) void ExitProcess(UINT);
#define BTW_GENERIC_WRITE 0x40000000u
#define BTW_MOVE_REPLACE_EXISTING 1u
#define BTW_MOVE_WRITE_THROUGH 8u
static unsigned char input[BTW_REPLACE_REQUEST_LIMIT];
static wchar_t sourcePath[BTW_REPLACE_PATH_LIMIT+1],targetPath[BTW_REPLACE_PATH_LIMIT+1];
static const wchar_t requestPath[]=L"BTW_ash_replace_request.bin";
static unsigned perform_replace(void){
 HANDLE request=CreateFileW(requestPath,GENERIC_READ,0,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(request==INVALID_HANDLE_VALUE)return 10;
 LARGE_INTEGER length;DWORD count=0;
 if(!GetFileSizeEx(request,&length)||length.QuadPart<12||length.QuadPart>sizeof input){CloseHandle(request);return 11;}
 BOOL read=ReadFile(request,input,(DWORD)length.QuadPart,&count,0);
 BOOL closed=CloseHandle(request);
 /* Consume once. Never reuse a successfully written request after an error. */
 if(!DeleteFileW(requestPath))return 12;
 if(!read||!closed||count!=(DWORD)length.QuadPart)return 13;
 BTWReplaceRequest parsed;if(!btw_replace_parse(input,count,&parsed))return 14;
 int a=MultiByteToWideChar(65001u,8u,(const char*)parsed.source,(int)parsed.sourceLength,sourcePath,BTW_REPLACE_PATH_LIMIT);
 int b=MultiByteToWideChar(65001u,8u,(const char*)parsed.target,(int)parsed.targetLength,targetPath,BTW_REPLACE_PATH_LIMIT);
 if(a<=0||b<=0)return 15;sourcePath[a]=0;targetPath[b]=0;
 HANDLE temporary=CreateFileW(sourcePath,BTW_GENERIC_WRITE,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(temporary==INVALID_HANDLE_VALUE)return 16;
 BOOL flushed=FlushFileBuffers(temporary);closed=CloseHandle(temporary);
 if(!flushed||!closed)return 17;
 /* Same directory, no COPY_ALLOWED and no delete(target) gap. */
 if(!MoveFileExW(sourcePath,targetPath,BTW_MOVE_REPLACE_EXISTING|BTW_MOVE_WRITE_THROUGH))return 18;
 return 0;
}
void mainCRTStartup(void){ExitProcess(perform_replace());}
