# NPC-диалоги BTWQuest: подтверждённый путь для TES3MP 0.8.1

Проверено по исходникам веток `0.8.1` TES3MP/TES3MP и TES3MP/CoreScripts, 20.10.2026. Это проверка API и исходного кода, не испытание двумя клиентами.

## Рекомендованный механизм

Добавить в ESP новый **обычный Topic** с INFO для каждого разрешённого выдающего NPC (`ONAM` = настоящий refId NPC). При авторизации/готовности DLL один раз обучить игрока этой теме штатным PlayerTopic-пакетом. Игрок открывает обычный диалог с NPC и выбирает новую тему. TES3MP уже отправляет этот выбор серверу **до выполнения клиентского INFO**. Валидатор `OnObjectDialogueChoice` проверяет персонажа, NPC и расстояние, затем открывает имеющийся серверный GUI поручений с контекстом именно этого NPC. Возврат `makeEventStatus(false, false)` предотвращает штатное исполнение темы. Остальные темы остаются штатными.

Это не требует новых хуков, догадок о RVA, SCPT, скрытого Journal-запроса или непрерывного Input-polling. DLL остаётся обязательной для готовности профиля и локальных маркеров/надёжного транспорта. Пользовательское поручение запускается из нативного NPC-диалога; дальнейшие кнопки — штатные серверные ListBox/CustomMessageBox TES3MP, а не исполнение наград локальным INFO.

## Что действительно отправляет клиент

[apps/openmw/mwgui/dialogue.cpp](https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwgui/dialogue.cpp):

```cpp
void DialogueWindow::onSelectListItem(const std::string& topic, int id)
{
    sendDialogueChoicePacket(topic);
    return;
    // Оригинальный локальный обработчик ниже недостижим в TES3MP.
}

void DialogueWindow::sendDialogueChoicePacket(const std::string& topic)
{
    mwmp::ObjectList* objectList = mwmp::Main::get().getNetworking()->getObjectList();
    objectList->reset();
    objectList->packetOrigin = mwmp::CLIENT_GAMEPLAY;
    objectList->addObjectDialogueChoice(mPtr, topic);
    objectList->sendObjectDialogueChoice();
}
```

Тот же `sendDialogueChoicePacket` привязан к подсвеченным гиперссылкам темы, не только к списку справа.

[apps/openmw/mwmp/ObjectList.cpp](https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwmp/ObjectList.cpp): `getBaseObjectFromPtr` записывает `refId`, `refNum = ptr.getCellRef().getRefNum().mIndex`, `mpNum`. `addObjectDialogueChoice` назначает `DialogueChoiceType::TOPIC`, если выбор не является услугой торговца/убеждением и т.п.; сохраняет `topicId`.

**Переводы:** при включённом TranslationDataStorage строка пакета имеет вид `выбранная тема|английский идентификатор`. Для собственной темы нужен точный разрешённый список её написаний; допустимо отделить часть перед `|` и сравнить с точной известной темой. Не применять Unicode casefold к refId/cell и не доверять произвольному тексту справа как полномочию. Тему удобнее изначально записать в нижнем регистре; проверить отсутствие коллизии во всех пяти ESM.

## Точные Lua-поля и обработчики

[scripts/packetReader.lua](https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/packetReader.lua), `GetObjectPacketTables("ObjectDialogueChoice")`:

```lua
objects[uniqueIndex] = {
    refId = tes3mp.GetObjectRefId(packetIndex),
    uniqueIndex = tes3mp.GetObjectRefNum(packetIndex) .. "-" ..
                  tes3mp.GetObjectMpNum(packetIndex),
    dialogueChoiceType = tes3mp.GetObjectDialogueChoiceType(packetIndex),
    dialogueTopic = tes3mp.GetObjectDialogueChoiceTopic(packetIndex) -- только TOPIC
}
```

[scripts/enumerations.lua](https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/enumerations.lua): `enumerations.dialogueChoice.TOPIC == 0`.

[scripts/eventHandler.lua](https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/eventHandler.lua):

```lua
eventHandler.OnObjectDialogueChoice = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectDialogueChoice")
end
```

`OnGenericObjectEvent` проверяет logged-in, читает origin, требует LoadedCells для игровых пакетов, затем вызывает:

```lua
local eventStatus = customEventHooks.triggerValidators("On" .. packetType,
    {pid, cellDescription, objects, targetPlayers})
if eventStatus.validDefaultHandler then
    -- generic save/load (для DialogueChoice сами по себе ничего не сохраняют)
end
customEventHooks.triggerHandlers("On" .. packetType, eventStatus,
    {pid, cellDescription, objects, targetPlayers})
```

Стандартный handler зарегистрирован в `InitializeDefaultHandlers`:

```lua
customEventHooks.registerHandler("OnObjectDialogueChoice", function(eventStatus, pid, cellDescription, objects)
    if eventStatus.validDefaultHandler == false then return end
    tes3mp.CopyReceivedObjectListToStore()
    tes3mp.SendObjectDialogueChoice(false, false)
end)
```

Только после ответа `SendObjectDialogueChoice` клиент `ObjectList::makeDialogueChoices` находит точный экземпляр NPC, открывает/настраивает GM_Dialogue и вызывает `activateDialogueChoice`.

**Особенность customEventHooks 0.8.1:** [scripts/customEventHooks.lua](https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/customEventHooks.lua) `triggerValidators` и `triggerHandlers` обходят все callbacks через ipairs. Они **не прерывают обход по validCustomHandlers=false**. Стандартные handlers проверяют validDefaultHandler сами. Поэтому собственный GUI следует открывать один раз в валидаторе (после уважения предыдущего отказа), а не надеяться, что второй callback не выполнится. В обычных темах возвращать nil. Для зарезервированной темы при неверном NPC/расстоянии возвращать false, без GUI; не пропускать её на клиент как запасной вариант.

## Обучение теме без изменения скриптов NPC

[scripts/stateHelper.lua](https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/stateHelper.lua), `StateHelper:LoadTopics`:

```lua
tes3mp.ClearTopicChanges(pid)
tes3mp.AddTopic(pid, topicId)
tes3mp.SendTopicChanges(pid)
```

Для одной новой темы отправить только её; не очищать `p.data.topics`, так как ClearTopicChanges очищает лишь пакет изменений. При необходимости добавить точный topicId в персональный `p.data.topics` и сохранять существующим атомарным механизмом. Можно заново посылать собственную тему один раз на handshake/логин, не меняя аккаунт: topic add идемпотентен на стороне DialogueManager (`std::set`).

[apps/openmw/mwdialogue/dialoguemanagerimp.cpp](https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwdialogue/dialoguemanagerimp.cpp): `addTopic` складывает lowerCase(topic) в `mKnownTopics`; `getAvailableTopics` возвращает только пересечение известных игроку тем и `mActorKnownTopics` (доступных для текущего NPC). Поэтому широкое обучение всех игроков не добавляет тему посторонним NPC, если INFO строго ограничены ONAM.

## Формат новых DIAL/INFO

[components/esm/loaddial.hpp](https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/loaddial.hpp): `Topic=0`, `Journal=4`. У DIAL `NAME` = русская тема, `DATA` = один byte 0.

[components/esm/loadinfo.hpp](https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/loadinfo.hpp) и [loadinfo.cpp](https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/loadinfo.cpp): INFO содержит уникальные INAM/PNAM/NNAM, DATA размером **12 bytes**, ONAM actorID и NAME response. DATA: int unknown1, int disposition, signed byte rank, signed byte gender, signed byte PCrank, signed byte unknown2. Для безусловной темы конкретного NPC disposition=0, rank/gender/PCrank=-1, остальные 0. Не наследовать нулевые rank/gender defaults из journal INFO: они случайно вводят пол/фракционные ограничения.

[apps/openmw/mwdialogue/filter.cpp](https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwdialogue/filter.cpp): ONAM проверяется против refId актёра через ciEqual. ANAM — **префиксное сравнение имени ячейки**, не точный идентификатор, поэтому точную ячейку нужно контролировать Lua. Для актёров CREА topic без ONAM вообще не допускается. Для NPC достаточно ONAM, без CNAM/FNAM/DNAM, если фракционные ворота проверяются сервером.

Можно оставить в NAME одну короткую атмосферную реплику. Сервер подавляет выполнение этого INFO и показывает реальный текст в GUI. В офлайн-запуске ESP эта реплика остаётся безопасной: не изменяет журнал, предметы и награды. BNAM отсутствует; новых SCPT не требуется.

## Проверки на сервере

1. Проверить, что предыдущий валидатор не отказал; игрок всё ещё тот же объект Players[pid], logged-in, готовый DLL handshake нужного профиля; quota и владелец GUI принадлежат этому соединению.
2. Для зарезервированной темы принимать ровно одну запись TOPIC, без targetPlayers. Проверить строку по разрешённому списку.
3. Проверить точный cellDescription через текущий `tes3mp.GetCell(pid)`, индекс зарегистрированных givers и разрешённый refId; ASCII lower только там, где уже делает движок.
4. Использовать уникальный экземпляр giver из извлечённых CELL-данных/доверенного actor registry. Не принимать произвольный refId из пакета как доказательство существования. Проверить deletion/death/disabled tracking. Для движущихся NPC сравнивать с текущей серверной позицией актёра; статическая точка допустима только для оседлого NPC и должна быть явно ограничена.
5. Проверить расстояние XYZ по текущим `tes3mp.GetPosX/Y/Z(pid)`, конечность чисел и разумный радиус (обычно 384–512 units, допускает обычный активационный диапазон). `p.data.location` обновляется при смене cell и может быть устаревшей для позиции внутри ячейки.
6. Сохранить в GUI session giverKey, refId, uniqueIndex, cell, questId и stage/generation. Повторять основные проверки при Accept/Report/Choice, чтобы нельзя было открыть окно у NPC, уйти и получить награду из другой ячейки. Выбор не даёт клиенту возможности подменить reward/itemCount/stage.
7. `/btwquests` можно оставить для просмотра журнала, но Accept/Report требуют контекста NPC. Иначе прежний board-anywhere путь остаётся обходом нового поведения.

[scripts/packetReader.lua](https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/packetReader.lua) использует GetCell/GetPosX/Y/Z для PlayerCellChange; это реальные методы. [scripts/cell/base.lua](https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/cell/base.lua), `SaveActorPositions`, показывает актуальное API для позиций NPC:

```lua
tes3mp.ReadCellActorList(cellDescription)
for i = 0, tes3mp.GetActorListSize() - 1 do
    local index = tes3mp.GetActorRefNum(i) .. "-" .. tes3mp.GetActorMpNum(i)
    if tes3mp.DoesActorHavePosition(i) then
        -- GetActorPosX(i), GetActorPosY(i), GetActorPosZ(i)
    end
end
```

Не требуется полный SaveActorPositions/дисковая запись при открытии меню: можно только прочитать текущий actor list. В `cell.data.objectData[index]` CoreScripts хранит refId, location (после snapshot), deathState. `SaveActorDeath` записывает deathState и adds uniqueIndex в packets.death. Отдельно учитывать packets.delete и state. При спорных данных отказать, не возрождать сюжетного NPC автоматически. Сервер остаётся зависим от клиентского движения/actor authority TES3MP; этот механизм не превращает движок в полностью authoritative combat.

## Альтернатива: OnObjectActivate

`OnObjectActivate(eventStatus,pid,cellDescription,objects,targetPlayers)` имеет реальный `object.activatingPid`; для NPC-активатора, активированного другим актёром, вместо него activatingRefId/activatingUniqueIndex. Нужно требовать activatingPid==pid. Стандартный обработчик отражает `SendObjectActivate(false,false)` после проверки validDefaultHandler.

Этот вариант годится для собственных статических ACTI-выдавателей: ACTI не живой actor, поэтому его нельзя убить обычным combat, но модель должна действительно существовать и подходить ACTI, а server validator запрещать delete/state. Для существующих NPC перехват OnObjectActivate отнимает всю обычную беседу, если не делать промежуточный выбор и повторную безопасную активацию. Поэтому рекомендуем native topic, а не захват активации каждого NPC.

## Не использовать

* Не считать исходный FRMR из plugin автоматически сетевым refNum: проверить реальное преобразование master/override и `mIndex`; предпочтительнее trusted instance registry + проверенный world index. В данных пользователя один FRMR встречается в нескольких ячейках — ключ обязан включать cell.
* Не выдавать награду BNAM/SCPT на клиенте; не использовать скрытые журнальные записи как управляющий канал, когда уже есть штатный DialogueChoice.
* Не делать NPC «бессмертным» только огромным Health или Essential: это не исключает убийство. Пользователь допускает обычных NPC, поэтому можно выбрать существующих спокойных гильдейских/торговых выдающих персонажей и не менять их боевую логику.
* Не заявлять, что все новые истории исполняются целиком в стандартной правой колонке NPC-диалога, если кнопки относятся к серверному GUI. Точный результат: вход из нативной темы конкретного NPC, далее персональное проверяемое сервером окно беседы.

## Проверки для реализации

Проверить появление темы только у назначенных NPC; обычные barter/topics проходят; зарезервированная тема чужого NPC отвергается; GUI callback со старым stage/giver/player session игнорируется; уйти за радиус после открытия нельзя; двойное нажатие не дублирует награду; Unicode и переводная форма `topic|english` обрабатываются точно; мёртвый/удалённый giver недоступен; read-only чат не принимает поручение без разговора. Затем нужна ручная проверка одним и двумя Windows-клиентами с точной сборкой пользователя: отображение новой темы, наложение GUI поверх GM_Dialogue, штатный выход из окна, передача маркера и сохранение награды после reconnect.


## Дополнение: точная формула сетевого refNum (проверено по всей ветке 0.8.1)

### Путь чтения и отправки

1. `components/esm/cellref.cpp`, `ESM::RefNum::load`: для узкого FRMR читает все четыре байта непосредственно в `mIndex`. `RefNum` состоит из отдельных `unsigned int mIndex` и `int mContentFile` (`components/esm/cellref.hpp`).
2. **`components/esm/loadcell.cpp`**, `adjustRefNum`, вызываемый из `Cell::getNextRef` и `Cell::getNextMVRF`, выполняет следующую точную логику:

```cpp
unsigned int local = (refNum.mIndex & 0xff000000) >> 24;
if (local && local <= reader.getParentFileIndices().size())
{
    refNum.mIndex &= 0x00ffffff;
    refNum.mContentFile = reader.getParentFileIndices()[local-1];
}
else
{
    refNum.mContentFile = reader.getIndex();
    // mIndex НЕ изменяется в этой ветке.
}
```

3. `apps/openmw/mwworld/esmstore.cpp`, `ESMStore::load`, наполняет parentFileIndices индексами реальных загруженных master-файлов. Они попадают **только в mContentFile**; к `mIndex` индекс master не дописывается.
4. `apps/openmw/mwmp/ObjectList.cpp`, `getBaseObjectFromPtr`, отправляет **только** `ptr.getCellRef().getRefNum().mIndex` и `getMpNum()`, плюс refId и ячейку списка. `mContentFile` в этот идентификатор не включён.
5. `CoreScripts/scripts/packetReader.lua` формирует `uniqueIndex = refNum .. "-" .. mpNum`.

Поэтому обычный нативный NPC с `origin_index:347140` имеет **`uniqueIndex = "347140-0"`**. Формула `(origin_plugin_load_index << 24) | origin_index` здесь **неверна**. Для корректных FRMR достаточно нормализованного origin_index из world_index. Исключение: faulty FRMR с nonzero high8, выходящим за число masters — движок считает его добавлением и оставляет исходный 32-bit mIndex, тогда простой low24 уже недостаточен. Генератор должен отвергать такие записи для выдающих NPC либо хранить точный normalised runtime mIndex по логике выше.

Проверен полный набор исходников `apps/openmw`, `apps/openmw-mp`, `components/esm` ветки0.8.1: другого шага, который глобально дописывает mContentFile в mIndex или перенумеровывает нативные refs, не найдено. `MWWorld::CellRef::setRefNum` вызывается в `World::updatePtrsWithRefId` при замене динамической записи и **сохраняет прежний mIndex**, не создаёт новый идентификатор.

### Коллизии

* OpenMW сравнивает ESM::RefNum по **mIndex+mContentFile**. Два разных origin-plugin могут иметь одинаковый mIndex и оставаться различными локальными объектами.
* TES3MP `CellStore::searchExact(refNum,mpNum,refId,actorsOnly)` ищет **в указанной ячейке** по mIndex+mpNum и при непустом refId дополнительно сравнивает refId. Это частично различает такие объекты.
* CoreScripts `cell.data.objectData[uniqueIndex]` внутри одной ячейки ключуется только строкой refNum-mpNum. Поэтому коллизия разных plugin **в одной ячейке** может смешать серверное состояние даже при разных refId. Это ограничение upstream, а не проблема решаемая добавлением несуществующего high byte к серверному ключу.
* В текущем `source/content/world_index.json`: **18890** действующих actor placements; **55** повторяющихся mIndex между разными origin-plugin глобально, **0** повторов actor↔actor по паре (cell,mIndex). Конкретный пример: Morrowind.esm m'aiq **377932**, exterior9,21; TR_Mainland.esm guar также377932 в interior:kalishlapal. Эти записи нельзя объединять в глобальном словаре uniqueIndex.
* Проверка actor-only не исключает actor↔static коллизии: для полного preflight нужен весь эффективный индекс CELL refs, не только actors. Машинный отчёт actor-only сохранён в `research/NATIVE_REFNUM_COLLISIONS.json`.

Рекомендация для генератора NPC: хранить `cellKey + runtimeRefNum + mpNum + canonicalRefId`, проверять каталогом точный экземпляр, а trusted LoadedCells state по uniqueIndex использовать только при совпадающем refId. Если в одной ячейке два эффективных refs имеют одинаковый runtimeRefNum и mpNum0, такой giver не выбирать автоматически. Для fallback на другой NPC не выбирать заглушку с тем же index. Не считать JSON-ключ `plugin:index` непосредственным сетевым uniqueIndex.

### Issues-проверка

Поиск issues TES3MP/TES3MP по `refnum`, `collision` и TES3MP/CoreScripts по `uniqueIndex` не выявил отдельного подтверждённого issue, описывающего эту plugin-index коллизию. Историческое [issue16](https://github.com/TES3MP/TES3MP/issues/16) относится к RefNum у dedicated players и перемещению между ячейками; оно **не доказательство** наличия или исправления описанной коллизии. Вывод о риске выше основан на точных структурах и алгоритмах исходников, не на заголовках issue.

Исходники:

* https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/loadcell.cpp
* https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/cellref.cpp
* https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/cellref.hpp
* https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwworld/esmstore.cpp
* https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwworld/cellstore.cpp
* https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwworld/cellref.cpp
* https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwworld/worldimp.cpp
* https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwmp/ObjectList.cpp


### Дополнительная полная проверка коллизий с неактёрскими объектами

Затем выполнен отдельный проход **всех CELL/FRMR/MVRF пяти предоставленных ESM** с тем же разрешением master/override и удалений, что в adventure_index. Отобраны все эффективные refs, чей runtime mIndex встречается хотя бы у одного из18890 актёров; это28203 references и полностью покрывает actor↔actor, actor↔static, actor↔любой другой тип коллизии по (cell,mIndex). **Коллизий в одной ячейке с участием текущего actor placement:0**. Повторения55 индексов между разными ячейками остаются, поэтому scoped-key обязателен. Машинный результат и SHA исходных ESM: `research/NATIVE_REFNUM_FULL_COLLISIONS.json`. Это проверка предоставленного набора ресурсов; новые плагины требуют повторного preflight.
