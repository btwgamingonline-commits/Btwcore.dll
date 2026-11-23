local core   = require('openmw.core')
local types  = require('openmw.types')
local world  = require('openmw.world')
local I      = require('openmw.interfaces')
local shared = require('scripts.potionanim_shared')

local WATCHER = "scripts/potionanim_watcher.lua"

-- a requested animation that never reports back is released after this long
local REQUEST_WATCHDOG = 12.0
-- margin on top of the runtime the watcher reports
local ANIM_GRACE       = 1.0

local cachedSettings = {
    NPC_ENABLE             = shared.DEFAULTS.NPC_ENABLE,
    NPC_ANIMATION_COOLDOWN = shared.DEFAULTS.NPC_TIMING.COOLDOWN,
    NPC_ANIMATION_SPEED    = shared.DEFAULTS.NPC_TIMING.SPEED,
    NPC_SOUND_ENABLE       = shared.DEFAULTS.NPC_SOUND_ENABLE,
    NPC_SOUND_VOLUME       = shared.DEFAULTS.NPC_SOUND.VOLUME,
    NPC_SOUND_PITCH        = shared.DEFAULTS.NPC_SOUND.PITCH,
}

-- player consecutive-drink lockout
local playerDrinking = false

-- actor.id -> expiry time of the animation currently running on that actor
local npcAnim = {}

-- won't work from the inventory
local function blockConsecutiveUsage(item, actor)
    if not types.Player.objectIsInstance(actor) then return end
    if playerDrinking then return false end
end

I.ItemUsage.addHandlerForType(types.Potion, blockConsecutiveUsage)
I.ItemUsage.addHandlerForType(types.Ingredient, blockConsecutiveUsage)

local function onPlayerDrinkStart()
    playerDrinking = true
end

local function onPlayerDrinkEnd()
    playerDrinking = false
end

-- NPC ANIMATION STATE

local function isActorAnimating(actor)
    if not actor then return false end
    local expires = npcAnim[actor.id]
    if not expires then return false end
    if core.getSimulationTime() >= expires then
        npcAnim[actor.id] = nil
        return false
    end
    return true
end

local function markBusy(actor, duration)
    npcAnim[actor.id] = core.getSimulationTime() + duration
end

local function clearBusy(actor)
    if not actor then return end
    npcAnim[actor.id] = nil
end

-- another mod is mid-animation on this actor
local function foreignAnimBusy(actor)
    local pa = I.PickupAnim
    if pa and pa.isActorAnimating and pa.isActorAnimating(actor) then return true end
    return false
end

local function ensureWatcher(actor)
    if actor:hasScript(WATCHER) then return true end
    if not (types.NPC.objectIsInstance(actor) or types.Creature.objectIsInstance(actor)) then
        return false
    end
    actor:addScript(WATCHER)
    actor:sendEvent("PotionAnim_SettingsUpdated", cachedSettings)
    return true
end

--==================================================================================
-- Public modder API (global scripts)
--   I.PotionAnim.playForActor(actor, "cigar", { speed = 1.2 })
-- local scripts go through core.sendGlobalEvent("PotionAnim_RequestNpcAnim", {...})

-- options: speed, loops, mesh (vfx model override), sound (false to own the audio)
local function playForActor(actor, key, options)
    options = options or {}
    if not actor or not actor:isValid() then return false end
    if types.Player.objectIsInstance(actor) then return false end
    if types.Actor.isDead(actor) then return false end
    if isActorAnimating(actor) then return false end
    if foreignAnimBusy(actor) then return false end
    if not ensureWatcher(actor) then return false end

    markBusy(actor, REQUEST_WATCHDOG)

    actor:sendEvent("PotionAnim_NpcPlayAnim", {
        key   = key or "potion",
        speed = options.speed,
        loops = options.loops,
        mesh  = options.mesh,
        sound = options.sound,
    })
    return true
end

local function onRequestNpcAnim(data)
    if not data then return end
    playForActor(data.actor, data.key, {
        speed = data.speed,
        loops = data.loops,
        mesh  = data.mesh,
        sound = data.sound,
    })
end

local function onNpcAnimStart(data)
    local actor = data and data.actor
    if not actor then return end
    markBusy(actor, (data.duration or 1.0) + ANIM_GRACE)
end

local function onNpcAnimEnd(data)
    clearBusy(data and data.actor)
end

-- HANDLERS

local function onActorActive(actor)
    if types.Player.objectIsInstance(actor) then return end
    -- creatures don't drink potions
    if not types.NPC.objectIsInstance(actor) then return end
    if not actor:hasScript(WATCHER) then
        actor:addScript(WATCHER)
    end
    actor:sendEvent("PotionAnim_SettingsUpdated", cachedSettings)
end

local function onWatcherInactive(data)
    local actor = data and data.actor
    if not actor then return end
    clearBusy(actor)
    if actor:isValid() and actor:hasScript(WATCHER) then
        actor:removeScript(WATCHER)
    end
end

local function onSettingsUpdated(newSettings)
    if not newSettings then return end
    cachedSettings = newSettings
    for _, actor in ipairs(world.activeActors) do
        if actor:hasScript(WATCHER) then
            actor:sendEvent("PotionAnim_SettingsUpdated", newSettings)
        end
    end
end

local function onLoad()
    npcAnim = {}
end

return {
    interfaceName = "PotionAnim",
    interface = {
        version          = 1,
        isActorAnimating = isActorAnimating,
        playForActor     = playForActor,
    },
    engineHandlers = {
        onActorActive = onActorActive,
        onInit        = onLoad,
        onLoad        = onLoad,
    },
    eventHandlers = {
        PotionAnim_WatcherInactive  = onWatcherInactive,
        PotionAnim_SettingsUpdated  = onSettingsUpdated,
        PotionAnim_PlayerDrinkStart = onPlayerDrinkStart,
        PotionAnim_PlayerDrinkEnd   = onPlayerDrinkEnd,
        PotionAnim_RequestNpcAnim   = onRequestNpcAnim,  -- local scripts -> global
        PotionAnim_NpcAnimStart     = onNpcAnimStart,    -- watcher -> global
        PotionAnim_NpcAnimEnd       = onNpcAnimEnd,
    },
}