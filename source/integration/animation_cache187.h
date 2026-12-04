#ifndef BTW_ANIMATION_CACHE187_H
#define BTW_ANIMATION_CACHE187_H
/* A city can update more than 128 NPC animations in one traversal. Keep
 * numeric identities in a bounded table. Searches never walk the whole
 * actor population, and cached identities are never dereferenced. */
#define BTW_ANIMATION_CACHE_CAP187 4096u
#define BTW_ANIMATION_CACHE_PROBES187 32u
static unsigned btw_animation_hash187(void *animation){
    uint64_t key=(uint64_t)(uintptr_t)animation;
    key^=key>>33;
    key*=0xff51afd7ed558ccdULL;
    key^=key>>33;
    key*=0xc4ceb9fe1a85ec53ULL;
    key^=key>>33;
    return (unsigned)key&(BTW_ANIMATION_CACHE_CAP187-1u);
}
#endif
