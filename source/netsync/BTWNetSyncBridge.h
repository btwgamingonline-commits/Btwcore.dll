#ifndef BTW_NETSYNC_BRIDGE_H
#define BTW_NETSYNC_BRIDGE_H

#define BTWNETSYNC_BRIDGE_ABI 0x00010000u
/* One identity for the embedded implementation and its Core load gate. */
#define BTWNETSYNC_VERSION 0x00010500u
#define BTWNETSYNC_BUILD 98u
#define BTWNETSYNC_FAMILY_MAGIC 1u
#define BTWNETSYNC_FAMILY_ARROW 2u
#define BTWNETSYNC_FAMILY_CAST  3u
#define BTWNETSYNC_FAMILY_MELEE 4u
#define BTWNETSYNC_ANIM_REMOTE  0x01u
#define BTWNETSYNC_ANIM_PAIRED  0x02u
#define BTWNETSYNC_ANIM_LEFT    0x04u
#define BTWNETSYNC_ANIM_RIGHT   0x08u
#define BTWNETSYNC_WEAPON_LEFT  0x10u
#define BTWNETSYNC_WEAPON_PAIRED 0x20u
#define BTWNETSYNC_WEAPON_DRAWN 0x40u

typedef int (*BTWNetSyncFilterDirectionFn)(unsigned family,int projectileId,float dt,const float inDir[3],float outDir[3]);
typedef int (*BTWNetSyncFilterAnimationFn)(void *anim,unsigned family,unsigned flags,float *speedmult,float *startpoint,const char *group,const char *start);

/* Synchronous remote equipment context; -1 outside received equip call. */
typedef int (*BTWNetSyncRemoteEquipSlotFn)(const void *nativeItemId,const void *actorPtr);

/* Remote equipment arrives before the engine may invoke showWeapons. Combat
 * reports the live animation/carrier state so the embedded pose bridge can
 * associate the left item with the same remote actor generation. The setter
 * retains only opaque identities and bounded scalar metadata; it never owns or
 * dereferences engine pointers. */
typedef void (*BTWNetSyncRemoteWeaponPoseFn)(void *anim,void *actor,unsigned flags,short weaponType);

#endif
