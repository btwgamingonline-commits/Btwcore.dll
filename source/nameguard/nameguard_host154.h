#ifndef BTW_NAMEGUARD_HOST154_H
#define BTW_NAMEGUARD_HOST154_H
#define BTW_NAMEGUARD154_ATTACH 0x42574E47
#define BTW_NAMEGUARD154_ABI 1u
#define BTW_NAMEGUARD154_NAME_CAPACITY 128u
typedef struct {
 unsigned size,abi;
 void (*reset)(void);
 int (*check)(const char*,char*,unsigned);
 int (*shutdown)(void);
} BtwNameGuardHost154;
/* check(): -1 disabled, 0 pending, 1 free, 2 canonical, 3 invalid,
   4 conflict, 5 endpoint failure. Output only on matching approval. */
#endif
