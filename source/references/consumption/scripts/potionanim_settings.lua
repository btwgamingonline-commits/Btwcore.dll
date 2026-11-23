local I        = require('openmw.interfaces')
local ui       = require('openmw.ui')
local async    = require('openmw.async')
local util     = require('openmw.util')
local ambient  = require('openmw.ambient')
local core     = require('openmw.core')
local l10n     = core.l10n('PotionAnimations')
local shared   = require('scripts.potionanim_shared')
local DEFAULTS = shared.DEFAULTS

local function updateButton(state, element)
    element.layout.props.textColor = state.color
    element.layout.props.alpha = state.alpha
    element:update()
end

local function unpackButtonStates(userData, defaultState)
    local states = {}

    states.disabled = {}
    if userData ~= nil and userData.disabled ~= nil then
        states.disabled.color = userData.disabled.color
        states.disabled.alpha = userData.disabled.alpha
    end
    states.disabled.color = states.disabled.color or defaultState.color
    states.disabled.alpha = states.disabled.alpha or 0.5

    states.enabled = {}
    if userData ~= nil and userData.enabled ~= nil then
        states.enabled.color = userData.enabled.color
        states.enabled.alpha = userData.enabled.alpha
    end
    states.enabled.color = states.enabled.color or defaultState.color
    states.enabled.alpha = states.enabled.alpha or defaultState.alpha

    states.hover = {}
    if userData ~= nil and userData.hover ~= nil then
        states.hover.color = userData.hover.color
        states.hover.alpha = userData.hover.alpha
    end
    states.hover.color = states.hover.color or defaultState.color
    states.hover.alpha = states.hover.alpha or ((states.enabled.alpha + states.disabled.alpha) / 2)

    states.interacted = {}
    if userData ~= nil and userData.interacted ~= nil then
        states.interacted.color = userData.interacted.color
        states.interacted.alpha = userData.interacted.alpha
    end
    states.interacted.color = states.interacted.color or states.hover.color
    states.interacted.alpha = states.interacted.alpha or states.hover.alpha

    return states
end


I.Settings.registerRenderer('multiselect', function(input, set, args)
    local buttonWidth = 80
    local buttonHeld = false
    local states
    if input == nil then input = {} end
    if args == nil then args = {} end
    if args.keys ~= nil then
        for _, text in ipairs(args.keys) do
            input[text] = input[text] or false
        end
    end
    if args.buttonWidth ~= nil then
        buttonWidth = args.buttonWidth
    end

    local body = {
        type = ui.TYPE.Flex,
        props = {
            horizontal = false,
            arrange = ui.ALIGNMENT.Start,
        },
        content = ui.content({}),
    }

    for _, key in ipairs(args.keys) do
        local buttonDefault = {}
        local label = key

        if args.aliases ~= nil and args.aliases[key] ~= nil then label = args.aliases[key] end

        local buttonText = ui.create({
            template = I.MWUI.templates.textNormal,
            props = {
                text = label,
            },
        }, {})

        buttonDefault.color = (buttonText.layout.props.textColor)
        buttonDefault.alpha = (buttonText.layout.props.alpha) or 1.0
        states = unpackButtonStates(args.buttonStates, buttonDefault)

        if input[key] == true then
            buttonText.layout.props.textColor = states.enabled.color
            buttonText.layout.props.alpha = states.enabled.alpha
        else
            buttonText.layout.props.textColor = states.disabled.color
            buttonText.layout.props.alpha = states.disabled.alpha
        end

        body.content:add({
            template = I.MWUI.templates.padding,
        })
        body.content:add({
            type = ui.TYPE.Flex,
            props = {
                horizontal = true,
                propagateEvents = false,
            },
            content = ui.content({ {
                template = I.MWUI.templates.box,
                content = ui.content({ {
                    template = I.MWUI.templates.padding,
                    content = ui.content({ {
                        template = I.MWUI.templates.padding,
                        content = ui.content({
                            buttonText,
                            {
                                template = I.MWUI.templates.interval,
                                props = {
                                    position = util.vector2(buttonWidth, 0),
                                },
                            },
                        }),
                    }, }),
                }, }),
            }, }),
            events = {
                mouseClick = async:callback(function()
                    ambient.playSound('menu click', {})
                end),
                mousePress = async:callback(function()
                    buttonHeld = true
                    updateButton(states.interacted, buttonText)
                end),
                mouseRelease = async:callback(function()
                    updateButton(states.hover, buttonText)
                    buttonHeld = false
                    input[key] = input[key] == false
                end),
                focusGain = async:callback(function()
                    if buttonHeld == false then
                        updateButton(states.hover, buttonText)
                    end
                end),
                focusLoss = async:callback(function()
                    if buttonHeld == false then
                        if input[key] == true then
                            updateButton(states.enabled, buttonText)
                        else
                            updateButton(states.disabled, buttonText)
                        end
                    end
                    set(input)
                end),
            },
        })
    end

    return {
        type = ui.TYPE.Flex,
        content = ui.content({
            body,
        }),
    }
end)


I.Settings.registerRenderer('multinumber', function(input, set, args)
    local lastInput = {}
    if args == nil then args = {} end
    if args.keys ~= nil then
        for _, k in ipairs(args.keys) do
            if input[k] == nil then
                input[k] = 0
            end
        end
    end

    local function isIntegerKey(key)
        return (type(args.integer) == "boolean" and args.integer == true)
            or (type(args.integer) == "table" and args.integer[key] == true)
    end

    local body = {
        type = ui.TYPE.Flex,
        props = {
            horizontal = false,
            arrange = ui.ALIGNMENT.End,
        },
        content = ui.content({}),
    }

    for _, key in ipairs(args.keys) do
        local label = key
        if args.aliases ~= nil and args.aliases[key] ~= nil then label = args.aliases[key] end
        if args.min ~= nil and args.min[key] ~= nil and input[key] < args.min[key] then
            input[key] = args.min[key]
            set(input)
        elseif args.max ~= nil and args.max[key] ~= nil and input[key] > args.max[key] then
            input[key] = args.max[key]
            set(input)
        end
        if args.integer ~= nil and isIntegerKey(key) then
            input[key] = math.floor(input[key] + 0.5)
        end

        body.content:add({ template = I.MWUI.templates.padding })
        body.content:add({
            type = ui.TYPE.Flex,
            props = {
                horizontal = true,
                arrange = ui.ALIGNMENT.Center,
            },
            content = ui.content({
                {
                    template = I.MWUI.templates.padding,
                    content = ui.content({ {
                        template = I.MWUI.templates.textNormal,
                        props = {
                            text = label,
                            textAlignV = ui.ALIGNMENT.Center,
                        },
                    } }),
                },
                { template = I.MWUI.templates.padding },
                {
                    template = I.MWUI.templates.box,
                    content = ui.content({ {
                        template = I.MWUI.templates.padding,
                        content = ui.content({ {
                            template = I.MWUI.templates.textEditLine,
                            props = {
                                text = tostring(input[key]),
                                size = util.vector2(80, 0),
                            },
                            events = {
                                textChanged = async:callback(function(text)
                                    lastInput[key] = tonumber(text)
                                end),
                                focusLoss = async:callback(function()
                                    local num = lastInput[key]
                                    if num == nil then
                                        num = input[key]
                                    else
                                        if args.integer ~= nil and isIntegerKey(key) then
                                            num = math.floor(num + 0.5)
                                        end
                                        if args.min ~= nil and args.min[key] ~= nil and num < args.min[key] then
                                            num = args.min[key]
                                        elseif args.max ~= nil and args.max[key] ~= nil and num > args.max[key] then
                                            num = args.max[key]
                                        end
                                    end
                                    input[key] = num
                                    set(input)
                                end),
                            },
                        } }),
                    } }),
                },
            }),
        })
    end

    return {
        type = ui.TYPE.Flex,
        content = ui.content({ body }),
    }
end)

-- RECORD ID LIST RENDERERS
local function clickableBox(text, onClick)
    return {
        template = I.MWUI.templates.box,
        content = ui.content { {
            template = I.MWUI.templates.padding,
            content = ui.content { {
                template = I.MWUI.templates.textNormal,
                props = { text = text },
                events = { mouseClick = async:callback(onClick) },
            } },
        } },
    }
end


local function idListRenderer(newValue, rowExtra)
    return function(input, set)
        if not input then
            input = {}
            set(input)
        end

        local inputText = ''

        local header = {
            type = ui.TYPE.Flex,
            props = { horizontal = true },
            content = ui.content({}),
            external = { stretch = 1 },
        }

        header.content:add(clickableBox("Add", function()
            local key = inputText:match("^%s*(.-)%s*$"):lower()
            if key == "" then return end
            if input[key] then
                set(input)
                return
            end
            input[key] = newValue()
            set(input)
        end))
        header.content:add {
            template = I.MWUI.templates.padding,
            external = { grow = 1 },
        }
        header.content:add {
            template = I.MWUI.templates.box,
            content = ui.content { {
                template = I.MWUI.templates.padding,
                content = ui.content { {
                    template = I.MWUI.templates.textEditLine,
                    events = {
                        textChanged = async:callback(function(text)
                            inputText = text
                        end),
                    },
                } },
            } },
        }

        local body = {
            type = ui.TYPE.Flex,
            content = ui.content({}),
        }

        local sortedKeys = {}
        for text in pairs(input) do
            table.insert(sortedKeys, text)
        end
        table.sort(sortedKeys)

        for _, text in ipairs(sortedKeys) do
            local row = ui.content {
                clickableBox("x", function()
                    input[text] = nil
                    set(input)
                end),
                { template = I.MWUI.templates.padding },
            }

            local extra = rowExtra and rowExtra(input, text, set)
            if extra then
                row:add(extra)
                row:add { template = I.MWUI.templates.padding }
            end

            row:add {
                template = I.MWUI.templates.textNormal,
                props = { text = text },
            }

            body.content:add { template = I.MWUI.templates.padding }
            body.content:add {
                type = ui.TYPE.Flex,
                props = {
                    horizontal = true,
                    arrange = ui.ALIGNMENT.Center,
                },
                content = row,
            }
        end

        return {
            type = ui.TYPE.Flex,
            content = ui.content { header, body },
        }
    end
end


local ANIM_ORDER = { "beverage", "potion", "food", "bugmusk", "pipe", "skooma pipe", "cigar" }
do
    local listed = {}
    for _, key in ipairs(ANIM_ORDER) do listed[key] = true end
    local extra = {}
    for key in pairs(shared.ANIM_GROUPS) do
        if not listed[key] then extra[#extra + 1] = key end
    end
    table.sort(extra)
    for _, key in ipairs(extra) do ANIM_ORDER[#ANIM_ORDER + 1] = key end
    -- drop anything the shared table no longer defines
    for i = #ANIM_ORDER, 1, -1 do
        if not shared.ANIM_GROUPS[ANIM_ORDER[i]] then table.remove(ANIM_ORDER, i) end
    end
end

local DEFAULT_ANIM = ANIM_ORDER[1]

local ANIM_NEXT = {}
for i, key in ipairs(ANIM_ORDER) do
    ANIM_NEXT[key] = ANIM_ORDER[i % #ANIM_ORDER + 1]
end


local function animOf(value)
    if type(value) ~= "string" then return DEFAULT_ANIM end
    if shared.ANIM_GROUPS[value] then return value end
    return shared.NPC_ANIM_ALIASES[value] or DEFAULT_ANIM
end

I.Settings.registerRenderer('potionAnimIdList', idListRenderer(function() return true end))

I.Settings.registerRenderer('potionAnimIdAnimList', idListRenderer(
    function() return DEFAULT_ANIM end,
    function(input, key, set)
        return clickableBox(animOf(input[key]), function()
            input[key] = ANIM_NEXT[animOf(input[key])] or DEFAULT_ANIM
            set(input)
        end)
    end))


local SOUND_ALIASES  = { VOLUME = l10n('volume_alias_name'), PITCH = l10n('pitch_alias_name') }
local TIMING_ALIASES = { COOLDOWN = l10n('cooldown_alias_name'), SPEED = l10n('speed_alias_name') }

local SOUND_ARG      = { keys = { "VOLUME", "PITCH" }, integer = true,
                          min = { VOLUME = 1, PITCH = 1 }, max = { VOLUME = 400, PITCH = 100 },
                          aliases = SOUND_ALIASES }
local TIMING_ARG     = { keys = { "COOLDOWN", "SPEED" },
                          min = { COOLDOWN = 0.5, SPEED = 0.25 }, max = { COOLDOWN = 10.0, SPEED = 3.0 },
                          aliases = TIMING_ALIASES }
local NPC_TIMING_ARG = { keys = { "COOLDOWN", "SPEED" },
                          min = { COOLDOWN = 0.5, SPEED = 1 }, max = { COOLDOWN = 10.0, SPEED = 7.0 },
                          aliases = TIMING_ALIASES }

local SD_ARG = { keys = { "SUPPORT", "EAT_COOKED" },
                  aliases = { SUPPORT = l10n('sd_support_alias_name'), EAT_COOKED = l10n('sd_eat_cooked_alias_name') },
                  buttonWidth = 140,
                  buttonStates = {
                      enabled    = { alpha = 1.0, color = util.color.rgb(0.6, 0.95, 0.5) },  -- green
                      disabled   = { alpha = 1.0, color = util.color.rgb(0.75, 0.35, 0.35) }, -- red
                      hover      = { alpha = 1.0, color = util.color.rgb(1, 1, 1) },
                      interacted = { alpha = 1.0, color = util.color.rgb(1, 1, 1) },
                  } }

I.Settings.registerPage {
    key         = 'PotionAnimations',
    l10n        = 'PotionAnimations',
    name        = 'page_name',
    description = 'page_desc',
}

I.Settings.registerGroup {
    key              = 'Settings_PotionAnimations_General',
    page             = 'PotionAnimations',
    l10n             = 'PotionAnimations',
    name             = 'settings_group_name',
    permanentStorage = true,
    order            = 1,
    settings = {
        {
            key         = 'ENABLE',
            name        = 'enable_name',
            description = 'enable_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.ENABLE,
        },
        {
            key         = 'EAT_ENABLE',
            name        = 'eat_enable_name',
            description = 'eat_enable_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.EAT_ENABLE,
        },
        {
            key         = 'COMBAT_BLOCKS',
            name        = 'combat_blocks_name',
            description = 'combat_blocks_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.COMBAT_BLOCKS,
        },
        {
            key         = 'LOCK_WEAPON',
            name        = 'lock_weapon_name',
            description = 'lock_weapon_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.LOCK_WEAPON,
        },
        {
            key         = 'LOCK_POV',
            name        = 'lock_pov_name',
            description = 'lock_pov_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.LOCK_POV,
        },
        {
            key         = 'ALLOW_MOVEMENT',
            name        = 'allow_movement_name',
            description = 'allow_movement_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.ALLOW_MOVEMENT,
        },
        {
            key         = 'PREVENT_CONSECUTIVE',
            name        = 'prevent_consecutive_name',
            description = 'prevent_consecutive_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.PREVENT_CONSECUTIVE,
        },
        {
            key         = 'SOUND_ENABLE',
            name        = 'sound_enable_name',
            description = 'sound_enable_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.SOUND_ENABLE,
        },
        {
            key         = 'EAT_SOUND_ENABLE',
            name        = 'eat_sound_enable_name',
            description = 'eat_sound_enable_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.EAT_SOUND_ENABLE,
        },
        {
            key         = 'SOUND',
            name        = 'sound_name',
            description = 'sound_desc',
            renderer    = 'multinumber',
            default     = DEFAULTS.SOUND,
            argument    = SOUND_ARG,
        },
        {
            key         = 'TIMING',
            name        = 'timing_name',
            description = 'timing_desc',
            renderer    = 'multinumber',
            default     = DEFAULTS.TIMING,
            argument    = TIMING_ARG,
        },
        {
            key         = 'SD',
            name        = 'sd_name',
            description = 'sd_desc',
            renderer    = 'multiselect',
            default     = DEFAULTS.SD,
            argument    = SD_ARG,
        },
        {
            key         = 'MODEL_MESH_NONPOTION',
            name        = 'model_mesh_nonpotion_name',
            description = 'model_mesh_nonpotion_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.MODEL_MESH_NONPOTION,
        },
    }
}

I.Settings.registerGroup {
    key              = 'Settings_PotionAnimations_NPC',
    page             = 'PotionAnimations',
    l10n             = 'PotionAnimations',
    name             = 'settings_npc_group_name',
    permanentStorage = true,
    order            = 2,
    settings = {
        {
            key         = 'NPC_ENABLE',
            name        = 'npc_enable_name',
            description = 'npc_enable_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.NPC_ENABLE,
        },
        {
            key         = 'NPC_SOUND_ENABLE',
            name        = 'npc_sound_enable_name',
            description = 'npc_sound_enable_desc',
            renderer    = 'checkbox',
            default     = DEFAULTS.NPC_SOUND_ENABLE,
        },
        {
            key         = 'NPC_SOUND',
            name        = 'npc_sound_name',
            description = 'npc_sound_desc',
            renderer    = 'multinumber',
            default     = DEFAULTS.NPC_SOUND,
            argument    = SOUND_ARG,
        },
        {
            key         = 'NPC_TIMING',
            name        = 'npc_timing_name',
            description = 'npc_timing_desc',
            renderer    = 'multinumber',
            default     = DEFAULTS.NPC_TIMING,
            argument    = NPC_TIMING_ARG,
        },
    }
}

I.Settings.registerGroup {
    key              = 'Settings_PotionAnimations_Items',
    page             = 'PotionAnimations',
    l10n             = 'PotionAnimations',
    name             = 'settings_items_group_name',
    description      = 'settings_items_group_desc',
    permanentStorage = true,
    order            = 3,
    settings = {
        {
            key         = 'USER_BLACKLIST',
            name        = 'user_blacklist_name',
            description = 'user_blacklist_desc',
            renderer    = 'potionAnimIdList',
            default     = {},
        },
        {
            key         = 'USER_MOD_SPECIFIC_ANIM',
            name        = 'user_mod_anim_name',
            description = 'user_mod_anim_desc',
            renderer    = 'potionAnimIdAnimList',
            default     = {},
        },
    },
}