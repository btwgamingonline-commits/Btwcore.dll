Menus["help player"] = {
    text = color.Orange .. "Помощь игроку:\n\n" ..

		color.Yellow .. "/menu" ..
        color.White .. " - открыть меню персонажа .\n" ..

		color.Yellow .. "/info <msg>" ..
        color.White .. " - Задать описание персонажа (максимум 1500 символов).\n\n" ..

        color.Yellow .. "/g" ..
        color.White .. " - переключиться на глобальный чат.\n" ..

        color.Yellow .. "/l" ..
        color.White .. " - переключиться на локальный чат.\n" ..

        color.Yellow .. "/p" ..
        color.White .. " - переключиться на командный чат.\n" ..

        color.Yellow .. "/m <pid>" ..
        color.White .. " - написать личное сообщение.\n" ..
	
        color.Yellow .. "/rp" ..
        color.White .. " - переключиться на РП-чат, используйте \"_\".\n" ..
	
        color.Yellow .. "/dh" ..
        color.White .. " - перемещение предметов внутри своего дома.\n" ..

        color.Yellow .. "/list" ..
        color.White .. " - список игроков на сервере.\n" ..
		
		color.Yellow .. "/war" ..
        color.White .. " - захват территории.\n\n",

  buttons = {
        { caption = "Помощь администратору",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(2)
            },
            destinations = {
                menuHelper.destinations.setDefault("Администратор, лист 1")
            }
        },
        { caption = "Помощь модератору",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(1)
            },
            destinations = {
                menuHelper.destinations.setDefault("Модератор, лист 1")
            }
        },
        { caption = "Выход", destinations = nil }
    }
}

if config.allowFixmeCommand == true then
    Menus["help player"].text = Menus["help player"].text .. "\n" .. color.Yellow .. "/fixme" ..
        color.White .. " - спасение для тех кто застрял (можно испольховать раз в " ..
        config.fixmeInterval .. " секунд).\n"
end

Menus["Модератор, лист 1"] = {
    text = color.Orange .. "Помощь модератору, лист 1:\n\n" ..

        color.Yellow .. "/kick <id>" ..
        color.White .. " - кикнуть игрока.\n\n" ..

        color.Yellow .. "/ban ip <ip>" ..
        color.White .. " - забанить игрока по IP.\n\n" ..

        color.Yellow .. "/ban name <name>" ..
        color.White .. " - забанить игрока по имени (бан по IP автоматический).\n\n" ..

        color.Yellow .. "/ban <id>" ..
        color.White .. " - забанить игрока по ID.\n\n" ..

        color.Yellow .. "/unban ip <ip>" ..
        color.White .. " - разбанить игрока по IP.\n\n" ..

        color.Yellow .. "/unban name <name>" ..
        color.White .. " - разбанить игрока по имени (разбан по IP автоматический).\n\n" ..

        color.Yellow .. "/banlist ips/names" ..
        color.White .. " - список забаненых IP-адресов или имен персонажей.\n\n" ..

        color.Yellow .. "/ipaddresses <name>" ..
        color.White .. " или " ..
        color.Yellow .. "/ips <name>" ..
        color.White .. " - список персонажей, связанных одним IP.\n\n" ..

        color.Yellow .. "/confiscate <id>" ..
        color.White .. " - окно для конфискации предметов у игрока.\n\n" ..

        color.Yellow .. "/setmonth <value>" ..
        color.White .. " - поменять месяц в мире.\n" ..

        color.Yellow .. "/sethour <value>" ..
        color.White .. " - поменять час в мире.\n" ..

        color.Yellow .. "/setday <value>" ..
        color.White .. " - поменять день в мире.\n\n",

    buttons = {
        { caption = "Модератор, лист 2",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(1)
            },
            destinations = {
                menuHelper.destinations.setDefault("Модератор, лист 2")
            }
        },
        { caption = "Помощь администратору",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(2)
            },
            destinations = {
                menuHelper.destinations.setDefault("Администратор, лист 2")
            }
        },
        { caption = "Помощь игроку",
            destinations = {
                menuHelper.destinations.setDefault("help player")
            }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["Модератор, лист 2"] = {
    text = color.Orange .. "Помощь модератору, лист 2:\n\n" ..

        color.Yellow .. "/resetkills" ..
        color.White .. " - Сброс счетчика убийств для NPC и существ.\n\n" ..

        color.Yellow .. "/teleport <id>" ..
        color.White .. " или " ..
        color.Yellow .. "/tp <id>" ..
        color.White .. " - телепортировать к себе игрока по ID.\n\n" ..

        color.Yellow .. "/teleport all" ..
        color.White .. " или " ..
        color.Yellow .. "/tp all" ..
        color.White .. " - телепортировать к себе всех игроков.\n\n" ..

        color.Yellow .. "/teleportto <id>" ..
        color.White .. " или " ..
        color.Yellow .. "/tpto <id>" ..
        color.White .. " - телепортироваться к игроку по ID.\n\n" ..

        color.Yellow .. "/cells" ..
        color.White .. " - список всех загруженных ячеек на сервере.\n\n" ..

        color.Yellow .. "/getpos <id>" ..
        color.White .. " - получить позицию игрока и ячейку.\n\n" ..

        color.Yellow .. "/setmomentum <id> <x> <y> <z>" ..
        color.White .. " - телепортировать игрока в координаты.\n\n" ..

        color.Yellow .. "/advancedexample" ..
        color.White .. " или " ..
        color.Yellow .. "/advex" ..
        color.White .. " - отобразить пример расширенного меню с помощью MenuHelper.",

    buttons = {
        { caption = "Модератор, лист 1",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(1)
            },
            destinations = {
                menuHelper.destinations.setDefault("Модератор, лист 1")
            }
        },
        { caption = "Помощь администратору",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(2)
            },
            destinations = {
                menuHelper.destinations.setDefault("Администратор, лист 2")
            }
        },
        { caption = "Помощь игроку",
            destinations = {
                menuHelper.destinations.setDefault("help player")
            }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["Администратор, лист 1"] = {
    text = color.Orange .. "Администратор, лист 1:\n\n" ..

        color.Yellow .. "/rpgmap" ..
        color.White .. " - управление фракционной картой.\n\n" ..

        color.Yellow .. "/runstartup" ..
        color.White .. " - запуск внутриигровых сценариев, которые установят правильные состояния для некоторых НПС и объектов, связанных с квестами.\n\n" ..

        color.Yellow .. "/load <scriptName>" ..
        color.White .. " - загрузить или перезагрузить LUA-скрипт на лету.\n\n" ..

        color.Yellow .. "/setai <uniqueIndex> activate/combat/follow <id>/<uniqueIndex>" ..
        color.White .. " - сделать НПС с определенным уникальным индексом целью игрока или другого уникального индекса.\n" ..

        color.Yellow .. "/setai <uniqueIndex> cancel" ..
        color.White .. " - отменить действие выше введеной командой.\n\n" ..

        color.Yellow .. "/setai <uniqueIndex> travel <x> <y> <z>" ..
        color.White .. " - телепортировать НПС в координаты.\n\n" ..

        color.Yellow .. "/setai <uniqueIndex> wander <distance> <duration> true/false" ..
        color.White .. " - указать НПС область для патрулирования на указанное расстояние, при этом повторение может быть истинным или ложным.\n\n" ..

        color.Yellow .. "/setrace <id> <race>" ..
        color.White .. " - изменить игроку рассу.\n" ..

        color.Yellow .. "/sethead <id> <body part id>" ..
        color.White .. " - изменить игроку лицо.\n" ..

        color.Yellow .. "/sethair <id> <body part id>" ..
        color.White .. " - изменить игроку прическу.\n\n" ..

        color.Yellow .. "/disguise <id> <refId>" ..
        color.White .. " - поменять игроку скин или удалить его, указав неверный refId.\n\n" ..

        color.Yellow .. "/usecreaturename <id> on/off" ..
        color.White .. " - измененить отображение имени персонажа при наведении курсора.\n\n" ..

        color.Yellow .. "/addmoderator <id>" ..
        color.White .. " - назначить игрока модератором.\n" ..

        color.Yellow .. "/removemoderator <id>" ..
        color.White .. " - снять с игрока права модератора.\n\n",

    buttons = {
        { caption = "Администратор, лист 2",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(2)
            },
            destinations = {
                menuHelper.destinations.setDefault("Администратор, лист 2")
            }
        },
        { caption = "Помощь в записи происхождения",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(2)
            },
            destinations = {
                menuHelper.destinations.setDefault("Помощь в записи происхождения")
            }
        },
        { caption = "Помощь модератору",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(1)
            },
            destinations = {
                menuHelper.destinations.setDefault("Модератор, лист 1")
            }
        },
        { caption = "Помощь игроку",
            destinations = {
                menuHelper.destinations.setDefault("help player")
            }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["Администратор, лист 2"] = {
    text = color.Orange .. "Администратор, лист 2:\n\n" ..

        color.Yellow .. "/setbedrest <id> on/off/default" ..
        color.White .. " - включить/выключить постельный режим для игрока.\n\n" ..

        color.Yellow .. "/setwildrest <id> on/off/default" ..
        color.White .. " - включить/выключить отдых игрока на дикой природе.\n\n" ..

        color.Yellow .. "/setwait <id> on/off/default" ..
        color.White .. " - включить/выключить ожидание игрока.\n" ..

        color.Yellow .. "/setscale <id> <value>" ..
        color.White .. " - изменить размер игрока.\n\n" ..

        color.Yellow .. "/setwerewolf <id> on/off" ..
        color.White .. " - состояние оборотня игрока.\n\n" ..

        color.Yellow .. "/storeconsole <id> <command>" ..
        color.White .. " - сохранить определенную консольную команду для игрока.\n\n" ..

        color.Yellow .. "/runconsole <id> (<count>) (<interval>)" ..
        color.White .. " - запустить игроку консольную команду с необязательными параметрами количества повторений и задержки.\n\n" ..

        color.Yellow .. "/placeat <id> <refId>" ..
        color.White .. " - поместить определенный неживой объект в локацию игрока.\n",

    buttons = {
        { caption = "Администратор, лист 1",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(2)
            },
            destinations = {
                menuHelper.destinations.setDefault("Администратор, лист 1")
            }
        },
        { caption = "Помощь в пользовательской записи",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(2)
            },
            destinations = {
                menuHelper.destinations.setDefault("Помощь в записи происхождения")
            }
        },
        { caption = "Помощь модератору",
            displayConditions = {
                menuHelper.conditions.requireStaffRank(1)
            },
            destinations = {
                menuHelper.destinations.setDefault("Модератор, лист 1")
            }
        },
        { caption = "Помощь игроку",
            destinations = {
                menuHelper.destinations.setDefault("help player")
            }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["Помощь в записи происхождения"] = {
    text = color.White .. "Чтобы создать запись, заполните ее значения с помощью этой команды:\n" ..
        color.Yellow .. "/storerecord <type> <setting> <value>\n\n" ..

        color.White .. "Чтобы просмотреть значения, которые вы ввели для определенного типа записи, используйте это:\n" ..
        color.Yellow .. "/storerecord <type> print\n\n" ..

        color.White .. "Чтобы очистить введенные вами значения, используйте это:\n" ..
        color.Yellow .. "/storerecord <type> clear\n\n" ..

        color.White .. "На данный момент вы можете использовать для " .. color.Yellow .. "<type>" ..
        color.White .. " следующие аргументы:\n" ..
        color.Yellow .. tableHelper.concatenateTableIndexes(config.validRecordSettings, ", ") .. "\n" ..

        color.White .. "Чтобы увидеть, что вы можете использовать в качестве аргумента для " .. color.Yellow .. "<setting>" .. color.White ..
            ", просто укажите недопустимую параметр и для этой записи будут отображены действительные значения типа.\nПосле того, как вы заполнили различные настройки, используйте эту команду для создания записи:\n" ..
        color.Yellow .. "/createrecord <type>\n\n" ..

        color.White .. "Ваша запись может быть:\n" ..
        color.Yellow .. "1) " .. color.White .. "Запись, созданная полностью с нуля, если для нее не задан baseId, либо не задан для нее идентификатор, либо задан неиспользуемый.\n" ..
        color.Yellow .. "2) " .. color.White .. "Запись, которая использует значения существующей записи в качестве начальных значений, не изменяя ничего в этой существующей записи, при установке для нее baseId и либо не устанавливая для нее идентификатор, либо устанавливая неиспользуемый.\n" ..
        color.Yellow .. "3) " .. color.White .. "Запись, созданная с нуля, которая заменяет существующую запись в игре, если не задан baseId и задан идентификатор, который уже используется в игре.\n" ..
        color.Yellow .. "4) " .. color.White .. "Запись, которая использует значения существующей записи в качестве начальных значений и заменяет существующую запись при установке для нее как baseId, так и идентификатора, который уже используется в игре, при этом baseId и id могут быть одинаковыми, если вы хотите заменить существующая запись с измененной версией самой себя.\n",

    buttons = {
        { caption = "Назад в Помощь администратору",
            displayConditions = { menuHelper.conditions.requireStaffRank(2) },
            destinations = { menuHelper.destinations.setDefault("Администратор, лист 1") }
        },
        { caption = "Примеры создания записей", -- Examples of record creation
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["Помощь в записи примера"] = {
    text = color.White .. "Выберите один из следующих примеров.",
    buttons = {
        { caption = "Создайте нового НПС полностью с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример нпс 1") }
        },
        { caption = "Создайте нового NPC, используя другого в качестве отправной точки",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример нпс 2") }
        },
        { caption = "Замените существующего NPC на созданного с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример нпс 3") }
        },
        { caption = "Заменить существующего NPC его модифицированной версией",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример нпс 4") }
        },
        { caption = "Заменить существующее существо другим существующим существом",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример существа 1") }
        },
        { caption = "Создайте новое заклинание полностью с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример зачарования 1") }
        },
        { caption = "Создайте новый предмет брони полностью с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример брони 1") }
        },
        { caption = "Создайте новую книгу полностью с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать книгу с примерами 1") }
        },
        { caption = "Создайте новый предмет одежды полностью с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример одежды 1") }
        },
        { caption = "Создайте новый элемент (разное) полностью с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример разное 1") }
        },
        { caption = "Создайте новое оружие полностью с нуля",
            destinations = { menuHelper.destinations.setDefault("помогите записать пример оружия 1") }
        },
        { caption = "Вернуться к введению в запись",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи происхождения") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример нпс 1"] = {
    text = color.White .. "Используйте следующие команды, чтобы создать собственную запись NPC полностью с нуля:\n\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc name <name>\n" ..
        color.Yellow .. "/storerecord npc gender male/female\n" ..
        color.Yellow .. "/storerecord npc race <race>\n" ..
        color.Yellow .. "/storerecord npc head <head>\n" ..
        color.Yellow .. "/storerecord npc hair <hair>\n" ..
        color.Yellow .. "/storerecord npc class <class>\n\n" ..
        color.Yellow .. "/storerecord npc level <level>\n\n" ..
        color.Yellow .. "/storerecord npc add item <itemId>\n\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord npc\n\n" ..
        color.White .. "Пример серии команд:\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc name Eldaen\n" ..
        color.Yellow .. "/storerecord npc gender male\n" ..
        color.Yellow .. "/storerecord npc race high elf\n" ..
        color.Yellow .. "/storerecord npc head b_n_high elf_m_head_05\n" ..
        color.Yellow .. "/storerecord npc hair b_n_high elf_m_hair_04\n" ..
        color.Yellow .. "/storerecord npc class battlemage\n" ..
        color.Yellow .. "/storerecord npc level 20\n" ..
        color.Yellow .. "/storerecord npc add item extravagant_shirt_01, 1\n\n" ..
        color.Yellow .. "/storerecord npc add item extravagant_pants_01, 1\n\n" ..
        color.Yellow .. "/storerecord npc add item extravagant_shoes_01, 1\n\n" ..
        color.Yellow .. "/createrecord npc",
    buttons = {
        { caption = "Вернуться на страницу примеров", -- Back to examples page
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример нпс 2"] = {
    text = color.White .. "Используйте следующие команды, чтобы начать создание пользовательской записи NPC на основе существующей:\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc baseId <baseId>\n" ..
        color.White .. "Затем укажите, чем вы хотите, чтобы этот NPC отличался от оригинала. Например, предположим, что вы хотите иметь Имперских Гвардейцев-женщин отдельно от Имперских Гвардейцев-мужчин. Вот серия команд для этого:\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc baseId imperial guard\n" ..
        color.Yellow .. "/storerecord npc gender female\n" ..
        color.Yellow .. "/storerecord npc head b_n_imperial_f_head_01\n" ..
        color.Yellow .. "/storerecord npc hair b_n_imperial_f_hair_03\n" ..
        color.Yellow .. "/createrecord npc",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример нпс 3"] = {
    text = color.White .. "Чтобы заменить существующую запись NPC на совершенно новую, получите идентификатор существующего NPC и вставьте его:\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc id <id>\n" ..
        color.White .. "Затем настройте данные вашего NPC, как обычно. Например, предположим, что вы хотите заменить Телери Хельви (из Сейда Нин) на аргонианина Им-Лита. Вот серия команд для этого:\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc id teleri helvi\n" ..
        color.Yellow .. "/storerecord npc name Im-Leet\n" ..
        color.Yellow .. "/storerecord npc gender male\n" ..
        color.Yellow .. "/storerecord npc race argonian\n" ..
        color.Yellow .. "/storerecord npc head b_n_argonian_m_head_03\n" ..
        color.Yellow .. "/storerecord npc hair b_n_argonian_m_hair05\n" ..
        color.Yellow .. "/storerecord npc class knight\n" ..
        color.Yellow .. "/storerecord npc add item glass_greaves, 1\n\n" ..
        color.Yellow .. "/createrecord npc",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример нпс 4"] = {
    text = color.White .. "Чтобы заменить существующую запись NPC на ее измененную версию, получите идентификатор существующего NPC и укажите его как id, так и baseId:\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc id <id>\n" ..
        color.Yellow .. "/storerecord npc baseId <id>\n" ..
        color.White .. "Затем настройте то, что должно отличаться от исходной записи. Например, предположим, что вы хотите превратить Фаргота в стражника, который преследует нарушителей закона, нося снаряжение, типичное для Имперской гвардии. Вот серия команд для этого:\n" ..
        color.Yellow .. "/storerecord npc clear\n" ..
        color.Yellow .. "/storerecord npc id fargoth\n" ..
        color.Yellow .. "/storerecord npc baseId fargoth\n" ..
        color.Yellow .. "/storerecord npc class guard\n" ..
        color.Yellow .. "/storerecord npc inventoryBaseId imperial guard\n" ..
        color.Yellow .. "/createrecord npc",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример существа 1"] = {
    text = color.White .. "Чтобы заменить существующую запись существа другим существующим существом, установите идентификатор существа, которое вы хотите заменить:\n" ..
        color.Yellow .. "/storerecord creature clear\n" ..
        color.Yellow .. "/storerecord creature id <id>\n" ..
        color.White .. "Затем используйте идентификатор существа, которым вы хотите его заменить, в качестве baseId:\n" ..
        color.Yellow .. "/storerecord creature baseId <baseId>\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord creature\n\n" ..
        color.White .. "Например, предположим, что вы хотите заменить Торговца Грязевым Крабом на обычного Грязевого Краба, чтобы сбить с толку игроков. Вы можете сделать это, используя следующую серию команд:\n" ..
        color.Yellow .. "/storerecord creature clear\n" ..
        color.Yellow .. "/storerecord creature id mudcrab_unique\n" ..
        color.Yellow .. "/storerecord creature baseId mudcrab\n" ..
        color.Yellow .. "/createrecord creature",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример зачарования 1"] = {
    text = color.White .. "Используйте следующие команды, чтобы создать собственную запись зачарования полностью с нуля:\n" ..
        color.Yellow .. "/storerecord enchantment clear\n" ..
        color.Yellow .. "/storerecord enchantment subtype <subtype>\n" ..
        color.Yellow .. "/storerecord enchantment cost <cost>\n" ..
        color.Yellow .. "/storerecord enchantment charge <charge>\n" ..
        color.Yellow .. "/storerecord enchantment add effect <id>, <rangeType>, <duration>, <area>, <magnitudeMin>, " ..
            "<magnitudeMax>, <attribute>, <skill>\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord enchantment\n\n" ..
        color.White .. "Пример серии команд:\n" ..
        color.Yellow .. "/storerecord enchantment clear\n" ..
        color.Yellow .. "/storerecord enchantment subtype 1\n" ..
        color.Yellow .. "/storerecord enchantment cost 30\n" ..
        color.Yellow .. "/storerecord enchantment charge 400\n" ..
        color.Yellow .. "/storerecord enchantment add effect 14, 2, 5, 5, 20, 50, -1, -1\n" ..
        color.Yellow .. "/createrecord enchantment",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример брони 1"] = {
    text = color.White .. "Используйте следующие команды, чтобы создать запись пользовательской брони полностью с нуля:\n" ..
        color.Yellow .. "/storerecord armor clear\n" ..
        color.Yellow .. "/storerecord armor name <name>\n" ..
        color.Yellow .. "/storerecord armor model <model>\n" ..
        color.Yellow .. "/storerecord armor icon <icon>\n" ..
        color.Yellow .. "/storerecord armor subtype <subtype>\n" ..
        color.Yellow .. "/storerecord armor add part <partType>, <malePart>, <femalePart>\n" ..
        color.Yellow .. "/storerecord armor weight <weight>\n" ..
        color.Yellow .. "/storerecord armor value <value>\n" ..
        color.Yellow .. "/storerecord armor health <health>\n" ..
        color.Yellow .. "/storerecord armor armorRating <armorRating>\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord armor\n\n" ..
        color.White .. "Пример серии команд:\n" ..
        color.Yellow .. "/storerecord armor clear\n" ..
        color.Yellow .. "/storerecord armor name Khajiit Mask\n" ..
        color.Yellow .. "/storerecord armor model b\\B_V_Khajiit_M_Head_01.nif\n" ..
        color.Yellow .. "/storerecord armor icon a\\Tx_dustAdept_helm.tga\n" ..
        color.Yellow .. "/storerecord armor subtype 0\n" ..
        color.Yellow .. "/storerecord armor add part 0, b_v_khajiit_m_head_01, b_v_khajiit_f_head_01\n" ..
        color.Yellow .. "/storerecord armor add part 1, b_n_khajiit_m_hair01, b_n_khajiit_f_hair01\n" ..
        color.Yellow .. "/storerecord armor weight 3\n" ..
        color.Yellow .. "/storerecord armor value 5\n" ..
        color.Yellow .. "/storerecord armor health 20\n" ..
        color.Yellow .. "/storerecord armor armorRating 3\n" ..
        color.Yellow .. "/createrecord armor",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать книгу с примерами 1"] = {
    text = color.White .. "Используйте следующие команды, чтобы создать пользовательскую запись книги полностью с нуля:\n" ..
        color.Yellow .. "/storerecord book clear\n" ..
        color.Yellow .. "/storerecord book name <name>\n" ..
        color.Yellow .. "/storerecord book model <model>\n" ..
        color.Yellow .. "/storerecord book icon <icon>\n" ..
        color.Yellow .. "/storerecord book text <text>\n" ..
        color.Yellow .. "/storerecord book scrollState true/false\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord book\n\n" ..
        color.White .. "Пример серии команд:\n" ..
        color.Yellow .. "/storerecord book clear\n" ..
        color.Yellow .. "/storerecord book name Tattered note\n" ..
        color.Yellow .. "/storerecord book model m\\Text_Note_02.nif\n" ..
        color.Yellow .. "/storerecord book icon m\\Tx_note_02.tga\n" ..
        color.Yellow .. "/storerecord book text Someone has stolen all my pillows.<p>Life has no meaning now.<p>\n" ..
        color.Yellow .. "/storerecord book scrollState true\n" ..
        color.Yellow .. "/createrecord book\n" ..
        color.White .. "Существует ограничение на объем текста, который вы можете ввести в окно чата, поэтому — для более длинного текста — вам придется редактировать текст записи вручную в data/recordstore/book.json.",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример одежды 1"] = {
    text = color.White .. "Используйте следующие команды, чтобы создать собственную запись одежды полностью с нуля:\n" ..
        color.Yellow .. "/storerecord clothing clear\n" ..
        color.Yellow .. "/storerecord clothing name <name>\n" ..
        color.Yellow .. "/storerecord clothing model <model>\n" ..
        color.Yellow .. "/storerecord clothing icon <icon>\n" ..
        color.Yellow .. "/storerecord clothing subtype <subtype>\n" ..
        color.Yellow .. "/storerecord clothing add part <partType>, <malePart>, <femalePart>\n" ..
        color.Yellow .. "/storerecord clothing weight <weight>\n" ..
        color.Yellow .. "/storerecord clothing value <value>\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord clothing\n\n" ..
        color.White .. "Пример серии команд:\n" ..
        color.Yellow .. "/storerecord clothing clear\n" ..
        color.Yellow .. "/storerecord clothing name Robe of Blinding Speed\n" ..
        color.Yellow .. "/storerecord clothing model c\\C_M_Robe_common_03b_GND.NIF\n" ..
        color.Yellow .. "/storerecord clothing icon c\\tx_Robe_com03b.tga\n" ..
        color.Yellow .. "/storerecord clothing subtype 4\n" ..
        color.Yellow .. "/storerecord clothing add part 3, c_m_robe_common_03b\n" ..
        color.Yellow .. "/storerecord clothing weight 3\n" ..
        color.Yellow .. "/storerecord clothing value 500\n" ..
        color.Yellow .. "/storerecord clothing enchantmentId blinding speed\n" ..
        color.Yellow .. "/createrecord clothing",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример разное 1"] = {
    text = color.White .. "Используйте следующие команды, чтобы создать пользовательскую запись (разное) полностью с нуля:\n" ..
        color.Yellow .. "/storerecord miscellaneous clear\n" ..
        color.Yellow .. "/storerecord miscellaneous name <name>\n" ..
        color.Yellow .. "/storerecord miscellaneous model <model>\n" ..
        color.Yellow .. "/storerecord miscellaneous icon <icon>\n" ..
        color.Yellow .. "/storerecord miscellaneous weight <weight>\n" ..
        color.Yellow .. "/storerecord miscellaneous value <value>\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord miscellaneous\n\n" ..
        color.White .. "Пример серии команд:\n" ..
        color.Yellow .. "/storerecord miscellaneous clear\n" ..
        color.Yellow .. "/storerecord miscellaneous name Placeable Crate\n" ..
        color.Yellow .. "/storerecord miscellaneous model o\\Contain_crate_01.NIF\n" ..
        color.Yellow .. "/storerecord miscellaneous icon m\\misc_dwrv_gear00.tga\n" ..
        color.Yellow .. "/storerecord miscellaneous weight 20\n" ..
        color.Yellow .. "/storerecord miscellaneous value 10\n" ..
        color.Yellow .. "/createrecord miscellaneous",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}

Menus["помогите записать пример оружия 1"] = {
    text = color.White .. "Используйте команды для создания оружия:\n" ..
        color.Yellow .. "/storerecord weapon clear\n" ..
        color.Yellow .. "/storerecord weapon name <name>\n" ..
        color.Yellow .. "/storerecord weapon model <model>\n" ..
        color.Yellow .. "/storerecord weapon icon <icon>\n" ..
        color.Yellow .. "/storerecord weapon subtype <subtype>\n" ..
        color.Yellow .. "/storerecord weapon weight <weight>\n" ..
        color.Yellow .. "/storerecord weapon value <value>\n" ..
        color.Yellow .. "/storerecord weapon health <health>\n" ..
        color.Yellow .. "/storerecord weapon speed <speed>\n" ..
        color.Yellow .. "/storerecord weapon reach <reach>\n" ..
        color.Yellow .. "/storerecord weapon damageChop <min> <max>\n" ..
        color.Yellow .. "/storerecord weapon damageSlash <min> <max>\n" ..
        color.Yellow .. "/storerecord weapon damageThrust <min> <max>\n" ..
        color.Yellow .. "/storerecord weapon enchantmentId <enchantmentId>\n" ..
        color.White .. "Когда вы закончите, введите:\n" ..
        color.Yellow .. "/createrecord weapon\n\n" ..
        color.White .. "Пример серии команд:\n" ..
        color.Yellow .. "/storerecord weapon clear\n" ..
        color.Yellow .. "/storerecord weapon name Combat Pillow\n" ..
        color.Yellow .. "/storerecord weapon model m\\Misc_Com_Pillow_01.nif\n" ..
        color.Yellow .. "/storerecord weapon icon m\\Misc_Com_Pillow_01.tga\n" ..
        color.Yellow .. "/storerecord weapon weight 1\n" ..
        color.Yellow .. "/storerecord weapon value 1\n" ..
        color.Yellow .. "/storerecord weapon health 10\n" ..
        color.Yellow .. "/storerecord weapon speed 1.1\n" ..
        color.Yellow .. "/storerecord weapon reach 1.1\n" ..
        color.Yellow .. "/storerecord weapon damageChop 0 2\n" ..
        color.White .. "Наконец, чтобы ваша подушка была двуручным тупым оружием, используйте следующие строки:\n" ..
        color.Yellow .. "/storerecord weapon subtype 5\n" ..
        color.Yellow .. "/storerecord weapon damageSlash 0 2\n" ..
        color.Yellow .. "/storerecord weapon damageThrust 0 1\n" ..
        color.White .. "Или, если вы предпочитаете превратить его в метательное оружие, используйте это:\n" ..
        color.Yellow .. "/storerecord weapon subtype 11\n" ..
        color.White .. "Затем, как всегда, используйте:\n" ..
        color.Yellow .. "/createrecord weapon",
    buttons = {
        { caption = "Вернуться на страницу примеров",
            destinations = { menuHelper.destinations.setDefault("Помощь в записи примера") }
        },
        { caption = "Выход", destinations = nil }
    }
}
