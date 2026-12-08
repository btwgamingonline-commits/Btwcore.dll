#pragma once
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32)
#define BTW_SDK_API __declspec(dllexport)
#else
#define BTW_SDK_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef struct btw_container btw_container;
typedef struct btw_update_plan btw_update_plan;
enum btw_status { BTW_OK = 0, BTW_ERROR = -1, BTW_INVALID_ARGUMENT = -2,
                  BTW_NOT_FOUND = -3, BTW_READ_ONLY = -4, BTW_CANCELLED = -5 };
enum btw_entry_kind { BTW_FILE = 1, BTW_DIRECTORY = 2 };
typedef struct btw_file_info { uint64_t size; uint32_t kind; uint32_t writable; } btw_file_info;
typedef int (*btw_entry_callback)(void *user, const char *utf8_path, const btw_file_info *info);
// UTF-8 local paths, or caller-owned seekable SAF descriptors. The Windows EXE
// is parsed as data; never executed. SDK retains a duplicate of the container FD.
BTW_SDK_API int btw_container_open_paths(const char *container_path, const char *bound_exe_path,
                                       int writable, btw_container **result);
BTW_SDK_API int btw_container_open_fds(int container_fd, int bound_exe_fd, int writable, btw_container **result);
BTW_SDK_API void btw_container_retain(btw_container *);
BTW_SDK_API void btw_container_release(btw_container *);
// Relative logical paths within BTW. Empty path is root for stat/list.
BTW_SDK_API int btw_container_stat(btw_container *, const char *, btw_file_info *);
BTW_SDK_API int btw_container_read_at(btw_container *, const char *, uint64_t offset,
                                    void *destination, size_t capacity, size_t *bytes_read);
BTW_SDK_API int btw_container_entries(btw_container *, btw_entry_callback, void *user);
BTW_SDK_API int btw_container_list(btw_container *, const char *directory, btw_entry_callback, void *user);
// Encrypted whole-file journal; inherited mutable-path allowlist, max 64 MiB/file.
BTW_SDK_API int btw_container_store(btw_container *, const char *, const void *, size_t);
BTW_SDK_API int btw_container_delete(btw_container *, const char *);
BTW_SDK_API int btw_container_verify_all(btw_container *);
// Public metadata only: format/product/build/version/client/fileCount/writable/
// engineRequired. required includes NUL; NULL/0 queries capacity. No keys returned.
BTW_SDK_API int btw_container_describe(btw_container *, char *, size_t, size_t *required);
BTW_SDK_API const char *btw_container_last_error(void);
// Active singleton owns a reference. Acquired contexts must be released.
BTW_SDK_API void btw_container_set_active(btw_container *);
BTW_SDK_API btw_container *btw_container_acquire_active(void);
// Additive update ABI. Metadata/ZIP remain encrypted/private; keys never leave
// native code. Callback nonzero continues, zero cancels. Do not reenter context
// functions from the callback. Candidate is a NEW EMPTY seekable RW descriptor,
// distinct from source/ZIP. Old container is never modified by apply.
typedef int (*btw_update_progress)(void *user,const char *phase,uint64_t done,uint64_t total,const char *path);
BTW_SDK_API int btw_container_update_channel(btw_container*,char*,size_t,size_t*);
BTW_SDK_API int btw_update_plan_create(btw_container*,const char *kind,int metadata_fd,btw_update_plan**);
BTW_SDK_API void btw_update_plan_retain(btw_update_plan*);
BTW_SDK_API void btw_update_plan_release(btw_update_plan*);
BTW_SDK_API int btw_update_plan_describe(btw_update_plan*,char*,size_t,size_t*);
BTW_SDK_API int btw_update_validate_zip(btw_update_plan*,int zip_fd,btw_update_progress,void*);
BTW_SDK_API int btw_update_apply_to_fd(btw_update_plan*,int zip_fd,int candidate_fd,btw_update_progress,void*);
#ifdef __cplusplus
}
#endif
