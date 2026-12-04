config = {}
config.dataPath = tes3mp.GetDataPath()
config.gameMode = "Default"
config.loginTime = 47340
config.maxClientsPerIP = 1
config.difficulty = 100
config.gameSettings = {{ name = "best attack", value = false }, { name = "always run", value = true }, { name = "prevent merchant equipping", value = false }, { name = "enchanted weapons are magical", value = true }, { name = "rebalance soul gem values", value = false }, { name = "barter disposition change is permanent", value = false }, { name = "strength influences hand to hand", value = -100 }, { name = "use magic item animations", value = true }, { name = "normalise race speed", value = false }, { name = "uncapped damage fatigue", value = false }, { name = "NPCs avoid collisions", value = true }, { name = "swim upward correction", value = false }, { name = "trainers training skills based on base skill", value = true }, { name = "always allow stealing from knocked out actors", value = false}}
config.defaultTimeTable = { year = 1, month = 1, day = 1, hour = 1, daysPassed = 1, dayTimeScale = 30, nightTimeScale = 40 }
config.chatWindowInstructions = color.Red .. "Дискорд сервер: " .. color.GreenYellow  .. "https://discord.gg/psBA4pGG" .. "\n" .. color.Warning .. "Окно чата: " .. color.GreenYellow  .. "Y\n" .. color.Warning .. "/menu: " .. color.GreenYellow  .. "Вызвать меню\n" .. color.Warning .. "/help: " .. color.GreenYellow  .. "Помощь игроку\n" .. color.Warning .. "Скрыть чат: " .. color.GreenYellow  .. "F2\n"
config.worldStartupScripts = {}
config.playerStartupScripts = {"bb_SR", "bbcWeaponSkills", "bbc_fd_main", "AO_PCSound", "HitPlayer", "O_MC"}
config.passTimeWhenEmpty = false
config.nightStartHour = 20
config.nightEndHour = 6
config.allowConsole = false
config.allowBedRest = true
config.allowWildernessRest = false
config.allowWait = false
config.shareJournal = false
config.shareFactionRanks = false
config.shareFactionExpulsion = false
config.shareFactionReputation = false
config.shareTopics = false
config.shareBounty = false
config.shareReputation = false
config.shareMapExploration = false
config.shareVideos = false
config.disabledClientScriptIds = {"T_ScNews_Echo_Spawner_Freq"}
config.synchronizedClientScriptIds = {"LocalState"}
config.useInstancedSpawn = true
config.instancedSpawn = {cellDescription = "Распутье", position = {3744, -7480, 7587}, rotation = {0.0, 75.5}, text = "Вы просыпаете в холодном поту..." .. "\n\nСДЕЛАЙ ВЫБОР немым криком проносится в вашей голове.", items = {{refId = "chargen statssheet", count = 1, charge = -1, enchantmentCharge = -1, soul = ""}}}
config.noninstancedSpawn = {cellDescription = "-3, -2", position = {-23894.0, -15079.0, 505}, rotation = {0, 1.2}, text = "Multiplayer skips over the original character generation." .. "\n\nAs a result, you start out with Caius Cosades' package.", items = {{refId = "bk_a1_1_caiuspackage", count = 1, charge = -1, enchantmentCharge = -1, soul = ""}}}
config.defaultRespawn = {cellDescription = "Balmora, Temple", position = {4700.5673828125, 3874.7416992188, 14758.990234375}, rotation = {0.25314688682556, 1.570611000061}}
config.respawnAtImperialShrine = true
config.respawnAtTribunalTemple = false
config.forbiddenCells = { "Верховная Канцелярия, Оружейная","Верховная Канцелярия, Трапезная","Верховная Канцелярия, жилые помещения I","Верховная Канцелярия, жилые помещения II","Верховная Канцелярия, жилые помещения III","Верховная Канцелярия, жилые помещения IV","Верховная Канцелярия, Темница" }
config.maxAttributeValue = 5000
config.maxSpeedValue = 2000
config.maxSkillValue = 5000
config.maxAcrobaticsValue = 5000
config.ignoreModifierWithMaxSkill = true
config.bannedEquipmentItems = { "helseth's ring" }
config.playersRespawn = true
config.deathTime = 1
config.deathPenaltyJailDays = 0
config.bountyResetOnDeath = false
config.bountyDeathPenalty = false
config.allowSuicideCommand = false
config.allowFixmeCommand = false
config.fixmeInterval = 30
config.rankColors = { serverOwner = color.Red, admin = color.Red, moderator = color.Red }
config.customMenuIds = { menuHelper = 9001, confiscate = 9002, recordPrint = 9003 }
config.menuHelperFiles = { "help", "MenuGroup" }
config.pingDifferenceRequiredForAuthority = 1100
config.enforcedLogLevel = 4
config.physicsFramerate = 60
config.allowOnContainerForUnloadedCells = true
config.enablePlayerCollision = true
config.enableActorCollision = true
config.enablePlacedObjectCollision = false
config.enforcedCollisionRefIds = {}
config.useActorCollisionForPlacedObjects = false
config.disallowedActivateRefIds = {}
config.disallowedDeleteRefIds = { "m'aiq" }
config.disallowedCreateRefIds = {}
config.disallowedLockRefIds = {}
config.disallowedTrapRefIds = {}
config.disallowedStateRefIds = {}
config.disallowedDoorStateRefIds = {}
config.maximumObjectScale = 10
config.generatedRecordIdPrefix = "$custom"
config.recordStoreLoadOrder = {{ "cell" }, { "gamesetting", "script", "spell", "potion", "enchantment", "bodypart", "armor", "clothing", "book", "weapon", "ingredient", "apparatus", "lockpick", "probe", "repair", "light", "miscellaneous", "creature", "npc", "container", "door", "activator", "static", "sound" }}
config.enchantableRecordTypes = { "armor", "book", "clothing", "weapon" }
config.carriableRecordTypes = { "spell", "potion", "armor", "book", "clothing", "weapon", "ingredient", "apparatus", "lockpick", "probe", "repair", "light", "miscellaneous" }
config.unplaceableRecordTypes = { "spell", "cell", "script", "gamesetting" }
config.validRecordSettings = { activator = { "baseId", "id", "name", "model", "script" }, apparatus = { "baseId", "id", "name", "model", "icon", "script", "subtype", "weight", "value", "quality" }, armor = { "baseId", "id", "name", "model", "icon", "script", "enchantmentId", "enchantmentCharge", "subtype", "weight", "value", "health", "armorRating" }, bodypart = { "baseId", "id", "subtype", "part", "model", "race", "vampireState", "flags" }, book = { "baseId", "id", "name", "model", "icon", "script", "enchantmentId", "enchantmentCharge", "text", "weight", "value", "scrollState", "skillId" }, cell = { "baseId", "id" }, clothing = { "baseId", "id", "name", "model", "icon", "script", "enchantmentId", "enchantmentCharge", "subtype", "weight", "value" }, container = { "baseId", "id", "name", "model", "script", "weight", "flags" }, creature = { "baseId", "id", "name", "model", "script", "scale", "bloodType", "subtype", "level", "health", "magicka", "fatigue", "soulValue", "damageChop", "damageSlash", "damageThrust", "aiFight", "aiFlee", "aiAlarm", "aiServices", "flags" }, door = { "baseId", "id", "name", "model", "openSound", "closeSound", "script" }, enchantment = { "baseId", "id", "subtype", "cost", "charge", "flags", "effects" }, gamesetting = { "baseId", "id", "intVar", "floatVar", "stringVar" }, ingredient = { "baseId", "id", "name", "model", "icon", "script", "weight", "value" }, light = { "baseId", "id", "name", "model", "icon", "sound", "script", "weight", "value", "time", "radius", "color", "flags" }, lockpick = { "baseId", "id", "name", "model", "icon", "script", "weight", "value", "quality", "uses" }, miscellaneous = { "baseId", "id", "name", "model", "icon", "script", "weight", "value", "keyState" }, npc = { "baseId", "inventoryBaseId", "id", "name", "script", "flags", "gender", "race", "model", "hair", "head", "class", "faction", "level", "health", "magicka", "fatigue", "aiFight", "aiFlee", "aiAlarm", "aiServices", "autoCalc" }, potion = { "baseId", "id", "name", "model", "icon", "script", "weight", "value", "autoCalc" }, probe = { "baseId", "id", "name", "model", "icon", "script", "weight", "value", "quality", "uses" }, repair = { "baseId", "id", "name", "model", "icon", "script", "weight", "value", "quality", "uses" }, script = { "baseId", "id", "scriptText" }, spell = { "baseId", "id", "name", "subtype", "cost", "flags", "effects" }, static = { "baseId", "id", "model" }, weapon = { "baseId", "id", "name", "model", "icon", "script", "enchantmentId", "enchantmentCharge", "subtype", "weight", "value", "health", "speed", "reach", "damageChop", "damageSlash", "damageThrust", "flags" }, sound = { "baseId", "id", "sound", "volume", "pitch" }}
config.requiredRecordSettings = { activator = { "name", "model" }, apparatus = { "name", "model" }, armor = { "name", "model" }, bodypart = { "subtype", "part", "model" }, book = { "name", "model" }, cell = { "id" }, clothing = { "name", "model" }, container = { "name", "model" }, creature = { "name", "model" }, door = { "name", "model" }, enchantment = {}, gamesetting = { "id" }, ingredient = { "name", "model" }, light = { "model" }, lockpick = { "name", "model" }, miscellaneous = { "name", "model" }, npc = { "name", "race", "class" }, potion = { "name", "model" }, probe = { "name", "model" }, repair = { "name", "model" }, script = { "id" }, spell = { "name" }, static = { "model" }, weapon = { "name", "model" }, sound = { "sound" }}
config.mutuallyExclusiveRecordSettings = { gamesetting = { "intVar", "floatVar", "stringVar" }}
config.numericalRecordSettings = { "subtype", "charge", "cost", "value", "weight", "quality", "uses", "time", "radius", "health", "armorRating", "speed", "reach", "scale", "part", "bloodType", "level", "magicka", "fatigue", "soulValue", "aiFight", "aiFlee", "aiAlarm", "aiServices", "autoCalc", "gender", "flags", "enchantmentCharge", "intVar", "floatVar" }
config.booleanRecordSettings = { "scrollState", "keyState", "vampireState" }
config.minMaxRecordSettings = { "damageChop", "damageSlash", "damageThrust" }
config.rgbRecordSettings = { "color" }
config.cellPacketTypes = { "delete", "place", "spawn", "lock", "trap", "scale", "state", "miscellaneous", "doorState", "clientScriptLocal", "container", "equipment", "ai", "death", "actorList", "position", "statsDynamic", "spellsActive", "cellChangeTo", "cellChangeFrom" }
config.enforceDataFiles = true
config.ignoreScriptErrors = true
config.databaseType = "json"
config.databasePath = config.dataPath .. "/database.db"
config.disallowedNameStrings = { "bitch", "blowjob", "blow job", "cocksuck", "cunt", "ejaculat", "faggot", "fellatio", "fuck", "gas the ", "Hitler", "jizz", "nigga", "nigger", "smegma", "vagina", "whore", "https://", "eternalworld", "eternal world", "eternal-world", "eternal_world", "ew", "otf", "opentes", "open tes federation", "open tes fed", "project nirn", "project n!rn", "projectnirn", "project-nirn", "project_nirn", "nirn", "n!rn", "discord.gg/eternalworld", "discord.gg/otf", "discord.gg/nirn", "eternalworld.com", "otf.com", "этернал", "этернал ворлд", "этерналворлд", "отф", "опен тес федератион", "проект н!рн", "хуй", "пизда", "ебать", "блядь", "блять", "пиздец", "пизд", "хуле", "хули", "нахуй", "похуй", "залупа", "мудак", "мудила", "муде", "манда", "пидор", "пидорас", "петух", "гондон", "гандон", "дрочить", "дроч", "сперма", "гoвнo", "говно", "жопа", "срать", "ссать", "пердеть", "бздеть", "дристать", "блевать", "елда", "сиповка", "секель", "молофья", "минжа", "курва", "менстра", "хер", "куна", "целка", "трахать", "минет", "жрать", "лошара", "чмо", "чмошник", "шлюха", "шмара", "шалава", "шалашовка", "проститутка", "блудница", "ублюдок", "выблядок", "падла", "падлюка", "гад", "тварь", "сука", "сучка", "кобель", "козел", "козлина", "баран", "осел", "дебил", "идиот", "кретин", "даун", "имбецил", "шизик", "олень", "сопляк", "анальный", "вагина", "влагалище", "пенис", "член", "мошонка", "яички", "семяизвержение", "оральный", "фелляция", "кунилингус", "отсосать", "засосать", "членосос" }
config.playerKeyOrder = { "login", "name", "passwordHash", "passwordSalt", "timestamps", "settings", "character", "customClass", "location", "stats", "fame", "shapeshift", "attributes", "attributeSkillIncreases", "skills", "skillProgress", "recordLinks", "equipment", "inventory", "spellbook", "books", "factionRanks", "factionReputation", "factionExpulsion", "mapExplored", "ipAddresses", "customVariables", "admin", "difficulty", "enforcedLogLevel", "physicsFramerate", "consoleAllowed", "bedRestAllowed", "wildernessRestAllowed", "waitAllowed", "gender", "race", "head", "hair", "class", "birthsign", "cell", "posX", "posY", "posZ", "rotX", "rotZ", "healthBase", "healthCurrent", "magickaBase", "magickaCurrent", "fatigueBase", "fatigueCurrent" }
config.cellKeyOrder = { "packets", "entry", "lastVisit", "recordLinks", "objectData", "refId", "count", "charge", "enchantmentCharge", "location", "actorList", "ai", "summon", "stats", "cellChangeFrom", "cellChangeTo", "container", "death", "delete", "doorState", "equipment", "inventory", "lock", "place", "position", "scale", "spawn", "state", "statsDynamic", "trap" }
config.recordstoreKeyOrder = { "general", "permanentRecords", "generatedRecords", "recordLinks", "id", "baseId", "name", "subtype", "gender", "race", "hair", "head", "class", "faction", "cost", "value", "charge", "weight", "autoCalc", "flags", "icon", "model", "script", "attribute", "skill", "rangeType", "area", "duration", "magnitudeMax", "magnitudeMin", "effects", "players", "cells", "global" }
config.worldKeyOrder = { "general", "time", "topics", "kills", "journal", "customVariables", "type", "index", "quest", "actorRefId", "year", "month", "day", "hour", "daysPassed", "timeScale" }
return config