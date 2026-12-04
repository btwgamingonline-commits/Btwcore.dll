-- FINAL SERVER SCRIPTS 104 (client remains BTWCore 3.6.103).
-- Single entry point: scripts/customScripts.lua. Restart the server after install.
-- jsonInterface paths "custom/..." resolve below tes3mp.GetModDir() == data/.
-- No login inventory scanner, runtime player-JSON rollback, legacy event scheduler,
-- legacy auction/Boosty or second resurrection system is loaded here.
-- Second Life must register before the optional Healer bleedout fallback.
require("custom.btwSecurityGate")
require("custom.btwTimerCompat230").Install()
require("custom.DataManager")
require("custom.DecorateScript")
require("custom.kanaHousing")
require("custom.playerMainMenu")
require("custom.custom_ExperienceCrystals")
require("custom.potionLimiter")
require("custom.playerKillCount.main")
require("custom.Craft")
require("custom.Resurrect")
require("custom.fractionsWars")
require("custom.ShutdownServer")
require("custom.instances")
require("custom.mageclass_mark")
require("custom.teamGroup")
require("custom.necromancerControl")
require("custom.weaponMastery")
require("custom.Healer")
require("custom.btwCoreIntegration")
