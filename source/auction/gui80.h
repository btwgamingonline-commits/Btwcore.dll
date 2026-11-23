#ifndef BTW_AUCTION_GUI80_H
#define BTW_AUCTION_GUI80_H
#include <stddef.h>
/* Internal native chat -> GUI frame notice path; does not consume chat. */
void BTWAuctionGUI_Notice119(const char*,size_t);
int BTWAuctionGUI_Start80(void);
void BTWAuctionGUI_Frame80(float);
int BTWAuctionGUI_Input80(int);
void BTWAuctionGUI_Shutdown80(void);
#endif
