-- RC74: linked Quest/Adventures use current-account saves only; no JSON backup restoration or Player loader replacement.
-- Load once at the END of existing customScripts.lua. Player/JSON backend must exist.
require("custom.btwSecurityGate")
local containers=require("custom.btwContainerPolicy78")
local guard = require("custom.btwInventoryDrop")
local names = require("custom.btwNameGuard")
local oblivion = require("custom.oblivion")
local oblivionTime = require("custom.btwOblivionTime")
local quest = require("custom.btwQuest")
-- TradeHouse's old entry also published this legacy config field. Preserve it
-- for external server scripts when removing the redundant direct alias load.
disallowedDropCells = require("custom.btwAuctionConfig").disallowedDropCells
local auction=require("custom.btwAuction")
require("custom.btwCraft186")
local boosty=require("custom.btwBoosty86")
require("custom.CombinedEvents")
require("custom.btwActorRespawn98")
-- quest.pickups.ashContainerValidator=require("custom.BTWAshRemains").ValidateContainer
local npcSales=require("custom.btwNpcSalePurge90")
local entitySync=require("custom.BTWEntitySync")
local syncManager=require("custom.btwSyncManager")
-- Existing customScripts.lua may already have loaded this module via require.
local instancesReady, instancesResult=pcall(require,"custom.instances")
if not instancesReady and tes3mp.LogMessage then
    tes3mp.LogMessage(enumerations.log.ERROR,"[BTWCore] instances.lua: "..tostring(instancesResult))
end
customEventHooks.registerHandler("OnServerPostInit",function(status)
    if not status or (status.validDefaultHandler~=false and status.validCustomHandlers~=false) then
        syncManager.Initialize()
    end
end)
customEventHooks.registerHandler("OnServerExit",syncManager.Shutdown)
oblivion.Drop.InstallFirstValidators()
auction.InstallFirstValidators()
npcSales.InstallLast()
return {containers=containers,inventory=guard, names=names, oblivion=oblivion, oblivionTime=oblivionTime, quest=quest, auction=auction, boosty=boosty, npcSales=npcSales}
