#ifndef BTW_OBLIVION_HOST152_H
#define BTW_OBLIVION_HOST152_H
#define BTW_OBLIVION152_ATTACH 0x42574F42
#define BTW_OBLIVION152_ABI 2u
#define BTW_OBLIVION152_ID 128u
typedef struct {
 char ref[129], soul[129];
 int count, charge;
 unsigned enchantmentBits;
} BtwOblivionItem152;
typedef struct {
 unsigned size, abi;
 int (*global)(const char*,int*);
 int (*send)(const char*);
 int (*connected)(void);
 int (*inventoryOpen)(void);
 void (*view)(int,int,int,int);
 void (*closeView)(void);
 int (*viewReady)(void);
 int (*clockView)(const char*,int,int,int,int,int);
 int (*request)(const BtwOblivionItem152*);
 void (*observe)(int,const BtwOblivionItem152*,unsigned);
 int (*answer)(int);
 void (*tick)(void);
 void (*reset)(void);
 void (*shutdown)(void);
} BtwOblivionHost152;
#endif
