require("config")
fileHelper = require("fileHelper")
tableHelper = require("tableHelper")
local BasePlayer = require("player.base")

local Player = class("Player", BasePlayer)

function Player:__init(pid, playerName)
    BasePlayer.__init(self, pid, playerName)

    -- Ensure filename is valid
    self.accountName = fileHelper.fixFilename(playerName)

    self.accountFile = tes3mp.GetCaseInsensitiveFilename(config.dataPath .. "/player/", self.accountName .. ".json")

    if self.accountFile == "invalid" then
        self.hasAccount = false
        self.accountFile = self.accountName .. ".json"
    else
        self.hasAccount = true
    end
end

function Player:CreateAccount()
    self.hasAccount = jsonInterface.save("player/" .. self.accountFile, self.data)

    if self.hasAccount then
        tes3mp.LogMessage(enumerations.log.INFO, "Successfully created JSON file for player " .. self.accountName)
    else
        local message = "Failed to create JSON file for " .. self.accountName
        tes3mp.SendMessage(self.pid, message, true)
        tes3mp.Kick(self.pid)
    end
end

function Player:SaveToDrive()
    if self.hasAccount then
        tes3mp.LogMessage(enumerations.log.INFO, "Saving player " .. logicHandler.GetChatName(self.pid))
        jsonInterface.save("player/" .. self.accountFile, self.data, config.playerKeyOrder)
    end
end

function Player:QuicksaveToDrive()
    if self.hasAccount then
        jsonInterface.quicksave("player/" .. self.accountFile, self.data)
    end
end

function Player:LoadFromDrive()
    local ok,document=pcall(jsonInterface.load,"player/"..self.accountFile)
    if not ok or type(document)~="table" or type(document.login)~="table" then
        self._btwLoadFailed230=true
        tes3mp.LogMessage(enumerations.log.ERROR,"Account document could not be read; login rejected")
        return false
    end
    local previous=self.data
    self.data=document
    local migrated=pcall(function()
        tableHelper.fixNumericalKeys(self.data)
        if self.data.login.password~=nil and self.data.login.passwordHash==nil then self:ConvertPlaintextPassword() end
    end)
    if not migrated then
        self.data=previous;self._btwLoadFailed230=true;return false
    end
    self._btwLoadFailed230=nil
    return true
end

-- Deprecated functions with confusing names, kept around for backwards compatibility
function Player:Save()
    self:SaveToDrive()
end

function Player:Load()
    return self:LoadFromDrive()
end

return Player
