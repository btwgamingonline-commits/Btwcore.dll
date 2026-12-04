Menus["invite player"] = {
    text = color.Gold .. "Пригласить \n" .. color.LightGreen ..
    " игрока в группу ?\n" ..
        color.White .. "...",
    buttons = {						
        { caption = "Да",
            destinations = {menuHelper.destinations.setDefault(nil,
            { 
				menuHelper.effects.runGlobalFunction("TeamGroup", "ActiveMenu", 
					{menuHelper.variables.currentPlayerDataVariable("targetPid")}),
				menuHelper.effects.runGlobalFunction("TeamGroup", "showMainGUI",
						{menuHelper.variables.currentPid()})					
                })
            }
        },			
        { caption = "Нет", 
			destinations = {menuHelper.destinations.setDefault(nil,	
            { 
				menuHelper.effects.runGlobalFunction("TeamGroup", "showMainGUI", 
					{menuHelper.variables.currentPid()})	
				})
			}
		}
    }
}

Menus["reponse player"] = {
    text = color.Gold .. "Вы хотите присоединиться\n" .. color.LightGreen ..
    " к группе ?\n" ..
        color.White .. "...",
    buttons = {						
        { caption = "Да",
            destinations = {menuHelper.destinations.setDefault(nil,
            { 
				menuHelper.effects.runGlobalFunction("TeamGroup", "RegisterGroup", 
					{menuHelper.variables.currentPlayerDataVariable("targetPid"), menuHelper.variables.currentPid()})
                })
            }
        },			
        { caption = "Нет", destinations = nil }
    }
}
