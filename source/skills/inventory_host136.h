#ifndef BTW_INVENTORY_HOST136_H
#define BTW_INVENTORY_HOST136_H
#include <stdint.h>
#define BTW_INVENTORY136_REQUEST 0x42574936
#define BTW_INVENTORY136_VERSION 1u
/* Order: inventory, map, magic, stats. All fields are Win64-independent. */
typedef struct { int32_t x,y,w,h; } BtwInventoryRect136;
typedef struct {
    uint32_t size, version, processed, changed;
    int32_t width, height;
    BtwInventoryRect136 rect[4];
} BtwInventoryRequest136;
#endif
