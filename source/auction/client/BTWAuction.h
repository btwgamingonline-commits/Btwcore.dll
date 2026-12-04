#ifndef BTW_AUCTION_H
#define BTW_AUCTION_H
#include <stdint.h>
#include <stddef.h>
#if defined(_WIN32) && defined(BTW_AUCTION_BUILD)
#define BA_API __declspec(dllexport)
#else
#define BA_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define BA_ABI 0x00020001u
#define BA_CELLS 14
typedef struct {
 uint32_t id,version,count,price,currency,blocked,mine,busy;
 int32_t charge;double enchantmentCharge;
 char refId[161],soul[161],owner[256];
 char name[256],icon[256],model[256],stats[2048];
 uint32_t mode,endsIn,hasBid,myBid,minBid,bidCount;
 uint32_t costs116[5];
} BAItem;
typedef struct {
 uint32_t size,visible,ready,pending,marketPage,inventoryPage,marketTotal,inventoryTotal;
 uint32_t marketCount,inventoryCount,selectionSource,selectionIndex;
 uint32_t amount,price,currency,quoteToken,quoteSeconds,quoteCount,quotePrice,quoteCurrency,quoteKind;
 uint64_t balances[5];
 BAItem market[BA_CELLS],inventory[BA_CELLS];
 char status[512],quoteRef[161];
 uint32_t saleMode,durationSeconds,syncSeconds,quoteMode,quoteDuration,quoteDebit;
 uint32_t category,categoryPending;
 uint32_t offer116[5],quote116[5];
} BAFrame;
/* Host C ABI: no STL/MyGUI/OSG object crosses the DLL boundary. Call on the
 * game's main thread. Feed only server protocol rows, not arbitrary chat UI.
 * The complete engine implementation is in integration/OpenMWAuctionBridge.cpp.
 */
typedef struct {
 uint32_t size,abi;
 void *user;
 uint64_t (*milliseconds)(void*);
 int (*loggedIn)(void*);
 int (*send)(void*,const char*);
 void (*render)(void*,const BAFrame*);
 void (*modal)(void*,int);
 int (*resolve)(void*,BAItem*);
 void (*shutdown)(void*);
} BAHost;
enum BAAction {
 BA_OPEN=1,BA_CLOSE,BA_MARKET_PREV,BA_MARKET_NEXT,BA_INVENTORY_PREV,BA_INVENTORY_NEXT,
 BA_SELECT_MARKET,BA_SELECT_INVENTORY,BA_PREPARE,BA_CONFIRM,BA_CANCEL,BA_REFRESH,BA_CATEGORY
};
BA_API uint32_t BTWAuction_GetABI(void);
BA_API uint32_t BTWAuction_GetVersion(void);
BA_API int BTWAuction_Initialize(const BAHost*);
BA_API void BTWAuction_Tick(void);
BA_API void BTWAuction_Shutdown(void);
BA_API int BTWAuction_ServerMessage(const char*,size_t);
BA_API int BTWAuction_Action(uint32_t action,uint32_t value);
BA_API int BTWAuction_SetOffer(uint32_t amount,uint32_t price,uint32_t currency);
int BTWAuction_SetCurrency116(uint32_t amount,uint32_t price,uint32_t currency);
BA_API int BTWAuction_SetSale(uint32_t mode,uint32_t durationSeconds);
/* Call only after a native inventory envelope has reconciled the targeted server
 * counts and confirmed its synchronization sentinel. The host routes the p/o/w/s ACK commands onto the
 * ordered player/object/worldstate/system channels. Chat receipt alone is not inventory apply. */
BA_API int BTWAuction_InventoryApplied(uint32_t token);
BA_API int BTWAuction_InventoryFailed(uint32_t token);
BA_API const BAFrame* BTWAuction_GetFrame(void);
int BTWAuction_IsPassiveRefresh128(void);
#ifdef __cplusplus
}
#endif
#endif
