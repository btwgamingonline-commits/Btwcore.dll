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
    { skill = 0, warrior = "summon_warrior_00", archer = "summon_archer_00", mage = "summon_mage_00", spir = "summon_spir_00" },
    { skill = 50, warrior = "summon_warrior_01", archer = "summon_archer_01", mage = "summon_mage_01", spir = "summon_spir_01" },
    { skill = 100, warrior = "summon_warrior_02", archer = "summon_archer_02", mage = "summon_mage_02", spir = "summon_spir_02" },
    { skill = 150, warrior = "summon_warrior_03", archer = "summon_archer_03", mage = "summon_mage_03", spir = "summon_spir_03" },
    { skill = 200, warrior = "summon_warrior_04", archer = "summon_archer_04", mage = "summon_mage_04", spir = "summon_spir_04" },
    { skill = 250, warrior = "summon_warrior_05", archer = "summon_archer_05", mage = "summon_mage_05", spir = "summon_spir_05" },
    { skill = 300, warrior = "summon_warrior_06", archer = "summon_archer_06", mage = "summon_mage_06", spir = "summon_spir_06" },
    { skill = 350, warrior = "summon_warrior_07", archer = "summon_archer_07", mage = "summon_mage_07", spir = "summon_spir_07" },
    { skill = 400, warrior = "summon_warrior_08", archer = "summon_archer_08", mage = "summon_mage_08", spir = "summon_spir_08" },
    { skill = 450, warrior = "summon_warrior_09", archer = "summon_archer_09", mage = "summon_mage_09", spir = "summon_spir_09" },
    { skill = 500, warrior = "summon_warrior_10", archer = "summon_archer_10", mage = "summon_mage_10", spir = "summon_spir_10" },
    { skill = 550, warrior = "summon_warrior_11", archer = "summon_archer_11", mage = "summon_mage_11", spir = "summon_spir_11" },
    { skill = 600, warrior = "summon_warrior_12", archer = "summon_archer_12", mage = "summon_mage_12", spir = "summon_spir_12" },
    { skill = 650, warrior = "summon_warrior_13", archer = "summon_archer_13", mage = "summon_mage_13", spir = "summon_spir_13" },
    { skill = 700, warrior = "summon_warrior_14", archer = "summon_archer_14", mage = "summon_mage_14", spir = "summon_spir_14" },
    { skill = 750, warrior = "summon_warrior_15", archer = "summon_archer_15", mage = "summon_mage_15", spir = "summon_spir_15" },
    { skill = 800, warrior = "summon_warrior_16", archer = "summon_archer_16", mage = "summon_mage_16", spir = "summon_spir_16" },
    { skill = 850, warrior = "summon_warrior_17", archer = "summon_archer_17", mage = "summon_mage_17", spir = "summon_spir_17" },
    { skill = 900, warrior = "summon_warrior_18", archer = "summon_archer_18", mage = "summon_mage_18", spir = "summon_spir_18" },
    { skill = 950, warrior = "summon_warrior_19", archer = "summon_archer_19", mage = "summon_mage_19", spir = "summon_spir_19" },
    { skill = 1000, warrior = "summon_warrior_20", archer = "summon_archer_20", mage = "summon_mage_20", spir = "summon_spir_20" },
    { skill = 1050, warrior = "summon_warrior_21", archer = "summon_archer_21", mage = "summon_mage_21", spir = "summon_spir_21" },
    { skill = 1100, warrior = "summon_warrior_22", archer = "summon_archer_22", mage = "summon_mage_22", spir = "summon_spir_22" },
    { skill = 1150, warrior = "summon_warrior_23", archer = "summon_archer_23", mage = "summon_mage_23", spir = "summon_spir_23" },
    { skill = 1200, warrior = "summon_warrior_24", archer = "summon_archer_24", mage = "summon_mage_24", spir = "summon_spir_24" },
    { skill = 1250, warrior = "summon_warrior_25", archer = "summon_archer_25", mage = "summon_mage_25", spir = "summon_spir_25" },
    { skill = 1300, warrior = "summon_warrior_26", archer = "summon_archer_26", mage = "summon_mage_26", spir = "summon_spir_26" },
    { skill = 1350, warrior = "summon_warrior_27", archer = "summon_archer_27", mage = "summon_mage_27", spir = "summon_spir_27" },
    { skill = 1400, warrior = "summon_warrior_28", archer = "summon_archer_28", mage = "summon_mage_28", spir = "summon_spir_28" },
    { skill = 1450, warrior = "summon_warrior_29", archer = "summon_archer_29", mage = "summon_mage_29", spir = "summon_spir_29" },
    { skill = 1500, warrior = "summon_warrior_30", archer = "summon_archer_30", mage = "summon_mage_30", spir = "summon_spir_30" },
    { skill = 1550, warrior = "summon_warrior_31", archer = "summon_archer_31", mage = "summon_mage_31", spir = "summon_spir_31" },
    { skill = 1600, warrior = "summon_warrior_32", archer = "summon_archer_32", mage = "summon_mage_32", spir = "summon_spir_32" },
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
