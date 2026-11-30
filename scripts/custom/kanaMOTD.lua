local scriptConfig = {}

scriptConfig.loadFromFile = false
scriptConfig.showInChat = true
scriptConfig.showMessageBox = true

-- Заголовок окна (зелёный)
scriptConfig.motdWindowTitle = "[#green]=== НОВОСТИ СЕРВЕРА MORROWINDBTW ===[#default]"

-- Общая дата турнира
local tournamentDate = "[#green]Апрель 2026 года[#default]"

-- Список участников турнира с индивидуальным временем
local tournamentPlayers = {
    {name = "Элберт Учёный",          time = "Любое время"},
    {name = "Алан Свон",              time = "не ответил"},
    {name = "Midway",                 time = "Плавающий график"},
    {name = "Волан",                  time = "Любое время"},
    {name = "Мурайвра",               time = "Выходные дни"},
    {name = "Брат Дрекард",           time = "Любое время"},
    {name = "PontusEuxinus",          time = "не ответил"},
    {name = "Алькор",                 time = "не ответил"},
    {name = "Инженер",                time = "не ответил"},
    {name = "Baal",                   time = "не ответил"},
    {name = "Rise122_0",              time = "Воскресение с 9:00"},
    {name = "Энин",                   time = "не ответил"},
    {name = "Танец тени",             time = "не ответил"},
    {name = "Sony",                   time = "Будни после 19:00"}
}

-- НОВОСТЬ 1: Турнир (список участников)
local function buildTournamentNews()
    local news = "[#green] ТУРНИР: УЧАСТНИКИ И ИХ ДОСТУПНОЕ ВРЕМЯ [#default]\n"
    news = news .. "Общая дата турнира: " .. tournamentDate .. "\n"
    news = news .. "Участники (имя → время, когда игрок может участвовать):\n"
    for _, player in ipairs(tournamentPlayers) do
        news = news .. "• " .. player.name .. " → [#green]" .. player.time .. "[#default]\n"
    end
    news = news .. "[#yellow]Пишите время, чем быстрее, тем раньше приступим![#default]"
    return news
end

-- НОВОСТЬ 2: Открытие торгового дома
local function buildTradeHouseNews()
    local news = "[#green] ОТКРЫТИЕ ТОРГОВОГО ДОМА В БАЛМОРЕ [#default]\n"
    news = news .. "Теперь вы можете продавать и покупать предметы у ростовщицы Драласы Нитрион.\n"
    news = news .. "Используйте команду " .. color.Yellow .. "/trade" .. color.Default .. " для доступа к меню.\n"
    news = news .. "Выкладывайте товары на витрину, устанавливайте цены в разных валютах (золото, обрывки двемеров, золотые сферы, сферы испытания).\n"
	news = news .. "Используйте команду " .. color.Yellow .. "/dh" .. color.Default .. " для перемещения.\n"
    return news
end

-- НОВОСТЬ 3: Конкурс на лучшую статью
local function buildContestNews()
    local news = "[#green] КОНКУРС НА ЛУЧШУЮ СТАТЬЮ О СЕРВЕРЕ [#default]\n"
    news = news .. "Напишите яркий, развлекательный материал о нашем проекте. В статье должны быть:\n"
    news = news .. "- Заголовок, привлекающий внимание\n"
    news = news .. "- Картинка (иллюстрация)\n"
    news = news .. "- Текст с упоминанием нашего сообщества\n\n"
    news = news .. "[#green]Где публиковать?[#default] Готовую присылайте модератору/админ.:\n"
    news = news .. " ВКонтакте: https://vk.com/morrowind_btw\n"
    news = news .. " Telegram: https://t.me/Morrowind_BTW\n"
    news = news .. " Discord: https://discord.gg/CXGD3pZ7gc\n"
    return news
end

-- НОВОСТЬ 4: Финальное обращение (ЖЁЛТЫМ)
local function buildFinalMessage()
    local news = "[#yellow]Важно:[#default] Популярность и жизнь проекта MorrowindBTW зависят от общих усилий!\n"
    news = news .. "[#yellow]Каждая статья, каждый репост помогают серверу расти. Участвуйте и приглашайте друзей![#default]"
    return news
end

-- Объединение всех новостей
local function buildFullMOTD()
    return buildTournamentNews() .. "\n\n" .. buildTradeHouseNews() .. "\n\n" .. buildContestNews() .. "\n\n" .. buildFinalMessage()
end

---------------------------------------------------------------------------------------
jsonInterface = require("jsonInterface")
require("color")
---------------------------------------------------------------------------------------
local Hello = {}

local MOTDmessage
local MOTDtitle
local lowerColors = {}
local colorsInitialized = false

local function initColors()
    if colorsInitialized then return end
    for key, colorCode in pairs(color) do
        lowerColors[string.lower(key)] = colorCode
    end
    colorsInitialized = true
end

Hello.ProcessText = function(text)
    initColors()
    local function replacer(wildcard)
        local lc = string.lower(wildcard)
        if lowerColors[lc] then
            return lowerColors[lc]
        else
            return ("[##" .. wildcard .. "]")
        end
    end
    return text:gsub("%[#(%w+)%]", replacer)    
end

Hello.Load = function()
    local loadedData = jsonInterface.load("custom/kanaMOTD.json")
    MOTDmessage = loadedData and loadedData.mainMessage or buildFullMOTD()
    MOTDtitle = loadedData and loadedData.title or scriptConfig.motdWindowTitle
end

Hello.ShowMOTD = function(eventStatus, pid)
    if scriptConfig.loadFromFile then
        Hello.Load()
    else
        MOTDmessage = buildFullMOTD()
        MOTDtitle = scriptConfig.motdWindowTitle
    end
    
    local processedMessage = Hello.ProcessText(MOTDmessage)
    local processedTitle = Hello.ProcessText(MOTDtitle)
    
    if scriptConfig.showInChat then
        tes3mp.SendMessage(pid, processedMessage .. "\n")
    end
    
    if scriptConfig.showMessageBox then
        local boxMessage = ""
        if processedTitle ~= "" then
            boxMessage = boxMessage .. processedTitle .. "\n\n"
        end
        boxMessage = boxMessage .. processedMessage
        tes3mp.CustomMessageBox(pid, 100500, boxMessage, "Закрыть")
    end
end

Hello.Init = function()
    -- ничего не делаем, цвета инициализируются при первом вызове
end

---------------------------------------------------------------------------------------
customEventHooks.registerHandler("OnPlayerAuthentified", Hello.ShowMOTD)
---------------------------------------------------------------------------------------
return Hello