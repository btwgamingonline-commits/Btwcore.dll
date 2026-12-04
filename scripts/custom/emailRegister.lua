--[[Script "EmailRegister" by GoogleRa]]

-- Таблицы:
local passwordAttempts = {} -- Количество попыток
local passwordAccept = {} -- Сам пароль
local tempEmails = {} -- Почта для сравнения
local customGg = {} -- Окна
local trad = {} -- Формат текста

-- Разрешенные доменные имена:
local allowedDomains = {
	"gmail.com", "yahoo.com", "hotmail.com", "outlook.com",
	"hotmail.com", "icloud.com", "mail.ru", "yandex.ru",
	"bk.ru", "inbox.ru", "list.ru", "protonmail.com",
	"zoho.com", "aol.com", "live.com", "me.com"
}

-- Идентификаторы окон:
customGg.Input = 20081990
customGg.Confirm = 20081991
customGg.Password = 20081992

-- Сообщения:
trad.Main = color.Vanilla .. "Для завершения регистрации на нашем сервере" .. color.Warning .. " BetweenTheWorlds" .. color.Vanilla .. " вам необходимо указать почтовый ящик."
trad.MainButton = "Начать регистрацию"
trad.InputMessage = color.Vanilla .. "Введите почтовый ящик:"
trad.InputPs = color.Vanilla .. "Например:" .. color.Warning .. " example@mail.com\n" .. color.Vanilla .. "На него придет сообщение с паролем.\n" .. color.Vanilla .. "Сообщение может попасть в \"" .. color.Warning .. "спам" .. color.Vanilla .. "\"."
trad.ConfirmMessage = color.Vanilla .. "ПОВТОРНО введите почтовый ящик:"
trad.Password = color.Vanilla .. "Введите пароль:"
trad.PasswordPs = color.Vanilla .. "Запросите пароль у" .. color.SkyBlue .. " Администратора/модератора." --- "Пароль был отправлен вам на вашу почту."

local function OnWorldWeather(eventStatus, pid)
    local playerEmails = jsonInterface.load("custom/email/playerEmails.json") or {}
    local playerName = Players[pid].accountName
    local alreadyRegistered = false
    for email, characters in pairs(playerEmails) do
        if tableHelper.containsValue(characters, playerName) then
            alreadyRegistered = true
            break
        end
    end
    if not alreadyRegistered then
        tes3mp.InputDialog(pid, customGg.Input, trad.InputMessage, trad.InputPs)
    end
end

local function OnGUIAction(eventStatus, pid, idGui, data)
    if idGui == customGg.Input then
        local email = string.lower(tostring(data))
        if string.match(email, "^[%w%.%+%-]+@[%w%.%-]+%.[%a]+$") then
			local _, domain = string.match(email, "(.+)@(.+)")
            local domainAllowed = false
            for _, allowedDomain in ipairs(allowedDomains) do
                if domain == allowedDomain then
                    domainAllowed = true
                    break
                end
            end
            if not domainAllowed then
                tes3mp.SendMessage(pid, color.Red .. "Данный почтовый домен не разрешен!\n", false)
                tes3mp.InputDialog(pid, customGg.Input, trad.InputMessage, trad.InputPs)
                return
            end
            local playerEmails = jsonInterface.load("custom/email/playerEmails.json") or {}
            if playerEmails[email] and #playerEmails[email] >= 3 then
                tes3mp.SendMessage(pid, color.Red .. "На этот email уже зарегистрировано максимальное количество персонажей (3).\n", false)
                tes3mp.InputDialog(pid, customGg.Input, trad.InputMessage, trad.InputPs)
            else
                tempEmails[pid] = email
                tes3mp.InputDialog(pid, customGg.Confirm, trad.ConfirmMessage, color.Vanilla .. "Ваша почта: " .. color.Warning .. email)
            end
        else
            tes3mp.SendMessage(pid, color.Red .. "Некорректный email! Попробуйте ещё раз.\n", false)
            tes3mp.InputDialog(pid, customGg.Input, trad.InputMessage, trad.InputPs)
        end
    elseif idGui == customGg.Confirm then
        local confirmedEmail = string.lower(tostring(data))
        local originalEmail = tempEmails[pid]
        if originalEmail and confirmedEmail == originalEmail then
		 -- tes3mp.SendMessage(pid, color.Green .. "На ваш email: \"" .. confirmedEmail .. "\" отправлено письмо с паролем!\n", false)
            tes3mp.SendMessage(pid, color.Green .. "Данные введены: \"" .. confirmedEmail .. "\" получите готовый пароль у Администратора/модератора BTW!\n", false)
            local verificationCode = tostring(math.random(100000, 999999))
            local emailData = jsonInterface.load("custom/email/emailVerification.json") or {}
            emailData[confirmedEmail] = verificationCode
            jsonInterface.save("custom/email/emailVerification.json", emailData)
            passwordAccept[pid] = verificationCode
            tes3mp.InputDialog(pid, customGg.Password, trad.Password, trad.PasswordPs)
        else
            tes3mp.SendMessage(pid, color.Red .. "Email'ы не совпадают! Попробуйте ещё раз.\n", false)
            tes3mp.InputDialog(pid, customGg.Input, trad.InputMessage, trad.InputPs)
            tempEmails[pid] = nil
        end
    elseif idGui == customGg.Password then
        local enteredCode = tostring(data)
        passwordAttempts[pid] = passwordAttempts[pid] or 5
        if passwordAccept[pid] and passwordAccept[pid] == enteredCode then
            local playerName = Players[pid].accountName
            local playerEmails = jsonInterface.load("custom/email/playerEmails.json") or {}
            if not playerEmails[tempEmails[pid]] then
                playerEmails[tempEmails[pid]] = {}
            end
            table.insert(playerEmails[tempEmails[pid]], playerName)
            jsonInterface.save("custom/email/playerEmails.json", playerEmails)
            tes3mp.SendMessage(pid, color.Green .. "Пароль верный! Регистрация завершена.\n", false)
            passwordAttempts[pid] = nil
            passwordAccept[pid] = nil
            tempEmails[pid] = nil
        else
            passwordAttempts[pid] = passwordAttempts[pid] - 1
            if passwordAttempts[pid] > 0 then
                tes3mp.SendMessage(pid, color.Red .. "Неверный пароль! Осталось попыток: " .. passwordAttempts[pid] .. "\n", false)
                tes3mp.InputDialog(pid, customGg.Password, trad.Password, trad.PasswordPs)
            else
                tes3mp.SendMessage(pid, color.Red .. "Превышено количество попыток. Начните заново.\n", false)
                passwordAttempts[pid] = nil
                passwordAccept[pid] = nil
                tempEmails[pid] = nil
                tes3mp.InputDialog(pid, customGg.Input, trad.InputMessage, trad.InputPs)
            end
        end
    end
end

customEventHooks.registerHandler("OnWorldWeather", OnWorldWeather)
customEventHooks.registerHandler("OnGUIAction", OnGUIAction)
