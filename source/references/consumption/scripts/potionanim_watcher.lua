local self    = require('openmw.self')
local core    = require('openmw.core')
local types   = require('openmw.types')
local anim    = require('openmw.animation')
local async   = require('openmw.async')
local I       = require('openmw.interfaces')
local shared  = require('scripts.potionanim_shared')

-- CONSTANTS

local VFX_ID      = "potionanim_drink"
local WEAPON_BONE = "Weapon Bone"

local MIN_SPEED = 0.01

local NPC_ANIM_DEFS = shared.NPC_ANIM_DEFS
local ANIM_ALIASES  = shared.NPC_ANIM_ALIASES
local FOREIGN_ANIMS = shared.FOREIGN_ANIMS

-- SETTINGS

local cachedSettings = {
    NPC_ENABLE             = shared.DEFAULTS.NPC_ENABLE,
    NPC_ANIMATION_COOLDOWN = shared.DEFAULTS.NPC_TIMING.COOLDOWN,
    NPC_ANIMATION_SPEED    = shared.DEFAULTS.NPC_TIMING.SPEED,
    NPC_SOUND_ENABLE       = shared.DEFAULTS.NPC_SOUND_ENABLE,
    NPC_SOUND_VOLUME       = shared.DEFAULTS.NPC_SOUND.VOLUME,
    NPC_SOUND_PITCH        = shared.DEFAULTS.NPC_SOUND.PITCH,
}

local function cfg(key)
    return cachedSettings[key]
end

local function soundParams()
    return {
        volume = cfg('NPC_SOUND_VOLUME') / 100,
        pitch  = cfg('NPC_SOUND_PITCH') / 100,
    }
end

-- ANIMATION STATE

local cooldownUntil     = 0
local savedLeftHandItem = nil
local animActive        = false
local animToken         = 0
local activeKey         = nil
local activeDef         = nil
local activeSoundFile   = nil

local function resolveDef(key)
    if type(key) ~= 'string' then return nil, nil end
    local k = key:lower()
    if NPC_ANIM_DEFS[k] then return NPC_ANIM_DEFS[k], k end
    local aliased = ANIM_ALIASES[k]
    if aliased then return NPC_ANIM_DEFS[aliased], aliased end
    return nil, nil
end

local function foreignAnimBusy()
    for _, group in ipairs(FOREIGN_ANIMS) do
        if anim.isPlaying(self, group) then return true end
    end
    return false
end

-- re-equip the left hand item (shield, torch) that was unequipped for the animation
local function restoreLeftHandItem()
    if savedLeftHandItem == nil then return end
    local item = savedLeftHandItem
    savedLeftHandItem = nil
    if types.Actor.isDead(self.object) then return end
    if not item:isValid() then return end
    local inv = types.Actor.inventory(self)
    if not inv:find(item.recordId) then return end
    local equip = types.Actor.getEquipment(self.object)
    equip[types.Actor.EQUIPMENT_SLOT.CarriedLeft] = item
    types.Actor.setEquipment(self, equip)
end

local function stopActiveSound()
    if not activeSoundFile then return end
    core.sound.stopSoundFile3d(activeSoundFile, self)
    activeSoundFile = nil
end

-- the shatter/finish sound, only defined for potions
local function playEndSound()
    if not cfg('NPC_SOUND_ENABLE') then return end
    local sounds = activeDef and activeDef.endSound
    if not sounds or #sounds == 0 then return end
    core.sound.playSoundFile3d(sounds[math.random(#sounds)], self, soundParams())
end

local function playMidSound(def)
    if not cfg('NPC_SOUND_ENABLE') then return end
    local spec = def.midSound
    if not spec then return end

    if spec.id then
        core.sound.playSound3d(spec.id, self, soundParams())
        return
    end

    local file = spec.file
    if not file and spec.files and #spec.files > 0 then
        file = spec.files[math.random(#spec.files)]
    end
    if not file then return end

    activeSoundFile = file
    core.sound.playSoundFile3d(file, self, soundParams())
end

local function onAnimationEnd()
    if not animActive then return end
    animActive = false
    restoreLeftHandItem()
    stopActiveSound()
    if not types.Actor.isDead(self.object) then
        playEndSound()
    end
    core.sendGlobalEvent("PotionAnim_NpcAnimEnd", { actor = self.object })
    activeKey = nil
    activeDef = nil
end

local function playAnimation(def, speed, loops, mesh)
    local myToken = animToken

    anim.cancel(self, def.group)

    local priority, blendMask
    if def.leftOnly then
        -- potionl only animates the left hand, so RightArm is left out entirely
        priority = {
            [anim.BONE_GROUP.LeftArm] = anim.PRIORITY.Scripted,
            [anim.BONE_GROUP.Torso]   = anim.PRIORITY.Scripted,
        }
        blendMask = anim.BLEND_MASK.LeftArm + anim.BLEND_MASK.Torso
    else
        priority = {
            [anim.BONE_GROUP.LeftArm]  = anim.PRIORITY.Scripted,
            [anim.BONE_GROUP.RightArm] = anim.PRIORITY.Scripted,
            [anim.BONE_GROUP.Torso]    = anim.PRIORITY.Scripted,
        }
        blendMask = anim.BLEND_MASK.LeftArm + anim.BLEND_MASK.RightArm + anim.BLEND_MASK.Torso
    end

    I.AnimationController.playBlendedAnimation(def.group, {
        startKey = 'start',
        stopKey  = 'stop',
        loops    = (loops > 1) and loops or nil,
        priority = priority,
        autoDisable = true,
        blendMask = blendMask,
        speed = speed,
    })

    anim.removeVfx(self, VFX_ID)
    if mesh then
        anim.addVfx(self, mesh, {
            loop     = true,
            vfxId    = VFX_ID,
            boneName = def.bone or WEAPON_BONE,
            useAmbientLight = false,
        })
    end

    if def.midSound and def.midDelay then
        async:newUnsavableSimulationTimer(def.midDelay / speed, function()
            if myToken ~= animToken then return end
            playMidSound(def)
        end)
    end

    -- some groups drop the item well before the animation is over
    if def.vfxTime then
        async:newUnsavableSimulationTimer((def.vfxTime / speed) * loops, function()
            if myToken ~= animToken then return end
            anim.removeVfx(self, VFX_ID)
        end)
    end

    local base     = def.duration or cfg('NPC_ANIMATION_COOLDOWN')
    local runtime  = (base / speed) * loops
    local fallback = runtime + 1.0
    async:newUnsavableSimulationTimer(fallback, function()
        if myToken ~= animToken then return end
        anim.removeVfx(self, VFX_ID)
        onAnimationEnd()
    end)

    return runtime
end

-- options: speed, loops, mesh, suppressMid, suppressEnd
local function commitAnimation(def, key, options)
    options = options or {}

    animToken     = animToken + 1
    animActive    = true
    activeKey     = key
    activeSoundFile = nil

    -- a caller can own part or all of the audio for its own item
    local playDef = def
    if options.suppressMid or options.suppressEnd then
        playDef = {}
        for k, v in pairs(def) do playDef[k] = v end
        if options.suppressMid then playDef.midSound = nil end
        if options.suppressEnd then playDef.endSound = nil end
    end
    activeDef = playDef

    local speed = tonumber(options.speed) or cfg('NPC_ANIMATION_SPEED')
    if speed < MIN_SPEED then speed = MIN_SPEED end
    local loops = math.floor(tonumber(options.loops) or 1)
    if loops < 1 then loops = 1 end

    local base = def.duration or cfg('NPC_ANIMATION_COOLDOWN')
    cooldownUntil = core.getSimulationTime() + (base / speed) * loops

    -- only the left-arm groups need the shield hand free
    if def.leftOnly then
        local equip    = types.Actor.getEquipment(self.object)
        local leftItem = equip[types.Actor.EQUIPMENT_SLOT.CarriedLeft]
        if leftItem then
            savedLeftHandItem = leftItem
            equip[types.Actor.EQUIPMENT_SLOT.CarriedLeft] = nil
            types.Actor.setEquipment(self, equip)
        end
    end

    local mesh = options.mesh
    if mesh == nil then mesh = def.mesh end

    local runtime = playAnimation(playDef, speed, loops, mesh)

    core.sendGlobalEvent("PotionAnim_NpcAnimStart", {
        actor    = self.object,
        key      = key,
        duration = runtime,
    })
end

-- HANDLERS

local function onConsume(item)
    if not cfg('NPC_ENABLE') then return end
    -- a dead NPC never drinks
    if types.Actor.isDead(self.object) then return end
    -- only potions
    if not types.Potion.objectIsInstance(item) then return end
    -- skip blacklisted potions
    if shared.BLACKLIST[item.recordId] then return end

    -- no re-entry: cooldown can expire before the fallback timer fires
    if animActive then return end
    if core.getSimulationTime() < cooldownUntil then return end

    commitAnimation(NPC_ANIM_DEFS["potion"], "potion", { suppressMid = true })
end

-- requested animation, relayed by the global script
local function onPlayAnim(data)
    if not data then return end
    if types.Actor.isDead(self.object) then return end

    local def, key = resolveDef(data.key or "potion")
    if not def then return end

    if animActive then return end
    if core.getSimulationTime() < cooldownUntil then return end
    if foreignAnimBusy() then
        core.sendGlobalEvent("PotionAnim_NpcAnimEnd", { actor = self.object })
        return
    end

    commitAnimation(def, key, {
        speed       = data.speed,
        loops       = data.loops,
        mesh        = data.mesh,
        suppressMid = data.sound == false,
        suppressEnd = data.sound == false,
    })
end

local function textKeyHandler(groupname, key)
    if not animActive then return end
    if activeDef and activeDef.group ~= groupname then return end

    if key == 'discard' then
        if not (activeDef and activeDef.keepVfxOnDiscard) then
            anim.removeVfx(self, VFX_ID)
        end
        stopActiveSound()
    elseif key == 'stop' then
        onAnimationEnd()
    end
end

local registeredGroups = {}
local function registerTextKeys()
    for _, def in pairs(NPC_ANIM_DEFS) do
        if not registeredGroups[def.group] then
            registeredGroups[def.group] = true
            I.AnimationController.addTextKeyHandler(def.group, textKeyHandler)
        end
    end
end

local function onSettingsUpdated(newSettings)
    if not newSettings then return end
    for k, v in pairs(newSettings) do
        cachedSettings[k] = v
    end
end

local function onInactive()
    if animActive then
        animActive = false
        activeKey  = nil
        activeDef  = nil
        anim.removeVfx(self, VFX_ID)
        stopActiveSound()
        restoreLeftHandItem()
        core.sendGlobalEvent("PotionAnim_NpcAnimEnd", { actor = self.object })
    end
    core.sendGlobalEvent("PotionAnim_WatcherInactive", { actor = self.object })
end

local function onSave()
    return {
        animActive        = animActive,
        savedLeftHandItem = savedLeftHandItem,
        activeKey         = activeKey,
    }
end

-- on load: re-register text keys
local function onLoad(data)
    registerTextKeys()
    if not data then return end

    savedLeftHandItem = data.savedLeftHandItem
    animActive        = data.animActive or false
    activeKey         = data.activeKey or "potion"
    activeDef         = NPC_ANIM_DEFS[activeKey]

    if animActive then
        anim.removeVfx(self, VFX_ID)
        -- onAnimationEnd re-equips shields/torches
        onAnimationEnd()
    end
end

local function onDied()
    if animActive then
        anim.removeVfx(self, VFX_ID)
        stopActiveSound()
        animActive = false
        activeKey  = nil
        activeDef  = nil
        savedLeftHandItem = nil
        core.sendGlobalEvent("PotionAnim_NpcAnimEnd", { actor = self.object })
    end
end

return {
    engineHandlers = {
        onInit      = registerTextKeys,
        onLoad      = onLoad,
        onSave      = onSave,
        onConsume   = onConsume,
        onInactive  = onInactive,
    },
    eventHandlers = {
        PotionAnim_SettingsUpdated = onSettingsUpdated,
        PotionAnim_NpcPlayAnim     = onPlayAnim,
        Died                       = onDied,
    },
}