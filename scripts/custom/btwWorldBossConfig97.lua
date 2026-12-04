-- Seconds. Coordinates are deliberate placeholders: enable only filled rows.
return {
 firstPvPSeconds=7200, bossAfterPvPSeconds=1800, bossLifetimeSeconds=3600,
 afterBossBeforePvESeconds=18000, respawnAfterPvESeconds=3600,
 rewardRadius=2000, rewardMultiplier=10, publishHeartbeatSeconds=10,
 variants={'Tier_5_skeleton_aldreda','Tier_5_golden_saint'},
 spawnPoints={
  {enabled=true,cell='0, 0',posX=0,posY=0,posZ=0,rotX=0,rotY=0,rotZ=0},
  {enabled=true,cell='0, 0',posX=0,posY=0,posZ=0,rotX=0,rotY=0,rotZ=0},
  {enabled=true,cell='0, 0',posX=0,posY=0,posZ=0,rotX=0,rotY=0,rotZ=0},
 },
 -- Interior points may additionally set mapX/mapY to an exterior map anchor.
}
