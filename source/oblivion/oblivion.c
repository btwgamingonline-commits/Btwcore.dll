#include "../integration/module_api.h"
#include "win_min.h"
#define BTW_OBLIVION_IMPLEMENTATION
#include "Oblivion.h"
#include "host_guard.h"
#include "time/OblivionTime.h"

/* win_min.h intentionally exposes only the small Core ABI. These documented
   Kernel32 declarations are needed by both the standalone and Core-embedded
   Oblivion build. */
BOOL WINAPI GetVolumeInformationW(const wchar_t *, wchar_t *, DWORD, DWORD *, DWORD *, DWORD *, wchar_t *, DWORD);
BOOL WINAPI GetComputerNameW(wchar_t *, DWORD *);
UINT WINAPI GetSystemFirmwareTable(DWORD, DWORD, void *, DWORD);

/*
   Oblivion 1.1 — client drop intent/barrier plus the compatible capability ABI.

   This module intentionally does not use a kernel driver, process enumeration,
   external process injection, raw sockets, registry scraping, MAC addresses, disk scans or
   anti-debugging.  It reads a documented volume serial, computer name and the
   Windows SMBIOS table through Kernel32, hashes those values in Windows CNG,
   and sends only a 64-character SHA-256 digest through the existing BTWCore
   server-command bridge.  The digest is not a cryptographic proof of ownership;
   it is a rate-limited ban correlation signal combined with account/name bans.

   The new drop adapter intercepts only the game's own UI/SET paths. Client
   quantities are selectors/intent, never authorization. Server inventory,
   confirmation and its durable debit/spawn journal remain authoritative.
*/

#define OBLIVION_PROTOCOL 3u
#define OBLIVION_MAX_POLICY 256u
#define OBLIVION_MAX_FIRMWARE (1024u * 1024u)

typedef unsigned (__cdecl *GetCoreVersionFn)(void);
typedef unsigned (__cdecl *GetSessionMarkerFn)(void);
typedef unsigned (__cdecl *GetSessionChallengeFn)(void);
typedef int (__cdecl *SendServerCommandFn)(const char *);

static HMODULE selfModule;
static HMODULE coreModule;
static GetCoreVersionFn getCoreVersion;
static GetSessionMarkerFn getSessionMarker;
static GetSessionChallengeFn getSessionChallenge;
static SendServerCommandFn sendServerCommand;
static char hardwareDigest[65];
static char proofDigest[65];
static char coreFileDigest[65];
static char policySalt[OBLIVION_MAX_POLICY];
static ULONGLONG startedAt;
static ULONGLONG lastAttemptAt;
static unsigned attempts;
static unsigned lastMarker;
static unsigned lastChallenge;
static int reported;
static int initialized;
static unsigned oblivionStatus;
static int reuseEmbeddedProof;
static int dropEnabled=1;
static int logEnabled=1;
static wchar_t logPath[MAX_PATH];
static int (__cdecl *isCoreReady)(void);
static unsigned char *oblivionHost;
static void oblivion_log(const char *text) { (void)text; /* RC92: non-auction diagnostics disabled. */ }

static int readable_local(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION m;
    if (!p || !n || !VirtualQuery(p, &m, sizeof(m)) || m.State != MEM_COMMIT
        || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    uintptr_t a = (uintptr_t)p, end = (uintptr_t)m.BaseAddress + m.RegionSize;
    return a <= end && n <= end - a;
}

static void hex_digest(const unsigned char *in, char *out)
{
    static const char hex[] = "0123456789abcdef";
    unsigned i;
    for (i = 0; i < 32; ++i) {
        out[i * 2] = hex[in[i] >> 4];
        out[i * 2 + 1] = hex[in[i] & 15];
    }
    out[64] = 0;
}

static int make_text_digest(const char *text, char out[65])
{
    BCRYPT_ALG_HANDLE algorithm = 0;
    BCRYPT_HASH_HANDLE hash = 0;
    PUCHAR object = 0;
    DWORD objectLength = 0, resultLength = 0;
    unsigned char digest[32];
    int ok = 0;
    if (!text || BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, 0, 0) < 0) return 0;
    if (BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objectLength,
                          sizeof(objectLength), &resultLength, 0) < 0
        || !objectLength || objectLength > 65536u
        || !(object = HeapAlloc(GetProcessHeap(), 0, objectLength))
        || BCryptCreateHash(algorithm, &hash, object, objectLength, 0, 0, 0) < 0
        || BCryptHashData(hash, (PUCHAR)text, (ULONG)strlen(text), 0) < 0
        || BCryptFinishHash(hash, digest, sizeof(digest), 0) < 0) goto done;
    hex_digest(digest, out); ok = 1;
done:
    if (hash) BCryptDestroyHash(hash);
    if (object) HeapFree(GetProcessHeap(), 0, object);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    return ok;
}

static void module_path(wchar_t *out, DWORD cap)
{
    DWORD n = GetModuleFileNameW(selfModule, out, cap);
    if (!n || cap < 32 || n >= cap - 32) { out[0] = 0; return; }
    wchar_t *slash = wcsrchr(out, L'\\');
    if (slash) slash[1] = 0;
    else out[0] = 0;
}

static void load_policy_salt(void)
{
    static const char fallback[] = "BTWCore-RC12.27-oblivion-v1-server-salt-rotate-per-server-20261011";
    size_t n = sizeof(fallback) - 1;
    memset(policySalt, 0, sizeof(policySalt));
    memcpy(policySalt, fallback, n);
    wchar_t path[MAX_PATH];
    module_path(path, MAX_PATH);
    if (!path[0]) return;
    wcscat(path, L"oblivion.policy");
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD size = GetFileSize(f, 0), got = 0;
    if (size > 0 && size < OBLIVION_MAX_POLICY - 1) {
        memset(policySalt, 0, sizeof(policySalt));
        if (!ReadFile(f, policySalt, size, &got, 0) || got != size) {
            memset(policySalt, 0, sizeof(policySalt));
            memcpy(policySalt, fallback, n);
        }
        while (got > 0 && (policySalt[got - 1] == '\r' || policySalt[got - 1] == '\n')) policySalt[--got] = 0;
    }
    CloseHandle(f);
}

static int make_hardware_digest(void)
{
    BCRYPT_ALG_HANDLE algorithm = 0;
    BCRYPT_HASH_HANDLE hash = 0;
    PUCHAR object = 0;
    DWORD objectLength = 0, resultLength = 0;
    unsigned serial = 0;
    int signalCount = 0;
    wchar_t computer[256];
    DWORD computerLength = sizeof(computer) / sizeof(computer[0]);
    wchar_t image[MAX_PATH], root[4] = {0, L':', L'\\', 0};
    UINT firmwareSize = 0;
    unsigned char *firmware = 0;
    unsigned char digest[32];
    int ok = 0;

    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, 0, 0) < 0)
        return 0;
    if (BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objectLength,
                          sizeof(objectLength), &resultLength, 0) < 0
        || !objectLength || objectLength > 65536u || !(object = HeapAlloc(GetProcessHeap(), 0, objectLength))
        || BCryptCreateHash(algorithm, &hash, object, objectLength, 0, 0, 0) < 0)
        goto done;

    /* Keep the legacy domain's trailing zero byte for enrolled digest stability. */
    if(BCryptHashData(hash, (PUCHAR)"BTW-OBLIVION-HW-V1", 19, 0)<0 ||
       BCryptHashData(hash, (PUCHAR)policySalt, (ULONG)strlen(policySalt), 0)<0)goto done;

    image[0] = 0;
    if (GetModuleFileNameW(0, image, MAX_PATH) >= 3) {
        root[0] = image[0];
        if (GetVolumeInformationW(root, 0, 0, &serial, 0, 0, 0, 0)) {
            if(BCryptHashData(hash, (PUCHAR)&serial, sizeof(serial), 0)<0)goto done;
            ++signalCount;
        }
    }
    if (GetComputerNameW(computer, &computerLength)) {
        if(BCryptHashData(hash, (PUCHAR)computer, computerLength * sizeof(wchar_t), 0)<0)goto done;
        ++signalCount;
    }
    firmwareSize = GetSystemFirmwareTable(0x52534d42u, 0, 0, 0);
    if (firmwareSize > 0 && firmwareSize <= OBLIVION_MAX_FIRMWARE
        && (firmware = HeapAlloc(GetProcessHeap(), 0, firmwareSize))) {
        UINT got = GetSystemFirmwareTable(0x52534d42u, 0, firmware, firmwareSize);
        if (got == firmwareSize) {
            if(BCryptHashData(hash, firmware, firmwareSize, 0)<0)goto done;
            ++signalCount;
        }
    }
    /* At least one documented machine signal must exist. */
    if (signalCount < 1) goto done;
    if (BCryptFinishHash(hash, digest, sizeof(digest), 0) < 0) goto done;
    hex_digest(digest, hardwareDigest);
    ok = 1;
done:
    if (firmware) HeapFree(GetProcessHeap(), 0, firmware);
    if (hash) BCryptDestroyHash(hash);
    if (object) HeapFree(GetProcessHeap(), 0, object);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    return ok;
}

static int make_core_file_digest(void)
{
 wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(coreModule,path,MAX_PATH);
 if(!n||n>=MAX_PATH)return 0;
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(file==INVALID_HANDLE_VALUE)return 0;
 BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;PUCHAR object=0;
 DWORD bytes=0,result=0;unsigned char chunk[16384],digest[32];int ok=0;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,0,0)<0)goto done;
 if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&bytes,sizeof(bytes),&result,0)<0||!bytes||bytes>65536)goto done;
 object=HeapAlloc(GetProcessHeap(),0,bytes);if(!object)goto done;
 if(BCryptCreateHash(alg,&hash,object,bytes,0,0,0)<0)goto done;
 for(;;){DWORD got=0;if(!ReadFile(file,chunk,sizeof(chunk),&got,0))goto done;if(!got)break;
  if(BCryptHashData(hash,chunk,got,0)<0)goto done;}
 if(BCryptFinishHash(hash,digest,32,0)>=0){hex_digest(digest,coreFileDigest);ok=1;}
 done:if(hash)BCryptDestroyHash(hash);if(object)HeapFree(GetProcessHeap(),0,object);
 if(alg)BCryptCloseAlgorithmProvider(alg,0);CloseHandle(file);return ok;
}

static void send_capability_report(unsigned challenge)
{
    if (!sendServerCommand || !hardwareDigest[0] || !challenge) return;
    char proofInput[512];
    _snprintf(proofInput, sizeof(proofInput), "BTW-OBLIVION-PROOF-V3|%u|%u|%u|%u|%s|%s|%s",
              challenge, OBLIVION_VERSION, OBLIVION_CAPS, getCoreVersion ? getCoreVersion() : 0, hardwareDigest, coreFileDigest, policySalt);
    proofInput[sizeof(proofInput) - 1] = 0;
    if (!make_text_digest(proofInput, proofDigest)) return;
    char command[256];
    unsigned coreVersion = getCoreVersion ? getCoreVersion() : 0;
    if (!coreVersion) return;
    _snprintf(command, sizeof(command), "/btwoblivion %u %u %u %s %s %u %u %s",
              OBLIVION_PROTOCOL, OBLIVION_VERSION, OBLIVION_CAPS, hardwareDigest, proofDigest, challenge, coreVersion, coreFileDigest);
    command[sizeof(command) - 1] = 0;
    if (sendServerCommand(command)) {
        reported = 1;
        ++attempts;
    }
}

#ifndef BTW_OBLIVION_EMBEDDED
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        selfModule = instance;
        DisableThreadLibraryCalls(instance);
    }
    return TRUE;
}
#endif

#include "drop_native.h"
#include "drop_gui57.h"
#include "oblivion_host152.h"
#include "oblivion_native152.h"

BTW_MODULE_API unsigned Oblivion_GetVersion(void) { return OBLIVION_VERSION; }
BTW_MODULE_API unsigned Oblivion_GetBuild(void) { return OBLIVION_BUILD; }
BTW_MODULE_API unsigned Oblivion_GetStatus(void) { return oblivionStatus; }
BTW_MODULE_API unsigned Oblivion_GetDropStatus(void) { return obl_drop_status(); }
BTW_MODULE_API unsigned Oblivion_GetCapabilities(void) { return OBLIVION_CAPS; }

BTW_MODULE_API int Oblivion_Initialize(void)
{
    if (oblivionStatus&OBLIVION_STATUS_REFUSED)return 0;
    if (initialized)return 1;
    wchar_t directory[MAX_PATH],ini[MAX_PATH];
    module_path(directory,MAX_PATH);if(!directory[0])return 0;
    wcscpy(logPath,directory);wcscat(logPath,L"Oblivion.log");
    wcscpy(ini,directory);wcscat(ini,L"BTWCore.ini");
    logEnabled=GetPrivateProfileIntW(L"Oblivion",L"Log",1,ini)!=0;
    dropEnabled=GetPrivateProfileIntW(L"Oblivion",L"Enabled",1,ini)!=0;
    coreModule = GetModuleHandleW(L"BTWCore.dll");
    if (!coreModule) return 0;
    FARPROC p = GetProcAddress(coreModule, "BTWCore_GetVersion");
    memcpy(&getCoreVersion, &p, sizeof(getCoreVersion));
    p = GetProcAddress(coreModule, "BTWSkills_GetSessionMarker");
    memcpy(&getSessionMarker, &p, sizeof(getSessionMarker));
    p = GetProcAddress(coreModule, "BTWSkills_SendServerCommand");
    memcpy(&sendServerCommand, &p, sizeof(sendServerCommand));
    p = GetProcAddress(coreModule, "BTWSkills_GetSessionChallenge");
    memcpy(&getSessionChallenge, &p, sizeof(getSessionChallenge));
    p = GetProcAddress(coreModule,"BTWCore_IsReady");memcpy(&isCoreReady,&p,sizeof(isCoreReady));
    if (!getCoreVersion || getCoreVersion()<0x00030635u || !getSessionMarker || !getSessionChallenge || !sendServerCommand || !isCoreReady) {
        oblivionStatus|=OBLIVION_STATUS_REFUSED;oblivion_log("REFUSED: compatible BTWCore exports unavailable.");return 0;
    }
    oblivionHost=GetModuleHandleW(0);
    if(!oblivionHost||!oblivion_check_host()) {
        oblivionStatus|=OBLIVION_STATUS_REFUSED;oblivion_log("REFUSED: unsupported client EXE SHA-256.");return 0;
    }
    reuseEmbeddedProof=coreModule!=selfModule&&GetProcAddress(coreModule,"Oblivion_Tick")!=0;
    if(reuseEmbeddedProof) {
        oblivionStatus|=OBLIVION_STATUS_EMBEDDED_PROOF;
        oblivion_log("PROOF: existing embedded Oblivion report retained; no duplicate hardware report.");
    } else {
        load_policy_salt();if(!make_hardware_digest()||!make_core_file_digest()) {
            oblivionStatus|=OBLIVION_STATUS_REFUSED;oblivion_log("REFUSED: capability digest unavailable.");return 0;
        }
    }
    if(dropEnabled&&!obl_drop_prepare(oblivionHost,sendServerCommand,getSessionMarker,isCoreReady,oblivion_log)) {
        oblivionStatus|=OBLIVION_STATUS_REFUSED;oblivion_log("REFUSED: native drop ABI/prepare mismatch.");return 0;
    }
    if(!dropEnabled)oblivionStatus|=OBLIVION_STATUS_DISABLED;
    oblivionStatus|=OBLIVION_STATUS_PREPARED;
    startedAt = GetTickCount64();
    lastAttemptAt = 0;
    attempts = 0;
    lastMarker = 0;
    lastChallenge = 0;
    reported = 0;
    initialized = 1;
    return 1;
}

BTW_MODULE_API int Oblivion_Activate(void) {
    if(!initialized||(oblivionStatus&OBLIVION_STATUS_REFUSED)||!isCoreReady||!isCoreReady())return 0;
    (void)OblivionTime_Initialize();
    if(!dropEnabled)return 1;
    if(!obl_drop_gui_prepare57()) {
        oblivion_log("DROP59: MyGUI unavailable or unsupported; activation will retry on main thread.");return 0;
    }
    if(!obl_drop_activate()) {
        oblivionStatus|=OBLIVION_STATUS_REFUSED;oblivion_log("REFUSED: drop activation failed; DLL retained for safe rollback.");return 0;
    }
    oblivionStatus|=OBLIVION_STATUS_ACTIVE;return 1;
}

BTW_MODULE_API int Oblivion_Shutdown(void) {
    if(!obl_drop_shutdown()){oblivion_log("SHUTDOWN: hook/unwind ownership changed; keep DLL loaded.");return 0;}
    if(!OblivionTime_Shutdown())return 0;
    obl_drop_gui_shutdown57();
    oblivionStatus=0;initialized=0;return 1;
}

BTW_MODULE_API void Oblivion_Tick(void)
{
    if (!initialized || !getSessionMarker || !sendServerCommand) return;
    OblivionTime_Tick();
    if(dropEnabled){obl_drop_gui_prewarm61();obl_drop_tick();}
    if(reuseEmbeddedProof)return;
    /* RC99 proof precedes account login and is independent of drop-GUI activation. */
    ULONGLONG now = GetTickCount64();
    if (now - startedAt < 1500) return;
    unsigned marker = getSessionMarker();
    unsigned challenge = getSessionChallenge();
    if (marker && challenge && (marker != lastMarker || challenge != lastChallenge)) {
        lastMarker = marker;
        lastChallenge = challenge;
        reported = 0;
        attempts = 0;
    }
    /* One report per session, with a bounded retry window for auth races. */
    if (!reported && challenge && attempts < 6 && (lastAttemptAt == 0 || now - lastAttemptAt >= 2000)) {
        lastAttemptAt = now;
        send_capability_report(challenge);
    }
}
