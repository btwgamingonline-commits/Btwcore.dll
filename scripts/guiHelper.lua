tableHelper = require("tableHelper")

guiHelper = {}
guiHelper.names = {"LOGIN", "REGISTER", "PLAYERSLIST", "CELLSLIST"}
guiHelper.ID = tableHelper.enum(guiHelper.names)

guiHelper.ShowLogin = function(pid)
    tes3mp.PasswordDialog(pid, guiHelper.ID.LOGIN, "Введите пароль", "")
end

guiHelper.ShowRegister = function(pid)
    tes3mp.PasswordDialog(pid, guiHelper.ID.REGISTER, "Создайте новый пароль:", "")
end

-- Инициализация данных при входе игрока
customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    if Players[pid] and Players[pid].data then
        -- Инициализация счетчиков убийств
        if Players[pid].data.totalKills == nil then
            Players[pid].data.totalKills = 0
        end
        if Players[pid].data.npcKills == nil then
            Players[pid].data.npcKills = 0
        end
        if Players[pid].data.playerKills == nil then
            Players[pid].data.playerKills = 0
        end
        
        -- Инициализация смертей
        if Players[pid].data.deaths == nil then
            Players[pid].data.deaths = {
                total = 0,
                byPlayers = 0,
                byNPCs = 0
            }
        end
    end
end)

-- Обработчик смертей игроков
customEventHooks.registerHandler("OnPlayerDeath", function(eventStatus, pid)
    if Players[pid] and Players[pid]:IsLoggedIn() then
        -- Инициализируем deaths если нет
        if not Players[pid].data.deaths then
            Players[pid].data.deaths = {
                total = 0,
                byPlayers = 0,
                byNPCs = 0
            }
        end
        
        Players[pid].data.deaths.total = Players[pid].data.deaths.total + 1
        
        -- Определяем тип смерти
        if tes3mp.DoesPlayerHavePlayerKiller(pid) then
            local killerPid = tes3mp.GetPlayerKillerPid(pid)
            if killerPid ~= pid and Players[killerPid] and Players[killerPid]:IsLoggedIn() then
                -- Смерть от игрока
                Players[pid].data.deaths.byPlayers = Players[pid].data.deaths.byPlayers + 1
                
                -- Увеличиваем счетчик убийств игроков у убийцы
                if not Players[killerPid].data.playerKills then
                    Players[killerPid].data.playerKills = 0
                end
                Players[killerPid].data.playerKills = Players[killerPid].data.playerKills + 1
                Players[killerPid].data.totalKills = Players[killerPid].data.totalKills + 1
                Players[killerPid]:QuicksaveToDrive()
            end
        else
            -- Смерть от NPC или самоубийство
            Players[pid].data.deaths.byNPCs = Players[pid].data.deaths.byNPCs + 1
        end
        
        Players[pid]:QuicksaveToDrive()
    end
end)

-- Обработчик убийств NPC
customEventHooks.registerHandler("OnActorDeath", function(eventStatus, pid, cellDescription, actors)
    for _, actor in pairs(actors) do
        local actorRefIdLower = string.lower(actor.refId)
        if actor.killer.pid ~= nil and actorRefIdLower ~= "player" then
            local killerPid = actor.killer.pid
            if Players[killerPid] and Players[killerPid]:IsLoggedIn() then
                -- Убийство NPC
                if Players[killerPid].data.npcKills == nil then
                    Players[killerPid].data.npcKills = 0
                end
                Players[killerPid].data.npcKills = Players[killerPid].data.npcKills + 1
                Players[killerPid].data.totalKills = Players[killerPid].data.totalKills + 1
                Players[killerPid]:QuicksaveToDrive()
            end
        end
    end
end)

local GetConnectedPlayerList = function()
    local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
    local fractionToRus = color.fractionToRus or {}
    local lastPid = tes3mp.GetLastPlayerId()
    local list = ""
    local divider = ""
    
    -- Функция для цвета пинга
    local function getPingColor(ping)
        if ping <= 10 then return color.LightGoldenRodYellow
		elseif ping <= 20 then return color.LightGreen
		elseif ping <= 50 then return color.YellowGreen
        elseif ping <= 90 then return color.LightPink
        elseif ping <= 128 then return color.LightSalmon
        elseif ping <= 190 then return color.PaleVioletRed
        else return color.Crimson end  -- Ярко красный
    end
    
    -- Функция для цвета смертей
    local function getDeathsColor(deaths)
        if deaths <= 10 then return color.GoldenRod
        elseif deaths <= 25 then return color.MediumSlateBlue
		elseif deaths <= 50 then return color.YellowGreen
		elseif deaths <= 100 then return color.LightGreen
        elseif deaths <= 200 then return color.LightPink
        else return color.PaleVioletRed end
    end
    
    -- Функция для цвета эффективности
    local function getEfficiencyColor(efficiency)
        -- Отрицательная эффективность
        if efficiency < 0 then return color.LightPink end
        if efficiency >= 3000 then return color.GoldenRod  -- Фиолетовый для экстремальных
        elseif efficiency >= 2000 then return color.MediumSlateBlue -- Золотой для очень высоких
        elseif efficiency >= 1000 then return color.YellowGreen  -- Зеленый для высоких
        elseif efficiency >= 500 then return color.LightGreen  -- Желтый для средних
        elseif efficiency >= 50 then return color.LightPink  -- Оранжевый для низких
        else return color.PaleVioletRed end  -- Красный для очень низких
    end
    
    -- Функция для цвета времени на сервере
    local function getDaysColor(days)
        if days <= 30 then return color.PaleVioletRed
        elseif days <= 90 then return color.LightPink
        elseif days <= 180 then return color.LightGreen
        elseif days <= 365 then return color.YellowGreen
        elseif days <= 730 then return color.MediumSlateBlue  -- Сиреневый
        else return color.GoldenRod end  -- Золотой для 730+ дней
    end
    
    -- Функция для цвета убийств существ
    local function getNPCKillsColor(kills)
        if kills <= 500 then return color.PaleVioletRed
        elseif kills <= 1500 then return color.LightPink
        elseif kills <= 3000 then return color.LightGreen
        elseif kills <= 6000 then return color.YellowGreen
        elseif kills <= 12000 then return color.MediumSlateBlue  -- Фиолетовый
        else return color.GoldenRod end  -- Золотой для 12000+
    end
    
    -- Функция для цвета убийств игроков
    local function getPlayerKillsColor(kills)
        if kills <= 20 then return color.PaleVioletRed
        elseif kills <= 70 then return color.LightPink
        elseif kills <= 150 then return color.LightGreen
        elseif kills <= 500 then return color.YellowGreen
        elseif kills <= 1000 then return color.MediumSlateBlue  -- Фиолетовый
        else return color.GoldenRod end  -- Золотой для 1000+
    end
    
    -- Функция для цвета общих убийств (комбинация NPC и Player убийств)
    local function getTotalKillsColor(totalKills, npcKills, playerKills)
        -- Берем максимальный цвет из двух типов убийств
        local npcColor = getNPCKillsColor(npcKills)
        local playerColor = getPlayerKillsColor(playerKills)
        
        -- Приоритет цветов: Золотой > Фиолетовый > Зеленый > Оранжевый > Желтый > Красный
        local colorPriority = {
            [color.GoldenRod] = 6,
            [color.MediumSlateBlue] = 5,
            [color.YellowGreen] = 4,
            [color.LightGreen] = 3,
            [color.LightPink] = 2,
            [color.PaleVioletRed] = 1
        }
        
        -- Возвращаем цвет с наивысшим приоритетом
        if (colorPriority[npcColor] or 0) > (colorPriority[playerColor] or 0) then
            return npcColor
        else
            return playerColor
        end
    end
    
    for playerIndex = 0, lastPid do
        if playerIndex == lastPid then
            divider = ""
        else
            divider = "\n\n"
        end
        
        if Players[playerIndex] ~= nil and Players[playerIndex]:IsLoggedIn() then
            local playerName = string.lower(Players[playerIndex].accountName)
            local playerFaction = nil
            local playerFactionEng = nil
            local isLeader = false
            
            -- Определение фракции игрока
            for rusFactionName, factionData in pairs(rpgData.fractions or {}) do
                if string.lower(factionData.master or "") == playerName then
                    playerFaction = rusFactionName
                    isLeader = true
                    -- Находим английское название для цвета
                    for engName, rusName in pairs(fractionToRus) do
                        if rusName == rusFactionName then
                            playerFactionEng = engName
                            break
                        end
                    end
                    break
                end
                
                if factionData.members then
                    for _, memberName in ipairs(factionData.members) do
                        if string.lower(memberName) == playerName then
                            playerFaction = rusFactionName
                            -- Находим английское название для цвета
                            for engName, rusName in pairs(fractionToRus) do
                                if rusName == rusFactionName then
                                    playerFactionEng = engName
                                    break
                                end
                            end
                            break
                        end
                    end
                    if playerFaction then break end
                end
            end
            
            -- Цвет строки (по фракции или по умолчанию)
            local lineColor = color.Vanilla
            if playerFactionEng and color[playerFactionEng] then
                lineColor = color[playerFactionEng]
            end
            
            -- Получаем данные об игроке
            local cellDescription = string.gsub(string.gsub(tes3mp.GetCell(playerIndex), "[\r\n]", ""), "^%s*(.-)%s*$", "%1")
            local daysOld = 0
            if Players[playerIndex].data.timestamps and Players[playerIndex].data.timestamps.creation then
                local creationTime = Players[playerIndex].data.timestamps.creation
                local currentTime = os.time()
                daysOld = math.floor((currentTime - creationTime) / (24 * 60 * 60))
            end
            
            local totalKills = Players[playerIndex].data.totalKills or 0
            local npcKills = Players[playerIndex].data.npcKills or 0
            local playerKills = Players[playerIndex].data.playerKills or 0
            
            local totalDeaths = 0
            local deathsByPlayers = 0
            local deathsByNPCs = 0
            if Players[playerIndex].data.deaths then
                totalDeaths = Players[playerIndex].data.deaths.total or 0
                deathsByPlayers = Players[playerIndex].data.deaths.byPlayers or 0
                deathsByNPCs = Players[playerIndex].data.deaths.byNPCs or 0
            end
            
            -- Получаем цвета по новым правилам
            local ping = tes3mp.GetAvgPing(Players[playerIndex].pid)
            local pingColor = getPingColor(ping)
            local daysColor = getDaysColor(daysOld)
            local npcKillsColor = getNPCKillsColor(npcKills)
            local playerKillsColor = getPlayerKillsColor(playerKills)
            local killsColor = getTotalKillsColor(totalKills, npcKills, playerKills)
            local deathsColor = getDeathsColor(totalDeaths)
            local playerDeathsColor = getDeathsColor(deathsByPlayers)
            local npcDeathsColor = getDeathsColor(deathsByNPCs)
            
            list = list .. lineColor .. "ID " .. tostring(Players[playerIndex].pid) .. ": " .. tostring(Players[playerIndex].name)

            -- Добавляем роль (Лидер или Участник)
            if playerFaction then
                if isLeader then
                    list = list .. " [" .. playerFaction .. "]" .. " [Лидер]"
                else
                    list = list .. " (" .. playerFaction .. ")"
                end
            end
            
            list = list .. "\n"
            
            -- Остальные данные с цветовым рейтингом
            list = list .. color.Vanilla .. " Задержка сети: " .. pingColor .. ping .. " мс" .. color.Vanilla .. "\n"
            list = list .. color.Vanilla .. " Время на сервере: " .. daysColor .. daysOld .. " дней" .. color.Vanilla .. "\n"
            list = list .. color.Vanilla .. " Убийства: " .. killsColor .. totalKills .. color.Vanilla .. " ("
            list = list .. color.Vanilla .. "существа: " .. npcKillsColor .. npcKills .. color.Vanilla .. ", "
            list = list .. color.Vanilla .. "игроки: " .. playerKillsColor .. playerKills .. color.Vanilla .. ")\n"
            list = list .. color.Vanilla .. " Поражения: " .. deathsColor .. totalDeaths .. color.Vanilla .. " ("
            list = list .. color.Vanilla .. "от игроков: " .. playerDeathsColor .. deathsByPlayers .. color.Vanilla .. ", "
            list = list .. color.Vanilla.. "от существ: " .. npcDeathsColor .. deathsByNPCs .. color.Vanilla .. ")\n"
            
            -- Эффективность
            local efficiency = (daysOld * 10) + (totalKills / 10) - (totalDeaths * 5)
            efficiency = math.floor(efficiency * 100 + 0.5) / 100
            
            -- Определяем цвет эффективности по новой функции
            local efficiencyColor = getEfficiencyColor(efficiency)
            
            -- Вся строка с эффективностью окрашивается в цвет эффективности
            list = list .. efficiencyColor .. " Общая эффективность: " .. efficiency .. " очков" .. color.Default .. divider
        end
    end
    
    return list
end

local GetLoadedCellList = function()
    local list = ""
    local divider = ""

    local cellCount = logicHandler.GetLoadedCellCount()
    local cellIndex = 0

    for key, value in pairs(LoadedCells) do
        cellIndex = cellIndex + 1

        if cellIndex == cellCount then
            divider = ""
        else
            divider = "\n"
        end

        list = list .. key .. " (auth: " .. LoadedCells[key]:GetAuthority() .. ", loaded by " ..
            LoadedCells[key]:GetVisitorCount() .. ")" .. divider
    end

    return list
end

local GetLoadedRegionList = function()
    local list = ""
    local divider = ""

    local regionCount = logicHandler.GetLoadedRegionCount()
    local regionIndex = 0

    for key, value in pairs(WorldInstance.storedRegions) do
        local visitorCount = WorldInstance:GetRegionVisitorCount(key)

        if visitorCount > 0 then
            regionIndex = regionIndex + 1

            if regionIndex == regionCount then
                divider = ""
            else
                divider = "\n"
            end

            list = list .. key .. " (auth: " .. WorldInstance:GetRegionAuthority(key) .. ", loaded by " ..
                visitorCount .. ")" .. divider
        end
    end

    return list
end

local GetPlayerInventoryList = function(pid)
    local list = ""
    local divider = ""
    local lastItemIndex = tableHelper.getCount(Players[pid].data.inventory)

    for index, currentItem in ipairs(Players[pid].data.inventory) do
        if index == lastItemIndex then
            divider = ""
        else
            divider = "\n"
        end

        list = list .. index .. ": " .. currentItem.refId .. " (count: " .. currentItem.count .. ")" .. divider
    end

    return list
end

guiHelper.ShowPlayerList = function(pid)
    local playerCount = logicHandler.GetConnectedPlayerCount()
    local label = "В игре " .. playerCount .. " игрок"

    if playerCount == 1 then
        label = label .. ":"
    elseif playerCount > 1 and playerCount < 5 then
        label = label .. "а:"
    else
        label = label .. "ов:"
    end

    tes3mp.ListBox(pid, guiHelper.ID.PLAYERSLIST, label, GetConnectedPlayerList())
end

guiHelper.ShowCellList = function(pid)
    local cellCount = logicHandler.GetLoadedCellCount()
    local label = cellCount .. " loaded cell"

    if cellCount ~= 1 then
        label = label .. "s"
    end

    tes3mp.ListBox(pid, guiHelper.ID.CELLSLIST, label, GetLoadedCellList())
end

guiHelper.ShowRegionList = function(pid)
    local regionCount = logicHandler.GetLoadedRegionCount()
    local label = regionCount .. " loaded region"

    if regionCount ~= 1 then
        label = label .. "s"
    end

    tes3mp.ListBox(pid, guiHelper.ID.CELLSLIST, label, GetLoadedRegionList())
end

guiHelper.ShowInventoryList = function(menuId, pid, inventoryPid)
    local inventoryCount = tableHelper.getCount(Players[pid].data.inventory)
    local label = inventoryCount .. " item"

    if inventoryCount ~= 1 then
        label = label .. "s"
    end

    tes3mp.ListBox(pid, menuId, label, GetPlayerInventoryList(inventoryPid))
end

return guiHelper