local self    = require('openmw.self')
local core    = require('openmw.core')
local types   = require('openmw.types')
local anim    = require('openmw.animation')
local async   = require('openmw.async')
local storage = require('openmw.storage')
local ambient = require('openmw.ambient')
local input   = require('openmw.input')
local camera  = require('openmw.camera')
local I       = require('openmw.interfaces')
local shared  = require('scripts.potionanim_shared')

-- CONSTANTS

local SETTINGS_SECTION      = "Settings_PotionAnimations_General"
local NPC_SETTINGS_SECTION  = "Settings_PotionAnimations_NPC"
local ITEM_SETTINGS_SECTION = "Settings_PotionAnimations_Items"

local DEFS = shared.NPC_ANIM_DEFS

local USER_ANIM_GROUPS = shared.ANIM_GROUPS

local ANIM_GROUP      = USER_ANIM_GROUPS["potion"]      -- default drink animation group (potions)
local INGRED_GROUP    = USER_ANIM_GROUPS["food"]        -- animation group for ingredients
local BUGMUSK         = USER_ANIM_GROUPS["bugmusk"]
local DRINKBONE_GROUP = USER_ANIM_GROUPS["beverage"]    -- custom mesh animation group
local SMOKEPIPE       = USER_ANIM_GROUPS["pipe"]
local SKOOMAPIPE      = USER_ANIM_GROUPS["skooma pipe"]
local SMOKE1R         = USER_ANIM_GROUPS["cigar"]
local SKOOMA_BONE     = DEFS["potion"].bone             -- Shield Bone
local VFX_BONE        = DEFS["food"].bone               -- Weapon Bone
local VFX_ID          = "potionanim_drink"

-- animation lengths
local SMOKEPIPE_TIME  = DEFS["pipe"].duration
local SKOOMAPIPE_TIME = DEFS["skooma pipe"].duration
local SMOKE1R_TIME    = DEFS["cigar"].duration
local EAT_VFX_TIME    = DEFS["food"].vfxTime

-- sound delays
local SOUND_DELAY                 = DEFS["food"].midDelay        -- standard delay for eating/misc
local ANIM_GROUP_SOUND_DELAY      = DEFS["potion"].midDelay      -- standard potions
local DRINKBONE_GROUP_SOUND_DELAY = DEFS["beverage"].midDelay    -- drinkbone group
local BUGMUSK_SOUND_DELAY         = DEFS["bugmusk"].midDelay     -- bugmusk
local SMOKEPIPE_DELAY             = DEFS["pipe"].midDelay        -- pipes
local SKOOMAPIPE_DELAY            = DEFS["skooma pipe"].midDelay -- skooma pipes
local SMOKE1R_DELAY               = DEFS["cigar"].midDelay       -- cigars

local CAMERA_MESH = {}

local function getPotionMeshForCamera()
    return CAMERA_MESH
end

local function resolveCameraMesh()
    if camera.getMode() == camera.MODE.FirstPerson then
        return shared.MESHES.STANDARD_POTION
    end
    return shared.MESHES.STANDARD_POTION_3RD
end

local ANIM_PRIORITY_FULL = {
    [anim.BONE_GROUP.RightArm] = anim.PRIORITY.Scripted,
    [anim.BONE_GROUP.LeftArm]  = anim.PRIORITY.Scripted,
    [anim.BONE_GROUP.Torso]    = anim.PRIORITY.Scripted,
}
-- drink1l only animates the left hand, so RightArm is left out entirely here
local ANIM_PRIORITY_LEFT_ONLY = {
    [anim.BONE_GROUP.LeftArm] = anim.PRIORITY.Scripted,
    [anim.BONE_GROUP.Torso]   = anim.PRIORITY.Scripted,
}
local soundParams = { volume = 1.0, pitch = 1.0 }

local activeModEatables = {}
local activeCustomAnims = {}
local registeredAnims = {}

for modFileName, items in pairs(shared.MOD_SPECIFIC_EAT) do
    if core.contentFiles.has(modFileName) then
        for itemId, _ in pairs(items) do
            activeModEatables[itemId] = true
        end
    end
end

for modFileName, anims in pairs(shared.MOD_SPECIFIC_ANIM) do
    if core.contentFiles.has(modFileName) then
        for itemId, animGroup in pairs(anims) do
            activeCustomAnims[itemId] = animGroup
        end
    end
end

-- SETTINGS

local settings    = storage.playerSection(SETTINGS_SECTION)
local npcSettings = storage.playerSection(NPC_SETTINGS_SECTION)

local cachedGeneral = {}

local function refreshGeneral()
    cachedGeneral = settings:asTable() or {}
end

refreshGeneral()
settings:subscribe(async:callback(refreshGeneral))

local function cfg(key)
    local v = cachedGeneral[key]
    if v == nil then return shared.DEFAULTS[key] end
    return v
end

local function npcCfg(key)
    local v = npcSettings:get(key)
    if v == nil then return shared.DEFAULTS[key] end
    return v
end

local function broadcastNpcSettings()
    local sound  = npcCfg('NPC_SOUND')
    local timing = npcCfg('NPC_TIMING')
    core.sendGlobalEvent("PotionAnim_SettingsUpdated", {
        NPC_ENABLE             = npcCfg('NPC_ENABLE'),
        NPC_ANIMATION_COOLDOWN = timing.COOLDOWN,
        NPC_ANIMATION_SPEED    = timing.SPEED,
        NPC_SOUND_ENABLE       = npcCfg('NPC_SOUND_ENABLE'),
        NPC_SOUND_VOLUME       = sound.VOLUME,
        NPC_SOUND_PITCH        = sound.PITCH,
    })
end

npcSettings:subscribe(async:callback(function()
    broadcastNpcSettings()
end))

-- USER-DEFINED ITEM LISTS

local itemSettings  = storage.playerSection(ITEM_SETTINGS_SECTION)
local userBlacklist = {}
local userCustomAnims = {}

local function refreshUserLists()
    userBlacklist   = itemSettings:get('USER_BLACKLIST') or {}
    userCustomAnims = itemSettings:get('USER_MOD_SPECIFIC_ANIM') or {}
end

refreshUserLists()
itemSettings:subscribe(async:callback(refreshUserLists))

-- true if the item is a SunsDusk generated drink
local function isSdDrink(item)
    if not I.SunsDusk then return false end
    if not types.Potion.objectIsInstance(item) then return false end
    local record = types.Potion.records[item.recordId]
    return record ~= nil and record.mwscript == "sd_liquid_tracker"
end

-- true if the item is a SunsDusk cooked food item
local function isSdCooked(item)
    if not I.SunsDusk then return false end
    local _, typ = I.SunsDusk.isConsumable(item)
    return typ == "cooked" and cfg('SD').EAT_COOKED
end

-- SunsDusk blacklist check
local function sdBlacklisted(item)
    if not I.SunsDusk then return false end

    local _, typ = I.SunsDusk.isConsumable(item)
    if typ == "cooked" then
        return not cfg('SD').EAT_COOKED
    end

    if isSdDrink(item) then
        return not cfg('SD').SUPPORT
    end

    return false
end

-- resolve the model of an item's own record, across consumable types
local function recordModelFor(item)
    local rec
    if types.Ingredient.objectIsInstance(item) then
        rec = types.Ingredient.records[item.recordId]
    elseif types.Potion.objectIsInstance(item) then
        rec = types.Potion.records[item.recordId]
    end
    if rec and rec.model and rec.model ~= "" then
        return rec.model
    end
    return nil
end

-- true if the player carries any item whose record ID is a key of the given set
local function hasAnyOf(set)
    if not set then return false end

    for _, item in ipairs(types.Actor.inventory(self):getAll()) do
        if set[item.recordId] then
            return true
        end
    end

    return false
end

-- helper to check if the player has a skooma pipe in their inventory
local function hasSkoomaPipe()
    return hasAnyOf(shared.SKOOMA_PIPES)
end

-- helper to check if the player has a smoke pipe in their inventory
local function hasSmokePipe()
    return hasAnyOf(shared.SMOKE_PIPES)
end

-- MASTER CONSUMABLE RESOLVER
local function resolveConsumable(item)
    local itemId = item.recordId:lower()
    local isIngredient = types.Ingredient.objectIsInstance(item)
    
    local function getModel() return shared.INGRED_MESH[itemId] or recordModelFor(item) end

    -- player's and other mods' overrides
    local userKey = userCustomAnims[itemId] or registeredAnims[itemId]
    if userKey ~= nil then
        local group = USER_ANIM_GROUPS[userKey]
            or (type(userKey) == 'string' and userKey)
            or DRINKBONE_GROUP
        if group == SMOKEPIPE then
            return SMOKEPIPE, shared.MESHES.SMOKE, VFX_BONE, SMOKEPIPE_TIME, false, false, false, true
        elseif group == SKOOMAPIPE then
            return SKOOMAPIPE, shared.MESHES.SKOOMA_PIPE, SKOOMA_BONE, SKOOMAPIPE_TIME, false, false, true, false
        elseif group == SMOKE1R then
            return SMOKE1R, shared.MESHES.CIGAR, VFX_BONE, SMOKE1R_TIME, false, false, false, true
        elseif group == BUGMUSK then
            return BUGMUSK, shared.MESHES.BUGMUSK, VFX_BONE, nil, false, false, false, false
        elseif group == INGRED_GROUP then
            return INGRED_GROUP, getModel(), VFX_BONE, nil, true, false, false, false
        elseif group == DRINKBONE_GROUP then
            if cfg('MODEL_MESH_NONPOTION') then
                return DRINKBONE_GROUP, shared.DRINKBONE_MESH[itemId] or getModel(),
                       VFX_BONE, nil, false, false, false, false
            end
            return DRINKBONE_GROUP, shared.MESHES.GOBLET, VFX_BONE, nil, false, true, false, false
        elseif group == ANIM_GROUP then
            return ANIM_GROUP, getPotionMeshForCamera(), SKOOMA_BONE, nil, false, false, false, false
        end
        return group, getPotionMeshForCamera(), SKOOMA_BONE, nil, false, false, false, false
    end

    -- smoke items (hackle-lo, tanna leaf, etc.)
    if shared.SMOKE_ITEMS and shared.SMOKE_ITEMS[itemId] then
        if hasSmokePipe() then
            -- pipe in inventory -> custom pipe mesh + smokepipe anim + no shatter
            return SMOKEPIPE, shared.MESHES.SMOKE, VFX_BONE, SMOKEPIPE_TIME, false, false, false, true
        elseif shared.SMOKE_CIGAR_FALLBACK and shared.SMOKE_CIGAR_FALLBACK[itemId] then
            -- no pipe -> cigar anim, item's own mesh, smoke sound, no shatter
            return SMOKE1R, shared.MESHES.CIGAR, VFX_BONE, SMOKE1R_TIME, false, false, false, true
        else
            -- no pipe -> eat as ingredient
            return INGRED_GROUP, getModel(), VFX_BONE, nil, true, false, false, false
        end
    end

    -- moon sugar
   if shared.SKOOMA_ITEMS and shared.SKOOMA_ITEMS[itemId] then
        if hasSkoomaPipe() then
            -- pipe in inventory -> custom pipe mesh + skoomapipe anim + custom bong sound
            return SKOOMAPIPE, shared.MESHES.SKOOMA_PIPE, SKOOMA_BONE, SKOOMAPIPE_TIME, false, false, true, false
        else
            -- no pipe -> eat as ingredient
            return INGRED_GROUP, getModel(), VFX_BONE, nil, true, false, false, false
        end
    end

    -- dedicated mesh + drinkbone items
    if shared.DRINKBONE_MESH[itemId] then
        if cfg('MODEL_MESH_NONPOTION') then
            return DRINKBONE_GROUP, shared.DRINKBONE_MESH[itemId], VFX_BONE, nil, false, false, false, false
        else
            return DRINKBONE_GROUP, shared.MESHES.GOBLET, VFX_BONE, nil, false, true, false, false
        end
    end

    -- eating ingredients / food
    if isIngredient or isSdCooked(item) or activeModEatables[itemId] then
        return INGRED_GROUP, getModel(), VFX_BONE, nil, true, false, false, false
    end


    -- DRINKBONE_GROUP logic for SunsDusk drinks and other custom drinkbone mappings
    local isActualSdDrink = isSdDrink(item)
    local isSdDrinkGroup = isActualSdDrink or activeCustomAnims[itemId] == DRINKBONE_GROUP
    if isSdDrinkGroup then
        if cfg('MODEL_MESH_NONPOTION') then
            -- option ON: item's own mesh + drinkbone + sound
            return DRINKBONE_GROUP, getModel(), VFX_BONE, nil, false, isActualSdDrink, false, false
        else
            -- option OFF: Goblet + drinkbone + no sound (isSd = true suppresses shatter)
            return DRINKBONE_GROUP, shared.MESHES.GOBLET, VFX_BONE, nil, false, true, false, false
        end
    end

    -- bugmusk and other custom animations
    if activeCustomAnims[itemId] then
        local group = activeCustomAnims[itemId]
        -- cigars: item's own mesh, smoke sound, no shatter
        if group == SMOKE1R then
            return group, shared.MESHES.CIGAR, VFX_BONE, SMOKE1R_TIME, false, false, false, true
        end
        -- bugmusk2: item's own mesh
        if group == BUGMUSK then
            return group, shared.MESHES.BUGMUSK, VFX_BONE, nil, false, false, false, false
        end
        return group, shared.MESHES.STANDARD_POTION, VFX_BONE, nil, false, false, false, false
    end

    -- default potions
    return ANIM_GROUP, getPotionMeshForCamera(), SKOOMA_BONE, nil, false, false, false, false
end

-- ANIMATION STATE

local cooldownUntil      = 0
local hostileActors      = {} -- actors currently targeting the player, keyed by actor id
local animActive         = false
local activeGroup        = nil
local eatingActive       = false
local sdDrinkActive      = false
local skoomaActive       = false
local smokeActive        = false
local activeSkoomaFile   = nil
local activeSmokeFile    = nil
local customVfxBone      = VFX_BONE
local customVfxDuration  = nil
local animToken          = 0
local movementOverridden = false
local savedCameraMode    = nil
local povLockActive      = false
local activeConsumableId = nil
local stanceOverridden   = false
local savedStance        = nil
local switchedToThirdPerson = false -- when 1stp + preview, some shit happens
local savedLeftHandItem  = nil   -- shield/torch/etc. unequipped from CarriedLeft for drink1l, restored after
local leftHandRestoreToken = 0   -- guards the deferred async restore against a new drink starting first

local pending = nil

-- external API state (set by I.PotionAnim.playForItem)
local soundSuppressed    = false -- caller plays its own sound instead
local finishCallback     = nil   -- fired once when the animation ends

-- Inventory Camera
local function cameraHeldExternally()
    return camera.getMode() == camera.MODE.Static
end

local povLockSetupDone = false

local function applyPovLockSetup()
    if povLockSetupDone then return end
    povLockSetupDone = true

    if savedCameraMode == camera.MODE.FirstPerson and camera.getMode() == camera.MODE.Preview then
        switchedToThirdPerson = true
        camera.setMode(camera.MODE.ThirdPerson, true)
        I.Camera.enableStandingPreview('potionanim')
    elseif savedCameraMode == camera.MODE.FirstPerson then
        I.Camera.disableStandingPreview('potionanim')
    end
end

-- lock the player's perspective for the duration of the animation
local function beginPovLock()
    if not cfg('LOCK_POV') then return end
    if povLockActive then return end
    local mode = I.Camera.getPrimaryMode()
    if mode == camera.MODE.FirstPerson or mode == camera.MODE.ThirdPerson then
        savedCameraMode = mode
        povLockActive   = true
        povLockSetupDone = false

        if not cameraHeldExternally() then
            applyPovLockSetup()
        end
    end
end

-- enforce the saved perspective.
local function endPovLock()
    if not povLockActive then return end

    if povLockSetupDone and savedCameraMode == camera.MODE.FirstPerson and not switchedToThirdPerson then
        I.Camera.enableStandingPreview('potionanim')
    end

    povLockActive         = false
    povLockSetupDone      = false
    savedCameraMode       = nil
    switchedToThirdPerson = false
end

local function beginStanceOverride(group)
    if group == ANIM_GROUP then return end
    if not cfg('LOCK_WEAPON') then return end
    if stanceOverridden then return end
    savedStance = types.Actor.getStance(self)
    stanceOverridden = true
    types.Actor.setStance(self, types.Actor.STANCE.Nothing)
end

local function endStanceOverride()
    if not stanceOverridden then return end
    stanceOverridden = false
    if savedStance ~= nil then
        types.Actor.setStance(self, savedStance)
    end
    savedStance = nil
end

-- begin overriding movement
local function beginMovementOverride()
    if not cfg('ALLOW_MOVEMENT') then return end
    if movementOverridden then return end
    movementOverridden = true
    I.Controls.overrideMovementControls(true)
end

local function endMovementOverride()
    if not movementOverridden then return end
    movementOverridden = false
    I.Controls.overrideMovementControls(false)
end

-- re-equips whatever was unequipped from CarriedLeft for drink1l
local function restoreLeftHandItem()
    if savedLeftHandItem == nil then return end
    local item = savedLeftHandItem
    savedLeftHandItem = nil
    if not item:isValid() then return end
    local equipment = types.Actor.getEquipment(self.object)
    if equipment[types.Actor.EQUIPMENT_SLOT.CarriedLeft] then return end
    equipment[types.Actor.EQUIPMENT_SLOT.CarriedLeft] = item
    types.Actor.setEquipment(self, equipment)
end

-- plays custom sounds
local function playConsumeSound()
    -- external callers can own the audio for their item
    if soundSuppressed then return end

    if skoomaActive then
        if not cfg('SOUND_ENABLE') then return end
        local sound = cfg('SOUND')
        local vol = sound.VOLUME / 100
        local pitch = sound.PITCH / 100
        local file = shared.BONG_SOUNDS[math.random(#shared.BONG_SOUNDS)]
        activeSkoomaFile = file
        core.sound.playSoundFile3d(file, self, { volume = vol, pitch = pitch })
        return
    end

    if smokeActive then
        if not cfg('SOUND_ENABLE') then return end
        local sound = cfg('SOUND')
        local vol = sound.VOLUME / 100
        local pitch = sound.PITCH / 100
        local file = shared.SMOKE_SOUNDS[math.random(#shared.SMOKE_SOUNDS)]
        activeSmokeFile = file
        core.sound.playSoundFile3d(file, self, { volume = vol, pitch = pitch })
        return
    end

    local sounds, enabled
    if eatingActive then
        enabled = cfg('EAT_SOUND_ENABLE')
        sounds  = shared.EAT_SOUNDS
    else
        enabled = cfg('SOUND_ENABLE')
        sounds  = shared.DRINK_SOUNDS
    end
    if not enabled then return end
    if not sounds or #sounds == 0 then return end
    local sound = cfg('SOUND')
    soundParams.volume = sound.VOLUME / 100
    soundParams.pitch  = sound.PITCH / 100
    core.sound.playSoundFile3d(sounds[math.random(#sounds)], self, soundParams)
end

local function endAnimation()
    if not animActive then return end
    -- SunsDusk drinks (with mesh OFF), skooma pipes, and smoke pipes don't play shatter sound
    -- play custom shatter sound for potions when discarded at the end of animation
    if not eatingActive and not sdDrinkActive and not skoomaActive and not smokeActive and activeGroup ~= BUGMUSK then
        playConsumeSound()
    end

    -- ensure sound is dead if animation is cut short prematurely
    if activeSkoomaFile then
        core.sound.stopSoundFile3d(activeSkoomaFile, self)
        activeSkoomaFile = nil
    end

    if activeSmokeFile then
        core.sound.stopSoundFile3d(activeSmokeFile, self)
        activeSmokeFile = nil
    end

    animActive = false
    activeGroup = nil
    skoomaActive = false
    smokeActive = false
    eatingActive = false
    sdDrinkActive = false
    I.Controls.overrideCombatControls(false)
    endMovementOverride()
    endPovLock()
    endStanceOverride()
    anim.removeVfx(self, VFX_ID)

    restoreLeftHandItem()

    core.sendGlobalEvent('PotionAnim_PlayerDrinkEnd', {})
    activeConsumableId = nil

    -- clear external API state and notify the caller
    soundSuppressed = false
    local cb = finishCallback
    finishCallback  = nil
    if cb then cb() end
end

local function playPotionAnimation(group, vfxMesh, itemId)
    animToken = animToken + 1
    local myToken = animToken

    -- ngarde
    -- anim.cancel(self, "idle1")

    local isDrink1l = group == ANIM_GROUP
    local blendMask = anim.BLEND_MASK.LeftArm + anim.BLEND_MASK.Torso
    if not isDrink1l then
        blendMask = blendMask + anim.BLEND_MASK.RightArm
    end

    I.AnimationController.playBlendedAnimation(group, {
        startKey = 'start',
        stopKey  = 'stop',
        priority = isDrink1l and ANIM_PRIORITY_LEFT_ONLY or ANIM_PRIORITY_FULL,
        autoDisable = true,
        blendMask = blendMask,
        speed = cfg('TIMING').SPEED,
    })

    -- clear any VFX left over from a previous run before adding ours
    anim.removeVfx(self, VFX_ID)
    if vfxMesh then
        anim.addVfx(self, vfxMesh, {
            loop     = true,
            vfxId    = VFX_ID,
            boneName = customVfxBone,
            useAmbientLight = false,
        })
    end

    -- handle unique timing events for skooma pipes
    if skoomaActive then
        -- play custom sound file at the standardized delay adjusted for animation speed
        local scaledSoundDelay = SKOOMAPIPE_DELAY / cfg('TIMING').SPEED
        async:newUnsavableSimulationTimer(scaledSoundDelay, function()
            if myToken ~= animToken then return end
            playConsumeSound()
        end)

        if customVfxDuration then
            local scaledVfxTime = customVfxDuration / cfg('TIMING').SPEED
            async:newUnsavableSimulationTimer(scaledVfxTime, function()
                if myToken ~= animToken then return end
                anim.removeVfx(self, VFX_ID)
                if activeSkoomaFile then
                    core.sound.stopSoundFile3d(activeSkoomaFile, self)
                    activeSkoomaFile = nil
                end
            end)
        end
    end

    -- handle unique timing events for smoke pipes
    if smokeActive then
        local baseSoundDelay = (group == SMOKE1R) and SMOKE1R_DELAY or SMOKEPIPE_DELAY
        local scaledSoundDelay = baseSoundDelay / cfg('TIMING').SPEED
        async:newUnsavableSimulationTimer(scaledSoundDelay, function()
            if myToken ~= animToken then return end
            playConsumeSound()
        end)

        if customVfxDuration then
            local scaledVfxTime = customVfxDuration / cfg('TIMING').SPEED
            async:newUnsavableSimulationTimer(scaledVfxTime, function()
                if myToken ~= animToken then return end
                anim.removeVfx(self, VFX_ID)
                if activeSmokeFile then
                    core.sound.stopSoundFile3d(activeSmokeFile, self)
                    activeSmokeFile = nil
                end
            end)
        end
    end

    -- eating audio and item disappearance timer
    if eatingActive then
        -- play the consume sound a delay after the animation starts
        local scaledSoundDelay = SOUND_DELAY / cfg('TIMING').SPEED
        async:newUnsavableSimulationTimer(scaledSoundDelay, function()
            if myToken ~= animToken then return end
            playConsumeSound()
        end)

        -- food disappears after eating and not when the animation is done
        -- clipping issues with some food
        local baseVfxRemovalTime = EAT_VFX_TIME
        if itemId and shared.FAST_EAT_TIMINGS[itemId] then
            baseVfxRemovalTime = shared.FAST_EAT_TIMINGS[itemId]
        end
        local scaledVfxTime = baseVfxRemovalTime / cfg('TIMING').SPEED
        
        async:newUnsavableSimulationTimer(scaledVfxTime, function()
            if myToken ~= animToken then return end
            anim.removeVfx(self, VFX_ID)
        end)
    end

    -- handle drinking sound timing
    if not eatingActive and not skoomaActive and not smokeActive and not sdDrinkActive then
        local baseSoundDelay = nil
        local customSoundFile = nil

        if group == ANIM_GROUP then
            baseSoundDelay = ANIM_GROUP_SOUND_DELAY
        elseif group == DRINKBONE_GROUP then
            baseSoundDelay = DRINKBONE_GROUP_SOUND_DELAY
        elseif group == BUGMUSK then
            baseSoundDelay = BUGMUSK_SOUND_DELAY
            customSoundFile = shared.BUGMUSK_SOUND
        elseif group == SMOKE1R then
            baseSoundDelay = nil
        end

        if baseSoundDelay then
            local scaledSoundDelay = baseSoundDelay / cfg('TIMING').SPEED
            async:newUnsavableSimulationTimer(scaledSoundDelay, function()
                if myToken ~= animToken then return end
                
                if not soundSuppressed and cfg('SOUND_ENABLE') then
                    local sound = cfg('SOUND')
                    local vol = sound.VOLUME / 100
                    local pitch = sound.PITCH / 100
                    if customSoundFile then
                        core.sound.playSoundFile3d(customSoundFile, self, { volume = vol, pitch = pitch })
                    else
                        core.sound.playSound3d("drink", self, { volume = vol, pitch = pitch })
                    end
                end
            end)
        end
    end

    local baseDuration = customVfxDuration or cfg('TIMING').COOLDOWN
    local fallback = baseDuration / cfg('TIMING').SPEED + 1.0
    async:newUnsavableSimulationTimer(fallback, function()
        if myToken ~= animToken then return end
        endAnimation()
    end)
end

local function unequipLeftHandForDrink(group, equipment)
    if group ~= ANIM_GROUP then return end
    local item = equipment[types.Actor.EQUIPMENT_SLOT.CarriedLeft]
    if not item then return end
    savedLeftHandItem = item
    equipment[types.Actor.EQUIPMENT_SLOT.CarriedLeft] = nil
    types.Actor.setEquipment(self, equipment)
end

local function commitAnimation(group, vfxMesh, isEat, isSd, itemId, isSkooma, vfxBone, vfxDuration, isSmoke)
    if vfxMesh == CAMERA_MESH then vfxMesh = resolveCameraMesh() end

    if savedLeftHandItem ~= nil then
        leftHandRestoreToken = leftHandRestoreToken + 1
        restoreLeftHandItem()
    end

    local equipment = types.Actor.getEquipment(self.object)
    unequipLeftHandForDrink(group, equipment)

    beginStanceOverride(group)

    if cfg('LOCK_WEAPON') then
        I.Controls.overrideCombatControls(true)
    end
    beginMovementOverride()
    beginPovLock()
    animActive    = true
    activeGroup   = group
    eatingActive  = isEat
    sdDrinkActive = isSd
    skoomaActive  = isSkooma or false
    smokeActive   = isSmoke or false
    customVfxBone = vfxBone or VFX_BONE
    customVfxDuration = vfxDuration
    activeConsumableId = itemId

    local duration = customVfxDuration or cfg('TIMING').COOLDOWN
    cooldownUntil = core.getSimulationTime() + duration

    core.sendGlobalEvent("PickupAnim_PlayerBusy", { duration = duration / cfg('TIMING').SPEED })

    playPotionAnimation(group, vfxMesh, itemId)
end

-- combat detection via the engine's combat music events
local function onCombatTargetChanged(eventData)
    if #eventData.targets > 0 and eventData.targets[1] == self.object then
        hostileActors[eventData.actor.id] = eventData.actor
    else
        hostileActors[eventData.actor.id] = nil
    end
end

local function isInCombat()
    for id, actor in pairs(hostileActors) do
        if not actor:isValid() or types.Actor.isDead(actor) then
            -- drop stale entries
            hostileActors[id] = nil
        else
            return true
        end
    end
    return false
end

-- HANDLERS

-- core entry point. options (all optional, only used by external callers):
--   group         -- override the resolved animation group
--   mesh          -- override the resolved VFX mesh
--   suppressSound -- don't play PotionAnim's own consume sound
--   onFinished    -- called once when the animation ends
-- returns true if an animation actually started
local function startConsumeAnimation(item, options)
    if not item or not item:isValid() then return false end
    if not cfg('ENABLE') then return false end
    local isPotion     = types.Potion.objectIsInstance(item)
    local isIngredient = types.Ingredient.objectIsInstance(item)
    -- potions and ingredients only
    if not (isPotion or isIngredient) then return false end

    -- skip blacklisted records
    local itemId = item.recordId:lower()
    if shared.BLACKLIST[itemId] or userBlacklist[itemId] then return false end
    if sdBlacklisted(item) then return false end

    if animActive or pending then return false end
    local now = core.getSimulationTime()
    if now < cooldownUntil then return false end

    -- hostile actor targeting the player: no animation
    if cfg('COMBAT_BLOCKS') and isInCombat() then return false end

    -- centralized logic mapping
    local group, vfxMesh, vfxBone, vfxDuration, isEat, isSd, isSkooma, isSmoke = resolveConsumable(item)

    if isIngredient and isEat and not cfg('EAT_ENABLE') then return false end

    -- external overrides
    if options then
        if options.group then group   = options.group end
        if options.mesh  then vfxMesh = options.mesh  end
        soundSuppressed = options.suppressSound or false
        finishCallback  = options.onFinished
    else
        soundSuppressed = false
        finishCallback  = nil
    end

    if core.isWorldPaused() then
        pending = {
            group    = group,
            mesh     = vfxMesh,
            isEat    = isEat,
            isSd     = isSd,
            itemId   = itemId,
            isSkooma = isSkooma,
            bone     = vfxBone,
            duration = vfxDuration,
            isSmoke  = isSmoke,
            delay    = 1,
        }
        return true
    end

    if cfg('PREVENT_CONSECUTIVE') then
        core.sendGlobalEvent('PotionAnim_PlayerDrinkStart', {})
    end

    commitAnimation(group, vfxMesh, isEat, isSd, itemId, isSkooma, vfxBone, vfxDuration, isSmoke)
    return true
end

-- engine handler: deliberately returns nothing so a false never reaches the engine
local function onConsume(item)
    if types.Potion.objectIsInstance(item) then
        core.sound.stopSound3d("drink", self)
    end
    startConsumeAnimation(item)
end

local function textKeyHandler(groupname, key)
    if key == 'discard' then
        if not smokeActive then
            anim.removeVfx(self, VFX_ID)
        end
        if activeSkoomaFile then
            core.sound.stopSoundFile3d(activeSkoomaFile, self)
            activeSkoomaFile = nil
        end
    elseif key == 'stop' then
        endAnimation()
    end
end

local seenGroups = {}
local function registerGroup(group)
    if type(group) ~= 'string' then return end
    if seenGroups[group] then return end
    seenGroups[group] = true
    I.AnimationController.addTextKeyHandler(group, textKeyHandler)
end

-- register for default groups, customs, and dynamic groups
local function registerTextKeys()
    local register = registerGroup
    for _, group in pairs(USER_ANIM_GROUPS) do
        register(group)
    end
    for _, group in pairs(activeCustomAnims) do
        register(group)
    end
    for _, key in pairs(registeredAnims) do
        register(USER_ANIM_GROUPS[key] or key)
    end
end

-- while movement is overridden, the engine processes no movement controls, so re-apply the move actions
local function onFrame(dt)
    if pending and not core.isWorldPaused() then
        if pending.delay > 0 then
            pending.delay = pending.delay - 1
        else
            local p = pending
            pending = nil
            if cfg('PREVENT_CONSECUTIVE') then
                core.sendGlobalEvent('PotionAnim_PlayerDrinkStart', {})
            end
            commitAnimation(p.group, p.mesh, p.isEat, p.isSd, p.itemId,
                            p.isSkooma, p.bone, p.duration, p.isSmoke)
        end
    end

    if stanceOverridden and not cfg('LOCK_WEAPON') then
        if types.Actor.getStance(self) ~= types.Actor.STANCE.Nothing then
            types.Actor.setStance(self, types.Actor.STANCE.Nothing)
        end
    end

    -- enforce the saved perspective, unless another mod is holding Static
    if povLockActive and savedCameraMode ~= nil and not cameraHeldExternally() then
        applyPovLockSetup()
        if savedCameraMode == camera.MODE.FirstPerson then
            if switchedToThirdPerson then
                if I.Camera.getPrimaryMode() ~= camera.MODE.ThirdPerson then
                    camera.setMode(camera.MODE.ThirdPerson, true)
                end
            else
                local mode = camera.getMode()
                if mode ~= camera.MODE.FirstPerson then
                    camera.setMode(camera.MODE.FirstPerson, true)
                end
            end
        else
            if I.Camera.getPrimaryMode() ~= savedCameraMode then
                camera.setMode(savedCameraMode, true)
            end
        end
    end

    if not movementOverridden then return end

    local fwd  = input.getRangeActionValue('MoveForward')  or 0
    local back = input.getRangeActionValue('MoveBackward') or 0
    local left = input.getRangeActionValue('MoveLeft')     or 0
    local right= input.getRangeActionValue('MoveRight')    or 0

    self.controls.movement     = fwd - back
    self.controls.sideMovement = right - left
    -- keep the player at walking speed for the duration of the animation
    self.controls.run          = false
end


local function onInit()
    pending = nil
    I.Controls.overrideCombatControls(false)
    I.Controls.overrideMovementControls(false)
    I.Camera.enableStandingPreview('potionanim')
    anim.removeVfx(self, VFX_ID)

    -- an animation interrupted by a save/load leaves no state behind
    soundSuppressed = false
    finishCallback  = nil
    stanceOverridden = false
    savedStance = nil

    registerTextKeys()
    broadcastNpcSettings()
end

-- PUBLIC INTERFACE

local function isAnimating()
    return animActive or pending ~= nil
end

local function getCurrentConsumable()
    return activeConsumableId
end


local function playForItem(item, options)
    return startConsumeAnimation(item, options) == true
end


local function setItemAnimation(recordId, animKey)
    if type(recordId) ~= 'string' or type(animKey) ~= 'string' then return false end
    registeredAnims[recordId:lower()] = animKey
    registerGroup(USER_ANIM_GROUPS[animKey] or animKey)
    return true
end


local function getAnimationKeys()
    local keys = {}
    for key in pairs(shared.ANIM_GROUPS) do
        keys[#keys + 1] = key
    end
    table.sort(keys)
    return keys
end


-- ask an NPC to play one of those animations
local function playForActor(actor, animKey, options)
    if not actor or not actor:isValid() then return false end
    if type(animKey) ~= 'string' then animKey = 'potion' end
    options = options or {}
    core.sendGlobalEvent('PotionAnim_RequestNpcAnim', {
        actor = actor,
        key   = animKey,
        speed = options.speed,
        loops = options.loops,
        mesh  = options.mesh,
        sound = options.sound,
    })
    return true
end

return {
    interfaceName = "PotionAnim",
    interface = {
        version              = 4,
        isAnimating          = isAnimating,
        getCurrentConsumable = getCurrentConsumable,
        playForItem          = playForItem,
        setItemAnimation     = setItemAnimation,
        getAnimationKeys     = getAnimationKeys,
        playForActor         = playForActor,
    },
    engineHandlers = {
        onInit        = onInit,
        onLoad        = onInit,
        onConsume     = onConsume,
        onFrame       = onFrame,
    },
    eventHandlers = {
        OMWMusicCombatTargetsChanged = onCombatTargetChanged,
    },
}