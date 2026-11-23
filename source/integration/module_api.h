#ifndef BTW_MODULE_API_H
#define BTW_MODULE_API_H
/* RC50 permanent rule: submodules never expose Windows DLL exports.
 * Only BTWSkills_Load and BTWShop_Load retain the existing EXE ABI. */
#define BTW_MODULE_API
#if defined(BTW_CORE_PRIVATE) && !defined(BTW_CORE_RESOLVER)
#define GetProcAddress BTWCore_ResolveProc
#endif
#endif
