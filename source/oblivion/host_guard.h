#ifndef BTW_OBLIVION_HOST_GUARD_H
#define BTW_OBLIVION_HOST_GUARD_H
#include "../integration/host_fingerprint.h"
/* The only supported BTWmp-Skills-Native.exe. A version string is not ABI proof. */
static const unsigned char oblivion_host_sha256[32]=BTW_HOST_SHA256_BYTES;
static int oblivion_check_module57(HMODULE module, const unsigned char *expected) {
    wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(module,path,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(file==INVALID_HANDLE_VALUE)return 0;
    BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;PUCHAR object=0;
    DWORD bytes=0,out=0;unsigned char chunk[16384],digest[32];int ok=0;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,0,0)<0)goto done;
    if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&bytes,sizeof(bytes),&out,0)<0||!bytes||bytes>65536)goto done;
    object=HeapAlloc(GetProcessHeap(),0,bytes);if(!object)goto done;
    if(BCryptCreateHash(alg,&hash,object,bytes,0,0,0)<0)goto done;
    for(;;) {
        DWORD got=0;if(!ReadFile(file,chunk,sizeof(chunk),&got,0))goto done;
        if(!got)break;
        if(BCryptHashData(hash,chunk,got,0)<0)goto done;
    }
    if(BCryptFinishHash(hash,digest,32,0)>=0&&!memcmp(digest,expected,32))ok=1;
done:
    if(hash)BCryptDestroyHash(hash);if(object)HeapFree(GetProcessHeap(),0,object);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);CloseHandle(file);return ok;
}
static int oblivion_check_host(void) { return oblivion_check_module57(0,oblivion_host_sha256); }
#endif
