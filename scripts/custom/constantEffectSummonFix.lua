-- NecromancerSummons.lua (финал: привязка к длительности заклинания, контроль в сохранениях)
local necromancer = {}
-- ========== НАСТРОЙКИ ==========
local USE_CONJURATION_SCALING = true
local USE_UPGRADE_SPELLS = true
local SUMMON_DURATION = 600   -- должна совпадать с duration в записях заклинаний -- bs_UN_SkeletonArise2
-- Заклинания призыва (существуют в игре, имеют duration)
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
    { skill = 2000, warrior = "necr_", archer = "necr_",  mage = "skeleton_mage_5",  spir = "skeleton" }
}
-- Постоянные усиления (10 минут)
local PERMANENT_DURATION = 600
-- Броня (Shield)
local armorSpells = {
    ["o_s_summon_armor_1"]  = { tier = 1,  effects = {{ id = 3, magnitude = 200,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_2"]  = { tier = 2,  effects = {{ id = 3, magnitude = 400,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_3"]  = { tier = 3,  effects = {{ id = 3, magnitude = 600,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_4"]  = { tier = 4,  effects = {{ id = 3, magnitude = 800,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_5"]  = { tier = 5,  effects = {{ id = 3, magnitude = 1000, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_6"]  = { tier = 6,  effects = {{ id = 3, magnitude = 1200, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_7"]  = { tier = 7,  effects = {{ id = 3, magnitude = 1400, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_8"]  = { tier = 8,  effects = {{ id = 3, magnitude = 1600, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_9"]  = { tier = 9,  effects = {{ id = 3, magnitude = 1800, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_armor_10"] = { tier = 10, effects = {{ id = 3, magnitude = 2200, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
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
    ["o_s_summon_health_1"]  = { tier = 1,  effects = {{ id = 80, magnitude = 100,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_2"]  = { tier = 2,  effects = {{ id = 80, magnitude = 200,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_3"]  = { tier = 3,  effects = {{ id = 80, magnitude = 300,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_4"]  = { tier = 4,  effects = {{ id = 80, magnitude = 500,   duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_5"]  = { tier = 5,  effects = {{ id = 80, magnitude = 1000,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_health_6"]  = { tier = 6,  effects = {{ id = 80, magnitude = 1200,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_7"]  = { tier = 7,  effects = {{ id = 80, magnitude = 1600,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_8"]  = { tier = 8,  effects = {{ id = 80, magnitude = 2000,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_9"]  = { tier = 9,  effects = {{ id = 80, magnitude = 2400,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_health_10"] = { tier = 10, effects = {{ id = 80, magnitude = 3000,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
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
    ["o_s_summon_speed_1"]  = { tier = 1,  effects = {{ id = 10, magnitude = 25,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_2"]  = { tier = 2,  effects = {{ id = 10, magnitude = 50,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_3"]  = { tier = 3,  effects = {{ id = 10, magnitude = 75,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_4"]  = { tier = 4,  effects = {{ id = 10, magnitude = 100, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_5"]  = { tier = 5,  effects = {{ id = 10, magnitude = 125, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_speed_6"]  = { tier = 6,  effects = {{ id = 10, magnitude = 150, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_7"]  = { tier = 7,  effects = {{ id = 10, magnitude = 175, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_8"]  = { tier = 8,  effects = {{ id = 10, magnitude = 200, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_9"]  = { tier = 9,  effects = {{ id = 10, magnitude = 225, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_speed_10"] = { tier = 10, effects = {{ id = 10, magnitude = 250, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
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
	["o_s_summon_light_6"] =  { tier = 1, effects = {{ id = 41, magnitude = 30, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_7"] =  { tier = 2, effects = {{ id = 41, magnitude = 35, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_8"] =  { tier = 3, effects = {{ id = 41, magnitude = 40, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_9"] =  { tier = 4, effects = {{ id = 41, magnitude = 45, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_10"] = { tier = 5, effects = {{ id = 41, magnitude = 50, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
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
    ["o_s_summon_light_1"]  = { tier = 1, effects = {{ id = 5, magnitude = 50,  duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_2"]  = { tier = 2, effects = {{ id = 5, magnitude = 100, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_3"]  = { tier = 3, effects = {{ id = 5, magnitude = 150, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_4"]  = { tier = 4, effects = {{ id = 5, magnitude = 200, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_5"]  = { tier = 5, effects = {{ id = 5, magnitude = 250, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
	["o_s_summon_light_6"]  = { tier = 1, effects = {{ id = 5, magnitude = 300, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_7"]  = { tier = 2, effects = {{ id = 5, magnitude = 350, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_8"]  = { tier = 3, effects = {{ id = 5, magnitude = 400, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_9"]  = { tier = 4, effects = {{ id = 5, magnitude = 450, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_light_10"] = { tier = 5, effects = {{ id = 5, magnitude = 500, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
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
    ["o_s_summon_mresist_6"]  = { tier = 1, effects = {{ id = 93, magnitude = 60, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_7"]  = { tier = 2, effects = {{ id = 93, magnitude = 65, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_8"]  = { tier = 3, effects = {{ id = 93, magnitude = 70, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_9"]  = { tier = 4, effects = {{ id = 93, magnitude = 75, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
    ["o_s_summon_mresist_10"] = { tier = 5, effects = {{ id = 93, magnitude = 80, duration = PERMANENT_DURATION, timeLeft = PERMANENT_DURATION, arg = -1 }} },
}
-- Сопротивление магии (Resist Magicka)
local justeffect = {
    ["summon_necr_skelet"] = { tier = 1, effects = {{ id = 130, magnitude = 1, duration = 1, timeLeft = 1, arg = -1 }} },
}
local upgradeGroups = {
    { spells = armorSpells,         effectName = "SummonArmor" },
    { spells = sanctuarySpell,      effectName = "SummonSanctuarySpell" },
    { spells = attackSpells,        effectName = "SummonAttack" },
    { spells = healthSpells,        effectName = "SummonHealth" },
    { spells = regenSpells,         effectName = "SummonRegen" },
    { spells = speedSpells,         effectName = "SummonSpeed" },
    { spells = chameleonSpells,     effectName = "SummonChameleon" },
    { spells = lightSpells,         effectName = "SummonLight" },
    { spells = resistFireSpells,    effectName = "SummonResistFire" },
    { spells = resistFrostSpells,   effectName = "SummonResistFrost" },
    { spells = AnsShockSpells,      effectName = "SummonAnsShock" },
    { spells = resistPoisonSpells,  effectName = "SummonResistPoison" },
    { spells = magicResistSpells,   effectName = "SummonResistMagic" },
	{ spells = justeffect,          effectName = "Summonjusteffect" },
}

-- ========== ДАННЫЕ ИГРОКА ==========
local function initPlayerData(pid)
    local player = Players[pid]
    if not player then return end
    if not player.data.customVariables then player.data.customVariables = {} end
    if not player.data.customVariables.necromancer then player.data.customVariables.necromancer = {} end
    local d = player.data.customVariables.necromancer
    if not d.summons then d.summons = {} end
    if not d.spellToSummon then d.spellToSummon = {} end
end

-- ========== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ==========
local function playerHasSpell(pid, spellId)
    local player = Players[pid]
    return player and player.data and player.data.spellbook and tableHelper.containsValue(player.data.spellbook, spellId)
end

local function calculateSummonLimit(pid)
    local limit = 1
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return limit end
    for spellId, bonus in pairs(summonTierBonuses) do
        if playerHasSpell(pid, spellId) then limit = limit + bonus end
    end
    return limit
end

local conjurationCache = {}
local function getConjurationSkill(pid)
    local now = os.time()
    if conjurationCache[pid] and (now - conjurationCache[pid].time) < 2 then
        return conjurationCache[pid].value
    end
    local id = tes3mp.GetSkillId("Conjuration") or 0
    local base = tes3mp.GetSkillBase(pid, id) or 0
    local mod  = tes3mp.GetSkillModifier(pid, id) or 0
    local dmg  = tes3mp.GetSkillDamage(pid, id) or 0
    local val = math.max(0, base + mod - dmg)
    conjurationCache[pid] = { time = now, value = val }
    return val
end

local function getSkeletonRefId(pid, summonType)
    if not USE_CONJURATION_SCALING then
        return (summonType == "warrior" and "skeleton_warrior_1") or
               (summonType == "archer" and "skeleton_archer") or
			   (summonType == "spir" and "spirit_lesser") or
               (summonType == "mage" and "skeleton_mage_apprentice") or "skeleton_warrior_1"
    end
    local skill = getConjurationSkill(pid)
    local best = conjurationTiers[1]
    for _, tier in ipairs(conjurationTiers) do
        if skill >= tier.skill then best = tier else break end
    end
    return best[summonType] or "skeleton_warrior_1"
end

local function getUpgradeEffects(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return {} end
    local effectsArray = {}
    for _, group in ipairs(upgradeGroups) do
        local bestTier = 0
        local bestEffects = nil
        for spellId, data in pairs(group.spells) do
            if playerHasSpell(pid, spellId) and data.tier > bestTier then
                bestTier = data.tier
                bestEffects = data.effects
            end
        end
        if bestEffects then
            local spellName = group.effectName .. "_Tier" .. bestTier
            effectsArray[spellName] = {{
                displayName = spellName,
                stackingState = false,
                effects = bestEffects,
                startTime = os.time()
            }}
        end
    end
    return effectsArray
end

-- addEffectToActor (из скрипта №4) -- без изменений
local function addEffectToActor(pid, cellDescription, uniqueIndex, effectArray)
    if (pid == nil or (Players[pid] and Players[pid]:IsLoggedIn())) and uniqueIndex and effectArray then
        local cell = LoadedCells[cellDescription]
        if cell then
            local obj = cell.data.objectData[uniqueIndex]
            if obj then
                if not obj.spellsActive then obj.spellsActive = {} end
                for sid, sdata in pairs(effectArray) do obj.spellsActive[sid] = sdata end
                local auth = cell:GetAuthority() or pid
                if type(auth) ~= "number" then return end
                tes3mp.ClearActorList()
                tes3mp.SetActorListPid(auth)
                tes3mp.SetActorListCell(cellDescription)
                local parts = uniqueIndex:split("-")
                tes3mp.SetActorRefNum(parts[1])
                tes3mp.SetActorMpNum(parts[2])
                local copy = tableHelper.deepCopy(effectArray)
                packetBuilder.AddActorSpellsActive(uniqueIndex, copy, enumerations.spellbook.ADD)
                tes3mp.SendActorSpellsActiveChanges()
                tableHelper.insertValueIfMissing(cell.data.packets.spellsActive, uniqueIndex)
            end
        end
    end
end

-- Удаление призывного существа (полная очистка)
local function deleteSummon(pid, uniqueIndex)
    local player = Players[pid]
    if not player then return end
    local d = player.data.customVariables and player.data.customVariables.necromancer
    local info = d and d.summons[uniqueIndex]
    if info then     -- Удаляем из персональных списков
        if info.spellId then d.spellToSummon[info.spellId] = nil end
        d.summons[uniqueIndex] = nil
    end
    if player.summons then player.summons[uniqueIndex] = nil end
    local cell = logicHandler.GetCellContainingActor(uniqueIndex)     -- Удаляем объект из мира
    if cell then
        cell:DeleteObjectData(uniqueIndex)
        logicHandler.DeleteObjectForEveryone(cell.description, uniqueIndex)
        tableHelper.removeValue(cell.data.packets.actorList, uniqueIndex)         -- Очищаем списки пакетов ячейки
        tableHelper.removeValue(cell.data.packets.spawn, uniqueIndex)
        tableHelper.removeValue(cell.data.packets.ai, uniqueIndex)
        tableHelper.removeValue(cell.data.packets.spellsActive, uniqueIndex)
    end
end

-- Создание существа
local function spawnSummon(pid, refId, spellId, upgradeEffects)
    local cellDesc = tes3mp.GetCell(pid)
    if not cellDesc then return nil end
    local posX, posY, posZ = tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)
    local rotX, rotZ = tes3mp.GetRotX(pid), tes3mp.GetRotZ(pid)
    local loc = { posX = posX + 100, posY = posY, posZ = posZ, rotX = rotX, rotY = 0, rotZ = rotZ }
    local objData = { refId = refId, count = 1, charge = -1, enchantmentCharge = -1, soul = -1 }
    local uid = logicHandler.CreateObjectAtLocation(cellDesc, loc, objData, "spawn")
    if not uid then return nil end

    logicHandler.LoadCell(cellDesc)
    local cell = LoadedCells[cellDesc]
    if cell then
        -- summon-данные (нужны для контроля при сохранении/загрузке)
        cell.data.objectData[uid].summon = {
            duration = SUMMON_DURATION,
            effectId = 120,
            spellId = spellId,
            startTime = os.time(),
            summoner = { playerName = Players[pid].accountName }
        }

        if cell.authority then
            logicHandler.SetAIForActor(cell, uid, enumerations.ai.FOLLOW, pid)
        else
            local aiData = dataTableBuilder.BuildAIData(pid, nil, enumerations.ai.FOLLOW, nil, nil, nil, 0, 0, false)
            cell.data.objectData[uid].ai = aiData
            tableHelper.insertValueIfMissing(cell.data.packets.ai, uid)
            cell:QuicksaveToDrive()
        end
    end

    if upgradeEffects and next(upgradeEffects) then
        addEffectToActor(pid, cellDesc, uid, upgradeEffects)
    end
    return uid
end

-- ========== ОЧИСТКА «БЕСХОЗНЫХ» СУЩЕСТВ (из constantEffectSummonsFix) ==========
local function checkForStraySummons(pid, cellDescription)
    local cell = LoadedCells[cellDescription]
    if not cell then return end
    local toDelete = {}
    for _, uid in pairs(cell.data.packets.actorList) do
        local obj = cell.data.objectData[uid]
        if obj and obj.summon then
            local summoner = obj.summon.summoner
            if summoner and summoner.playerName then
                local ownerFound = false
                for _, pl in pairs(Players) do
                    if pl and pl:IsLoggedIn() then
                        local necro = pl.data.customVariables and pl.data.customVariables.necromancer
                        if necro and necro.summons[uid] then
                            ownerFound = true
                            break
                        end
                    end
                end
                if not ownerFound then
                    table.insert(toDelete, uid)
                end
            else
                -- NPC-призыв или повреждённая запись — удаляем
                table.insert(toDelete, uid)
            end
        end
    end
    for _, uid in ipairs(toDelete) do
        -- Полное удаление объекта и всех его следов
        cell:DeleteObjectData(uid)
        logicHandler.DeleteObjectForEveryone(cellDescription, uid)
        tableHelper.removeValue(cell.data.packets.actorList, uid)
        tableHelper.removeValue(cell.data.packets.spawn, uid)
        tableHelper.removeValue(cell.data.packets.ai, uid)
        tableHelper.removeValue(cell.data.packets.spellsActive, uid)
    end
end

-- ========== ОБРАБОТЧИК ЗАКЛИНАНИЙ ==========
local function OnPlayerSpellsActive(eventStatus, pid, playerPacket)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local action = playerPacket.action
    local spells = playerPacket.spellsActive
    if not spells then return end

    initPlayerData(pid)
    local d = player.data.customVariables.necromancer

    for spellId, _ in pairs(spells) do
        local cfg = summonSpells[spellId]
        if cfg then
            if action == enumerations.spellbook.ADD then
                -- Удаляем предыдущее существо этого заклинания
                local old = d.spellToSummon[spellId]
                if old then deleteSummon(pid, old) end

                -- Проверка общего лимита
                local limit = calculateSummonLimit(pid)
                if tableHelper.getCount(d.summons) >= limit then
                    local oldest, oldTime = nil, math.huge
                    for uid, info in pairs(d.summons) do
                        local t = info.created or 0
                        if t < oldTime then oldest, oldTime = uid, t end
                    end
                    if oldest then deleteSummon(pid, oldest) end
                end
                local refId = getSkeletonRefId(pid, cfg.type)
                if refId then
                    local upgrades = USE_UPGRADE_SPELLS and getUpgradeEffects(pid) or {}
                    local uid = spawnSummon(pid, refId, spellId, upgrades)
                    if uid then
                        d.summons[uid] = {
                            refId = refId,
                            spellId = spellId,
                            cell = tes3mp.GetCell(pid),
                            upgrades = upgrades,
                            created = os.time()
                        }
                        d.spellToSummon[spellId] = uid
                        if not player.summons then player.summons = {} end
                        player.summons[uid] = refId
                    end
                end
            elseif action == enumerations.spellbook.REMOVE then
                local uid = d.spellToSummon[spellId]
                if uid then deleteSummon(pid, uid) end
            end
        end
    end
end

-- ========== СОБЫТИЯ ==========
customEventHooks.registerHandler("OnPlayerSpellsActive", OnPlayerSpellsActive)

customEventHooks.registerHandler("OnActorDeath", function(eventStatus, pid, cellDescription, actors)
    for uid, _ in pairs(actors) do
        for _, player in pairs(Players) do
            if player and player:IsLoggedIn() then
                local d = player.data.customVariables.necromancer
                if d and d.summons[uid] then
                    deleteSummon(player.pid, uid)
                    break
                end
            end
        end
    end
end)

customEventHooks.registerHandler("OnObjectHit", function(eventStatus, pid, cellDescription, objects, targetPlayers)
    if not pid or not Players[pid] then return end
    local d = Players[pid].data.customVariables.necromancer
    if not d then return end
    for _, uid in ipairs(objects) do
        if d.summons[uid] then deleteSummon(pid, uid) end
    end
end)

customEventHooks.registerHandler("OnPlayerCellChange", function(eventStatus, pid, playerPacket, previousCellDescription)
    if previousCellDescription then
        checkForStraySummons(pid, previousCellDescription)
    end
    checkForStraySummons(pid, playerPacket.location.cell)
end)

customEventHooks.registerHandler("OnPlayerDisconnect", function(eventStatus, pid)
    local player = Players[pid]
    if not player then return end
    local d = player.data.customVariables.necromancer
    if d then
        for uid, _ in pairs(d.summons) do deleteSummon(pid, uid) end
    end
    conjurationCache[pid] = nil
end)

-- ========== ИНТЕГРАЦИЯ С СОХРАНЕНИЕМ/ЗАГРУЗКОЙ (предотвращает появление мусора после рестарта) ==========
customEventHooks.registerHandler("OnServerPostInit", function(eventStatus)
    function Cell:SaveObjectsSpawned(objects)
        for uniqueIndex, object in pairs(objects) do
            local location = object.location
            local preventSave = false
            if tableHelper.getCount(location) == 6 and tableHelper.usesNumericalValues(location) and
                self:ContainsPosition(location.posX, location.posY) then
                local refId = object.refId
                self:InitializeObjectData(uniqueIndex, refId)
                self.data.objectData[uniqueIndex].location = location

                if object.summon ~= nil then
                    local summonDuration = object.summon.duration
                    if summonDuration == 0 then summonDuration = 999 end
                    if summonDuration > 0 then
                        local summon = {}
                        summon.duration = summonDuration
                        summon.effectId = object.summon.effectId
                        summon.spellId = object.summon.spellId
                        summon.startTime = object.summon.startTime
                        summon.summoner = {}
                        if object.summon.hasPlayerSummoner then
                            local summonerPid = object.summon.summoner.pid
                            summon.summoner.playerName = object.summon.summoner.playerName
                            if Players[summonerPid] ~= nil then
                                -- Лимит уже должен быть соблюдён, но на всякий случай оставляем
                                local playerSummonLimit = calculateSummonLimit(summonerPid)
                                if playerSummonLimit > 0 then
                                    local activeCount = 0
                                    for _ in pairs(Players[summonerPid].summons) do activeCount = activeCount + 1 end
                                    if activeCount >= playerSummonLimit then
                                        local temp = {}
                                        for uIdx, _ in pairs(Players[summonerPid].summons) do temp[#temp+1] = uIdx end
                                        table.sort(temp)
                                        local over = (activeCount - playerSummonLimit) + 1
                                        for n = 1, over do
                                            local tIdx = temp[n]
                                            local c = logicHandler.GetCellContainingActor(tIdx)
                                            if c then
                                                logicHandler.DeleteObject(summonerPid, c.description, tIdx, true)
                                                c:DeleteObjectData(tIdx)
                                            end
                                            Players[summonerPid].summons[tIdx] = nil
                                        end
                                    end
                                end
                                Players[summonerPid].summons[uniqueIndex] = refId
                            else
                                preventSave = true
                            end
                        else
                            summon.summoner.refId = object.summon.summoner.refId
                            summon.summoner.uniqueIndex = object.summon.summoner.uniqueIndex
                        end
                        if not preventSave then
                            self.data.objectData[uniqueIndex].summon = summon
                        end
                    end
                end

                if not preventSave then
                    table.insert(self.data.packets.spawn, uniqueIndex)
                    table.insert(self.data.packets.actorList, uniqueIndex)
                    if logicHandler.IsGeneratedRecord(refId) then
                        local recordStore = logicHandler.GetRecordStoreByRecordId(refId)
                        if recordStore then
                            self:AddLinkToRecord(recordStore.storeType, refId, uniqueIndex)
                        end
                    end
                end
            end
        end
    end

    function Cell:LoadObjectsSpawned(pid, objectData, uniqueIndexArray, forEveryone)
        local objectCount = 0
        tes3mp.ClearObjectList()
        tes3mp.SetObjectListPid(pid)
        tes3mp.SetObjectListCell(self.description)

        for _, uniqueIndex in pairs(uniqueIndexArray) do
            if objectData[uniqueIndex] ~= nil then
                local location = objectData[uniqueIndex].location
                local shouldSkip = false
                if type(location) == "table" and tableHelper.getCount(location) == 6 and
                    tableHelper.usesNumericalValues(location) and
                    self:ContainsPosition(location.posX, location.posY) then

                    local summon = objectData[uniqueIndex].summon
                    if summon ~= nil then
                        local currentTime = os.time()
                        local summonDuration = summon.duration
                        if summonDuration == 0 then summonDuration = 2419200 end
                        local finishTime = summon.startTime + summonDuration
                        if currentTime >= finishTime then
                            self:DeleteObjectData(uniqueIndex)
                            shouldSkip = true
                        elseif summon.summoner.playerName ~= nil then
                            if not logicHandler.IsPlayerNameLoggedIn(summon.summoner.playerName) then
                                self:DeleteObjectData(uniqueIndex)
                                shouldSkip = true
                            end
                        elseif summon.summoner.uniqueIndex == nil then
                            shouldSkip = true
                        end
                    elseif objectData[uniqueIndex].refId ~= nil and string.match(objectData[uniqueIndex].refId, "_summon") then
                        shouldSkip = true
                    end

                    if not shouldSkip then
                        packetBuilder.AddObjectSpawn(uniqueIndex, objectData[uniqueIndex])
                        objectCount = objectCount + 1
                    end
                else
                    objectData[uniqueIndex] = nil
                    tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
                end
            end
        end

        if objectCount > 0 then
            tes3mp.SendObjectSpawn(forEveryone)
        end
    end
end)

return necromancer