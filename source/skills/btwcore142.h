#ifndef BTW_NATIVE_SPELLFORGE_142
#define BTW_NATIVE_SPELLFORGE_142
#include <stdint.h>
#define BTW142_ATTACH 0x42571420
#define BTW142_ABI 1u
#define BTW142_CLASSES 9
#define BTW142_NODES 31
#define BTW142_COMMON 9
enum { BTW142_SYNC, BTW142_LEARN, BTW142_ACTIVATE, BTW142_MASTERY,
       BTW142_COMMON_LEARN, BTW142_POINT, BTW142_RESET };
typedef struct {
 const char *name, *description;
 int maxRank;
} Btw142Node;
typedef struct {
 int nonce, status, revision, current, points, tradePay, signRevision;
 int rank[BTW142_CLASSES][BTW142_NODES], mastery[BTW142_CLASSES], common[BTW142_COMMON];
 uint32_t active[BTW142_CLASSES];
 int resources[5], pointCost[5], resetCost[5], masteryCost[BTW142_CLASSES][5],
     skillCost[BTW142_NODES][5], commonCost[BTW142_COMMON][5];
 char sign[181];
} Btw142State;
/* All operations run synchronously on the GUI thread. No C++ objects cross the boundary. */
typedef struct {
 uint32_t size, abi;
 int (*global)(const char *,int *);
 int (*send)(const char *);
 int (*snapshot)(Btw142State *);
 int (*request)(int,int,int,int);
 int (*node)(int,int,Btw142Node *);
} Btw142Bridge;
#endif
