-- Pure data adapted from the supplied script. No global Cell replacements.
local SUMMON_DURATION=600
local summonSpells = {
    ["summon_necr_skelet"] = { type = "warrior" },
    ["summon_necr_archer"] = { type = "archer"  },
    ["summon_necr_mage"]   = { type = "mage"    },
    ["summon_necr_spirit"] = { type = "spir"    },
}
-- Бонусы к лимиту
local summonTierBonuses = {
    ["o_s_blood_speed"]     = 1,
    ["o_s_blood_speed_ii"]  = 2,
    ["o_s_blood_speed_iii"] = 3,
    ["o_s_blood_speed_iv"]  = 4,
    ["o_s_blood_speed_v"]   = 5
}
-- Градации существ
local conjurationTiers = {
    { skill = 0,    warrior = "skeleton",  archer = "skeleton",  mage = "skeleton",  spir = "skeleton"  },
    { skill = 50,   warrior = "skeleton",  archer = "skeleton",  mage = "skeleton",  spir = "skeleton"  },
    { skill = 100,  warrior = "skeleton",  archer = "skeleton",  mage = "skeleton",  spir = "skeleton"  },
    { skill = 200,  warrior = "skeleton_warrior_4",  archer = "skeleton_archer_4",  mage = "skeleton_mage_4",  spir = "skel_spirit_4"  },
    { skill = 300,  warrior = "skeleton_warrior_5",  archer = "skeleton_archer_5",  mage = "skeleton_mage_5",  spir = "skel_spirit_5"  },
    { skill = 400,  warrior = "skeleton_warrior_6",  archer = "skeleton_archer_6",  mage = "skeleton_mage_6",  spir = "skel_spirit_6"  },
    { skill = 500,  warrior = "skeleton_warrior_7",  archer = "skeleton_archer_7",  mage = "skeleton_mage_7",  spir = "skel_spirit_7"  },
    { skill = 600,  warrior = "skeleton_warrior_8",  archer = "skeleton_archer_8",  mage = "skeleton_mage_8",  spir = "skel_spirit_8"  },
	{ skill = 700,  warrior = "skeleton_warrior_9",  archer = "skeleton_archer_9",  mage = "skeleton_mage_9",  spir = "skel_spirit_9"  },
    { skill = 800,  warrior = "skeleton_warrior_10", archer = "skeleton_archer_10", mage = "skeleton_mage_10", spir = "skel_spirit_10" },
    { skill = 900,  warrior = "skeleton_warrior_11", archer = "skeleton_archer_11", mage = "skeleton_mage_11", spir = "skel_spirit_11" },
    { skill = 1000, warrior = "skeleton_warrior_12", archer = "skeleton_archer_12", mage = "skeleton_mage_12", spir = "skel_spirit_12" },
    { skill = 1200, warrior = "skeleton_warrior_13", archer = "skeleton_archer_13", mage = "skeleton_mage_13", spir = "skel_spirit_13" },
    { skill = 1400, warrior = "skeleton_warrior_14", archer = "skeleton_archer_14", mage = "skeleton_mage_14", spir = "skel_spirit_14" },
    { skill = 1600, warrior = "skeleton_warrior_15", archer = "skeleton_archer_15", mage = "skeleton_mage_15", spir = "skel_spirit_15" },
    -- The supplied final row contains placeholder necr_ and downgrades mage/spirit.
    -- Keep the highest complete, monotonic tier at Conjuration >=1600.
}
-- Постоянные усиления (10 минут)
local PERMANENT_DURATION = 600
-- Броня (Shield)
local armorSpells = {
    ["o_s_summon_armor_1"]  = { tier = 1,  effects = {{ id = 3, magnitude = 300,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_2"]  = { tier = 2,  effects = {{ id = 3, magnitude = 600,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_3"]  = { tier = 3,  effects = {{ id = 3, magnitude = 900,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_4"]  = { tier = 4,  effects = {{ id = 3, magnitude = 1200,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_5"]  = { tier = 5,  effects = {{ id = 3, magnitude = 1500, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_6"]  = { tier = 6,  effects = {{ id = 3, magnitude = 1800, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_7"]  = { tier = 7,  effects = {{ id = 3, magnitude = 2100, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_8"]  = { tier = 8,  effects = {{ id = 3, magnitude = 2400, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_9"]  = { tier = 9,  effects = {{ id = 3, magnitude = 2700, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_10"] = { tier = 10, effects = {{ id = 3, magnitude = 3000, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Магическая броня (Sanctuary)
local sanctuarySpell = {
    ["o_s_summon_sanctuary_1"]  = { tier = 1,  effects = {{ id = 42, magnitude = 20,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_2"]  = { tier = 2,  effects = {{ id = 42, magnitude = 40,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_3"]  = { tier = 3,  effects = {{ id = 42, magnitude = 60,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_4"]  = { tier = 4,  effects = {{ id = 42, magnitude = 80,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_5"]  = { tier = 5,  effects = {{ id = 42, magnitude = 120, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_sanctuary_6"]  = { tier = 6,  effects = {{ id = 42, magnitude = 160, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_7"]  = { tier = 7,  effects = {{ id = 42, magnitude = 180, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_8"]  = { tier = 8,  effects = {{ id = 42, magnitude = 210, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_9"]  = { tier = 9,  effects = {{ id = 42, magnitude = 240, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_sanctuary_10"] = { tier = 10, effects = {{ id = 42, magnitude = 280, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Увеличение атаки (Fortify Attack)
local attackSpells = {
    ["o_s_summon_attack_1"] = { tier = 1, effects = {{ id = 117, magnitude = 20, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_attack_2"] = { tier = 2, effects = {{ id = 117, magnitude = 40, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_attack_3"] = { tier = 3, effects = {{ id = 117, magnitude = 60, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_attack_4"] = { tier = 4, effects = {{ id = 117, magnitude = 80, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_attack_5"] = { tier = 5, effects = {{ id = 117, magnitude = 95, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Увеличение здоровья (Fortify Health)
local healthSpells = {
    ["o_s_summon_health_1"]  = { tier = 1,  effects = {{ id = 80, magnitude = 350,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_2"]  = { tier = 2,  effects = {{ id = 80, magnitude = 2533,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_3"]  = { tier = 3,  effects = {{ id = 80, magnitude = 4717,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_4"]  = { tier = 4,  effects = {{ id = 80, magnitude = 6900,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_5"]  = { tier = 5,  effects = {{ id = 80, magnitude = 9083,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_health_6"]  = { tier = 6,  effects = {{ id = 80, magnitude = 11267,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_7"]  = { tier = 7,  effects = {{ id = 80, magnitude = 13450,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_8"]  = { tier = 8,  effects = {{ id = 80, magnitude = 15633,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_9"]  = { tier = 9,  effects = {{ id = 80, magnitude = 17817,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_10"] = { tier = 10, effects = {{ id = 80, magnitude = 20000,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Регенерация (Restore Health)
local regenSpells = {
    ["o_s_summon_regen_1"]  = { tier = 1,  effects = {{ id = 75, magnitude = 20,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_2"]  = { tier = 2,  effects = {{ id = 75, magnitude = 40,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_3"]  = { tier = 3,  effects = {{ id = 75, magnitude = 60,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_4"]  = { tier = 4,  effects = {{ id = 75, magnitude = 80, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_5"]  = { tier = 5,  effects = {{ id = 75, magnitude = 100, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_6"]  = { tier = 6,  effects = {{ id = 75, magnitude = 120, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_7"]  = { tier = 7,  effects = {{ id = 75, magnitude = 140, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_8"]  = { tier = 8,  effects = {{ id = 75, magnitude = 160, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_9"]  = { tier = 9,  effects = {{ id = 75, magnitude = 180, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_regen_10"] = { tier = 10, effects = {{ id = 75, magnitude = 200, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Скорость (Fortify Speed)
local speedSpells = {
    ["o_s_summon_speed_1"]  = { tier = 1,  effects = {{ id = 79, magnitude = 25,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_2"]  = { tier = 2,  effects = {{ id = 79, magnitude = 50,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_3"]  = { tier = 3,  effects = {{ id = 79, magnitude = 75,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_4"]  = { tier = 4,  effects = {{ id = 79, magnitude = 100, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_5"]  = { tier = 5,  effects = {{ id = 79, magnitude = 125, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
	["o_s_summon_speed_6"]  = { tier = 6,  effects = {{ id = 79, magnitude = 150, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_7"]  = { tier = 7,  effects = {{ id = 79, magnitude = 175, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_8"]  = { tier = 8,  effects = {{ id = 79, magnitude = 200, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_9"]  = { tier = 9,  effects = {{ id = 79, magnitude = 225, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
    ["o_s_summon_speed_10"] = { tier = 10, effects = {{ id = 79, magnitude = 250, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = 4 }} },
}
-- Хамелеон (Chameleon)
local chameleonSpells = {
    ["o_s_summon_chameleon_1"]  = { tier = 1,  effects = {{ id = 40, magnitude = 10, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_2"]  = { tier = 2,  effects = {{ id = 40, magnitude = 20, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_3"]  = { tier = 3,  effects = {{ id = 40, magnitude = 30, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_4"]  = { tier = 4,  effects = {{ id = 40, magnitude = 40, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_5"]  = { tier = 5,  effects = {{ id = 40, magnitude = 50, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_chameleon_6"]  = { tier = 6,  effects = {{ id = 40, magnitude = 60, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_7"]  = { tier = 7,  effects = {{ id = 40, magnitude = 70, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_8"]  = { tier = 8,  effects = {{ id = 40, magnitude = 80, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_9"]  = { tier = 9,  effects = {{ id = 40, magnitude = 90, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_chameleon_10"] = { tier = 10, effects = {{ id = 40, magnitude = 95, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Свет (Light)
local lightSpells = {
    ["o_s_summon_light_1"] =  { tier = 1, effects = {{ id = 41, magnitude = 5,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_2"] =  { tier = 2, effects = {{ id = 41, magnitude = 10, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_3"] =  { tier = 3, effects = {{ id = 41, magnitude = 15, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_4"] =  { tier = 4, effects = {{ id = 41, magnitude = 20, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_5"] =  { tier = 5, effects = {{ id = 41, magnitude = 25, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_light_6"] =  { tier = 6, effects = {{ id = 41, magnitude = 30, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_7"] =  { tier = 7, effects = {{ id = 41, magnitude = 35, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_8"] =  { tier = 8, effects = {{ id = 41, magnitude = 40, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_9"] =  { tier = 9, effects = {{ id = 41, magnitude = 45, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_10"] = { tier = 10, effects = {{ id = 41, magnitude = 50, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Сопротивление огню (Resist Fire) – 10 тиров
local resistFireSpells = {
    ["o_s_summon_resfire_1"]  = { tier = 1,  effects = {{ id = 90, magnitude = 20,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_2"]  = { tier = 2,  effects = {{ id = 90, magnitude = 40,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_3"]  = { tier = 3,  effects = {{ id = 90, magnitude = 60,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_4"]  = { tier = 4,  effects = {{ id = 90, magnitude = 80,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_5"]  = { tier = 5,  effects = {{ id = 90, magnitude = 110, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_6"]  = { tier = 6,  effects = {{ id = 90, magnitude = 130, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_7"]  = { tier = 7,  effects = {{ id = 90, magnitude = 150, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_8"]  = { tier = 8,  effects = {{ id = 90, magnitude = 180, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_9"]  = { tier = 9,  effects = {{ id = 90, magnitude = 225, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfire_10"] = { tier = 10, effects = {{ id = 90, magnitude = 300, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Сопротивление холоду (Resist Frost) – 10 тиров
local resistFrostSpells = {
    ["o_s_summon_resfrost_1"]  = { tier = 1,  effects = {{ id = 91, magnitude = 20,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_2"]  = { tier = 2,  effects = {{ id = 91, magnitude = 40,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_3"]  = { tier = 3,  effects = {{ id = 91, magnitude = 60,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_4"]  = { tier = 4,  effects = {{ id = 91, magnitude = 80,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_5"]  = { tier = 5,  effects = {{ id = 91, magnitude = 110, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_6"]  = { tier = 6,  effects = {{ id = 91, magnitude = 130, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_7"]  = { tier = 7,  effects = {{ id = 91, magnitude = 150, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_8"]  = { tier = 8,  effects = {{ id = 91, magnitude = 180, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_9"]  = { tier = 9,  effects = {{ id = 91, magnitude = 225, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resfrost_10"] = { tier = 10, effects = {{ id = 91, magnitude = 300, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Сопротивление молнии (Resist Shock) – 10 тиров
local AnsShockSpells = {
    ["o_s_summon_resshock_1"]  = { tier = 1, effects = {{ id = 92, magnitude = 50,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_2"]  = { tier = 2, effects = {{ id = 92, magnitude = 100, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_3"]  = { tier = 3, effects = {{ id = 92, magnitude = 150, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_4"]  = { tier = 4, effects = {{ id = 92, magnitude = 200, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_5"]  = { tier = 5, effects = {{ id = 92, magnitude = 250, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_resshock_6"]  = { tier = 6, effects = {{ id = 92, magnitude = 300, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_7"]  = { tier = 7, effects = {{ id = 92, magnitude = 350, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_8"]  = { tier = 8, effects = {{ id = 92, magnitude = 400, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_9"]  = { tier = 9, effects = {{ id = 92, magnitude = 450, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_resshock_10"] = { tier = 10, effects = {{ id = 92, magnitude = 500, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Сопротивление яду (Resist Poison) – 10 тиров
local resistPoisonSpells = {
    ["o_s_summon_respoison_1"]  = { tier = 1,  effects = {{ id = 97, magnitude = 20,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_2"]  = { tier = 2,  effects = {{ id = 97, magnitude = 40,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_3"]  = { tier = 3,  effects = {{ id = 97, magnitude = 60,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_4"]  = { tier = 4,  effects = {{ id = 97, magnitude = 80,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_5"]  = { tier = 5,  effects = {{ id = 97, magnitude = 110, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_6"]  = { tier = 6,  effects = {{ id = 97, magnitude = 130, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_7"]  = { tier = 7,  effects = {{ id = 97, magnitude = 150, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_8"]  = { tier = 8,  effects = {{ id = 97, magnitude = 180, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_9"]  = { tier = 9,  effects = {{ id = 97, magnitude = 225, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_respoison_10"] = { tier = 10, effects = {{ id = 97, magnitude = 300, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Сопротивление магии (Resist Magicka)
local magicResistSpells = {
    ["o_s_summon_mresist_1"]  = { tier = 1, effects = {{ id = 93, magnitude = 10, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_2"]  = { tier = 2, effects = {{ id = 93, magnitude = 20, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_3"]  = { tier = 3, effects = {{ id = 93, magnitude = 30, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_4"]  = { tier = 4, effects = {{ id = 93, magnitude = 40, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_5"]  = { tier = 5, effects = {{ id = 93, magnitude = 50, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_6"]  = { tier = 6, effects = {{ id = 93, magnitude = 60, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_7"]  = { tier = 7, effects = {{ id = 93, magnitude = 65, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_8"]  = { tier = 8, effects = {{ id = 93, magnitude = 70, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_9"]  = { tier = 9, effects = {{ id = 93, magnitude = 75, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_10"] = { tier = 10, effects = {{ id = 93, magnitude = 80, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
local groups={
 {node=8,spells=armorSpells,key="Shield"}, {node=28,spells=sanctuarySpell,key="Sanctuary"},
 {node=4,spells=attackSpells,key="Attack"}, {node=5,spells=healthSpells,key="Health"},
 {node=14,spells=regenSpells,key="Regen"}, {node=13,spells=speedSpells,key="Speed"},
 {node=29,spells=chameleonSpells,key="Chameleon"}, {node=30,spells=lightSpells,key="Light"},
 {node=9,spells=resistFireSpells,key="Fire"}, {node=10,spells=resistFrostSpells,key="Frost"},
 {node=11,spells=AnsShockSpells,key="Shock"}, {node=31,spells=resistPoisonSpells,key="Poison"},
 {node=12,spells=magicResistSpells,key="Magic"}
}
return {summonSpells=summonSpells,summonTierBonuses=summonTierBonuses,
 conjurationTiers=conjurationTiers,groups=groups,duration=SUMMON_DURATION,
 summonNodes={[1]="summon_necr_skelet",[2]="summon_necr_archer",[3]="summon_necr_mage",[27]="summon_necr_spirit"}}
