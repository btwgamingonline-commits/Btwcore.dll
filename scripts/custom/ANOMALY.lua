local config = {
    anomaliesDataPath = "data/temporal_anomalies.json",
    checkInterval = 915,
    banMessage = "Блокировка за подозрительные действия"
}

local anomaliesChecker = {}

-- Функция для загрузки JSON файла с аномалиями через jsonInterface
function anomaliesChecker.LoadAnomaliesData()
    local success, data = pcall(jsonInterface.load, config.anomaliesDataPath)
    if success and data then
        return data
    else
        if not success then
            tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка загрузки JSON: " .. tostring(data))
        else
            tes3mp.LogMessage(enumerations.log.WARN, "[AnomaliesChecker] Файл аномалий не найден или пуст: " .. config.anomaliesDataPath)
        end
    end
    return nil
end

-- Безопасная проверка, что игрок существует и залогинен
function anomaliesChecker.IsPlayerValid(pid)
    return Players[pid] ~= nil and Players[pid]:IsLoggedIn()
end

-- Функция бана игрока (используем тот же подход что в рабочем скрипте)
function anomaliesChecker.DeleteCharacter(pid)
    if not anomaliesChecker.IsPlayerValid(pid) then
        tes3mp.LogMessage(enumerations.log.WARN, "[AnomaliesChecker] Попытка бана несуществующего или незалогиненного игрока с pid " .. pid)
        return
    end
    
    if Players[pid].data.login == nil or Players[pid].data.login.name == nil then
        tes3mp.LogMessage(enumerations.log.WARN, "[AnomaliesChecker] Отсутствуют данные логина для игрока с pid " .. pid)
        return
    end
    
    local playerName = Players[pid].data.login.name
    local accountName = fileHelper.fixFilename(playerName)
    local ipAddress = tes3mp.GetIP(pid)
    
    -- Добавляем IP в банлист если его там нет
    if not tableHelper.containsValue(banList.ipAddresses, ipAddress) then
        table.insert(banList.ipAddresses, ipAddress)
        tes3mp.BanAddress(ipAddress)
        tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Забанен IP: " .. ipAddress .. " (игрок: " .. playerName .. ")")
    end
    
    -- Добавляем имя в банлист если его там нет
    if not tableHelper.containsValue(banList.playerNames, string.lower(accountName)) then
        table.insert(banList.playerNames, string.lower(accountName))
        tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Забанен игрок: " .. playerName .. " (аккаунт: " .. accountName .. ")")
    end
    
    -- Сохраняем банлист (используем глобальную функцию SaveBanList как в рабочем скрипте)
    SaveBanList()
    
    -- Безопасный кик игрока
    if anomaliesChecker.IsPlayerValid(pid) then
        Players[pid]:Kick()
        tes3mp.SendMessage(pid, config.banMessage .. "\n", true)
    else
        tes3mp.LogMessage(enumerations.log.WARN, "[AnomaliesChecker] Игрок с pid " .. pid .. " уже отключился до кика")
    end
end

-- Поиск игрока по имени
function anomaliesChecker.FindPlayerByName(playerName)
    local success, result = pcall(function()
        for pid, player in pairs(Players) do
            -- Безопасная проверка существования и логина игрока
            if player ~= nil and player:IsLoggedIn() and player.data.login and player.data.login.name == playerName then
                return pid
            end
        end
        return nil
    end)
    
    if not success then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка в FindPlayerByName: " .. tostring(result))
        return nil
    end
    
    return result
end

-- Поиск игрока по IP
function anomaliesChecker.FindPlayerByIP(ipAddress)
    local success, result = pcall(function()
        for pid, player in pairs(Players) do
            -- Безопасная проверка существования и логина игрока
            if player ~= nil and player:IsLoggedIn() then
                local playerIP = tes3mp.GetIP(pid)
                if playerIP == ipAddress then
                    return pid
                end
            end
        end
        return nil
    end)
    
    if not success then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка в FindPlayerByIP: " .. tostring(result))
        return nil
    end
    
    return result
end

-- Получить данные игрока по имени (аналогично logicHandler.GetPlayerByName)
function anomaliesChecker.GetPlayerDataByName(playerName)
    for pid, player in pairs(Players) do
        -- Безопасная проверка
        if player ~= nil and player.data.login and player.data.login.name == playerName then
            return player
        end
    end
    return nil
end

-- Безопасное получение IP адресов игрока
function anomaliesChecker.GetPlayerIPs(playerName)
    local ips = {}
    local playerData = anomaliesChecker.GetPlayerDataByName(playerName)
    if playerData and playerData.data.ipAddresses then
        for _, ip in ipairs(playerData.data.ipAddresses) do
            if ip and ip ~= "" then
                table.insert(ips, ip)
            end
        end
    end
    return ips
end

-- Основная функция проверки аномалий
function anomaliesChecker.CheckAnomalies()
    local success, result = pcall(function()
        local anomaliesData = anomaliesChecker.LoadAnomaliesData()
        
        if anomaliesData then
            tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Найден файл аномалий, начинаю обработку...")
            
            local bannedPlayers = 0
            local bannedIPs = 0
            
            -- Логируем что нашли в файле
            if anomaliesData.playerNames and #anomaliesData.playerNames > 0 then
                tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Найдены имена для бана: " .. table.concat(anomaliesData.playerNames, ", "))
            end
            
            if anomaliesData.ipAddresses and #anomaliesData.ipAddresses > 0 then
                tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Найдены IP для бана: " .. table.concat(anomaliesData.ipAddresses, ", "))
            end
            
            -- Баним игроков по именам
            if anomaliesData.playerNames and #anomaliesData.playerNames > 0 then
                for _, playerName in ipairs(anomaliesData.playerNames) do
                    local pid = anomaliesChecker.FindPlayerByName(playerName)
                    if pid then
                        anomaliesChecker.DeleteCharacter(pid)
                        bannedPlayers = bannedPlayers + 1
                    else
                        -- Если игрок не онлайн, добавляем в банлист
                        local accountName = fileHelper.fixFilename(playerName)
                        if not tableHelper.containsValue(banList.playerNames, string.lower(accountName)) then
                            table.insert(banList.playerNames, string.lower(accountName))
                            tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Забанен игрок (оффлайн): " .. playerName .. " (аккаунт: " .. accountName .. ")")
                            bannedPlayers = bannedPlayers + 1
                            
                            -- Баним все IP адреса, связанные с этим игроком
                            local playerIPs = anomaliesChecker.GetPlayerIPs(playerName)
                            for _, ipAddress in ipairs(playerIPs) do
                                if not tableHelper.containsValue(banList.ipAddresses, ipAddress) then
                                    table.insert(banList.ipAddresses, ipAddress)
                                    tes3mp.BanAddress(ipAddress)
                                    tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Забанен IP (оффлайн): " .. ipAddress .. " (игрок: " .. playerName .. ")")
                                    bannedIPs = bannedIPs + 1
                                end
                            end
                        end
                    end
                end
            end
            
            -- Баним по IP адресам
            if anomaliesData.ipAddresses and #anomaliesData.ipAddresses > 0 then
                for _, ipAddress in ipairs(anomaliesData.ipAddresses) do
                    local pid = anomaliesChecker.FindPlayerByIP(ipAddress)
                    if pid then
                        anomaliesChecker.DeleteCharacter(pid)
                        bannedIPs = bannedIPs + 1
                    else
                        -- Если IP не онлайн, добавляем в банлист
                        if not tableHelper.containsValue(banList.ipAddresses, ipAddress) then
                            table.insert(banList.ipAddresses, ipAddress)
                            tes3mp.BanAddress(ipAddress)
                            tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Забанен IP (оффлайн): " .. ipAddress)
                            bannedIPs = bannedIPs + 1
                        end
                    end
                end
            end
            
            -- Сохраняем банлист после всех изменений
            if bannedPlayers > 0 or bannedIPs > 0 then
                SaveBanList()
                tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Обработка завершена. Забанено игроков: " .. bannedPlayers .. ", IP-адресов: " .. bannedIPs)
            else
                tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Новых аномалий для бана не обнаружено")
            end
            
            -- Очищаем файл после обработки
            local clearSuccess = pcall(jsonInterface.save, config.anomaliesDataPath, {})
            if clearSuccess then
                tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Файл аномалий очищен")
            else
                tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Не удалось очистить файл аномалий")
            end
        end
    end)
    
    if not success then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Критическая ошибка в CheckAnomalies: " .. tostring(result))
    end
end

-- Функция для периодической проверки
function AnomaliesPeriodicCheck()
    local success, result = pcall(anomaliesChecker.CheckAnomalies)
    
    if not success then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка в таймере AnomaliesPeriodicCheck: " .. tostring(result))
    end
    
    -- Перезапускаем таймер для следующей проверки
    local timerSuccess, timerResult = pcall(function()
        local timer = tes3mp.CreateTimer("AnomaliesPeriodicCheck", time.seconds(config.checkInterval))
        tes3mp.StartTimer(timer)
    end)
    
    if not timerSuccess then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка перезапуска таймера: " .. tostring(timerResult))
    end
end

-- Функция для первоначальной проверки
function AnomaliesInitialCheck()
    tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Запуск первоначальной проверки аномалий")
    
    local success, result = pcall(anomaliesChecker.CheckAnomalies)
    
    if not success then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка в AnomaliesInitialCheck: " .. tostring(result))
    end
    
    -- Запускаем периодическую проверку
    local timerSuccess, timerResult = pcall(function()
        local timer = tes3mp.CreateTimer("AnomaliesPeriodicCheck", time.seconds(config.checkInterval))
        tes3mp.StartTimer(timer)
    end)
    
    if not timerSuccess then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка запуска периодического таймера: " .. tostring(timerResult))
    end
end

-- Инициализация при запуске сервера
function anomaliesChecker.OnServerPostInit()
    tes3mp.LogMessage(enumerations.log.INFO, "[AnomaliesChecker] Инициализация системы проверки аномалий")
    
    local success, result = pcall(function()
        -- Запускаем первую проверку через 10 секунд после старта сервера
        local initialTimer = tes3mp.CreateTimer("AnomaliesInitialCheck", time.seconds(10))
        tes3mp.StartTimer(initialTimer)
    end)
    
    if not success then
        tes3mp.LogMessage(enumerations.log.ERROR, "[AnomaliesChecker] Ошибка инициализации: " .. tostring(result))
    end
end

-- Регистрация обработчиков
customEventHooks.registerHandler("OnServerPostInit", anomaliesChecker.OnServerPostInit)

return anomaliesChecker