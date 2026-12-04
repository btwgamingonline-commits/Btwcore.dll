#ifndef BTW_NECROMANCER44_H
#define BTW_NECROMANCER44_H

/* Embedded in BTWCore. Input comes from the engine's bound actions, on the
 * gameplay thread; this module never polls raw mouse state or installs hooks. */
#define BTW_NECRO_ABI 0x00020000u
#define BTW_NECRO_LMB 1u
#define BTW_NECRO_RMB 2u
typedef struct BtwNecroHost {
    unsigned abi, size;
    int (*eligible)(void);
    int (*alive)(void);
    unsigned (*cellSerial)(void);
    int (*aimPoint)(float out[3]);
    int (*sendCommand)(const char *command);
    void (*resetLocalAI)(void);
    int (*readResetRevision)(unsigned *revision);
    void (*showMarker)(const float point[3], int active);
    unsigned long long (*nowMs)(void);
} BtwNecroHost;

int BTWNecromancer_Initialize(const BtwNecroHost *host);
int BTWNecromancer_Input(unsigned button, int down);
void BTWNecromancer_Tick(void);
void BTWNecromancer_Shutdown(void);

#endif
