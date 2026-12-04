# План нативного порта Brutal Morrowind → BTW / Spellforge

Дата анализа: 04.12.2026. Состояние исходников: BTWCore 225 плюс исправления 226.

## Зафиксированные источники

| Дерево | Версия / коммит | Что используется |
|---|---|---|
| [OpenMW](https://github.com/OpenMW/openmw/tree/6faeafe1b60997cb2234b1a0d682f4cd451c77c4) | `openmw-52-rc2`, `6faeafe1b60997cb2234b1a0d682f4cd451c77c4` | Актуальные на дату анализа структуры боевой логики, анимаций, Lua API и физики |
| [Brutal Morrowind](https://github.com/incident201/brutal-morrowind/tree/5fd92e77ad5b3be084ea74467b6184e104c01821) | 0.4.2, форк OpenMW 0.51; `5fd92e77ad5b3be084ea74467b6184e104c01821` | Реальные классы парирования, контратак, клинча, добивания и ragdoll |
| [BTWCore 225](https://github.com/btwgamingonline-commits/Btwcore.dll/tree/b96598986a53968f26c35823130d364ac1b46dba) | ClassicGrid, TES3MP 0.8.1 / OpenMW 0.47, 3.6.105 | Базовая DLL, сервер и зафиксированные фрагменты старого движка |

OpenMW 0.52 здесь — конкретный RC2, а не утверждение о совместимости бинарников. Сопоставлены исходники функций, а не предположительные RVA. В штатном дереве 0.52 RC2 нет классов Brutal `Ragdoll`, `SwordClinch` и отдельной реализации оружейного парирования/спринта/добивания. Это расширения форка, а не скрытые опции 0.52.

В текущем Core есть `source/brutalcombat/BTWBrutalCombat.{h,c}` и `source/skills/combat_brutal_runtime225.h`. Они управляют расходом выносливости в бою, модификацией слабого/заряженного удара и компенсацией ресурса при своевременном блоке щитом. Режим 225 существовал, но сервер по умолчанию не выдавал разрешение (`brutalCombat225=false`). В исходниках 226 включён проверенный режим 225+ и добавлена публикация разрешения после успешной проверки сессии. Это не означает, что перечисленные ниже новые механики уже портированы.

## Точки интеграции

Пути в колонке OpenMW относятся к `apps/openmw/`, пути к скриптам — к корню соответствующего движка. Ссылки закреплены за коммитами.

| Механика | Доступная основа в OpenMW 0.52 RC2 | Реализация в Brutal 0.4.2 | Изменение, необходимое для BTW |
|---|---|---|---|
| Контакт оружия и парирование | [mwmechanics/combat.cpp](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/apps/openmw/mwmechanics/combat.cpp): `getHitContact`, `blockMeleeAttack`, `applyFatigueLoss`. [character.cpp](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/apps/openmw/mwmechanics/character.cpp): `prepareHit`, `handleTextKey`, `isReadyToBlock`, `updateWeaponState`. | [combat.cpp](https://github.com/incident201/brutal-morrowind/blob/5fd92e77ad5b3be084ea74467b6184e104c01821/apps/openmw/mwmechanics/combat.cpp): `parryMeleeAttack` и расширенный `blockMeleeAttack`; состояние защиты в CreatureStats/CharacterController. | Ввести отдельное состояние блока оружием, не подменять оружие щитом. Один итог контакта для локального расчёта, анимации, сетевого сообщения и Spellforge; отличать физическое попадание, блок и магическое воздействие. |
| Контратаки NPC | [aicombat.cpp](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/apps/openmw/mwmechanics/aicombat.cpp): `AiCombat::execute/attack`, `AiCombatStorage::startAttackIfReady/updateAttack`. `CharacterController::readyToPrepareAttack/readyToStartAttack`. | [aicombat.cpp](https://github.com/incident201/brutal-morrowind/blob/5fd92e77ad5b3be084ea74467b6184e104c01821/apps/openmw/mwmechanics/aicombat.cpp): состояния `mDmCounter`, реакция и готовность к ответному действию. | Действия решает авторитетный симулятор конкретного NPC, а не каждый клиент. Обновлять только участвующих в бою NPC, а не все объекты ячейки. |
| Спринт | `mwmechanics/actors.cpp`: обработка actor controls, `CreatureStats::Flag_Run`, `Movement::mSpeedFactor`; `mwclass/npc.cpp::getRunSpeed/getMaxSpeed`; `CharacterController::update/refreshMovementAnims`. [files/data/scripts/omw/input/playercontrols.lua](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/files/data/scripts/omw/input/playercontrols.lua) связывает действия с контроллером. | `character.cpp`: `mBrutalSprinting`, замена прямого бега на группу `brutal_sprint*`, кинетическое движение и расход ресурса. | Новое состояние движения с собственным расходом ресурса, отменой при блоке/касте/падении/перегрузе; легальная скорость согласована с текущими проверками перемещения, без отключения античита. |
| Падения и физические реакции | `mwphysics/actor.hpp`: инерция, позиция, опора; `mwphysics/movementsolver.cpp::move/traceDown`; `mwphysics/mtphysics.cpp::PhysicsTaskScheduler`; `CreatureStats::addToFallHeight/land`; `CharacterController::update` обрабатывает приземление и нокдаун. | `CharacterController::collapseIntoRagdoll`, расширенная реакция на столкновения; новая физическая подсистема. | Сначала корректная штатная модель падения и подъёма; затем переход к физической позе. Урон/падение учитывается один раз, независимо от количества наблюдателей. |
| Ragdoll | [physicssystem.cpp](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/apps/openmw/mwphysics/physicssystem.cpp): `PhysicsSystem::addActor/prepareSimulation/stepSimulation/moveActors`. Конструктор создаёт `btCollisionWorld`, штатный шаг 1/60 с. `mwrender/animation.cpp::getNodeWorldTransform`. | [mwphysics/ragdoll.cpp](https://github.com/incident201/brutal-morrowind/blob/5fd92e77ad5b3be084ea74467b6184e104c01821/apps/openmw/mwphysics/ragdoll.cpp), `ragdoll.hpp` (в т.ч. 11 основных костей NPC), `PhysicsSystem::createNpcRagdoll/stopNpcRagdoll/sampleNpcRagdollAnimation/moveNpcRagdolls`. | Нужны тела Bullet, ограничения суставов, владение физическим миром и синхронное освобождение ресурсов. Начать с визуальной физики погибших NPC; авторитетную физику живых акторов добавлять отдельно. Простое вращение NIF не заменяет ragdoll. |
| Клинч | `mwmechanics/actors.cpp::update`, `CharacterController`, `mwrender/animation.cpp::getNodeWorldTransform`; штатного двухакторного клинча нет. | [swordclinch.cpp](https://github.com/incident201/brutal-morrowind/blob/5fd92e77ad5b3be084ea74467b6184e104c01821/apps/openmw/mwmechanics/swordclinch.cpp): `requestSwordClinch/validSwordClinch/swordClinchInput/updateSwordClinch/resolveSwordClinch/finishSwordClinch/cancelSwordClinch`. [clinchpose.cpp](https://github.com/incident201/brutal-morrowind/blob/5fd92e77ad5b3be084ea74467b6184e104c01821/apps/openmw/mwrender/clinchpose.cpp) отвечает за совместную позу. | Единая пара участников и состояние действия, отменяемое при смене ячейки, потере участника, смерти, разрыве соединения или смене владельца NPC. |
| Добивания | `CharacterController::kill/playDeath/resurrect`; `Actors::resurrect`, `CreatureStats` и стандартный механизм попадания. | [character.cpp](https://github.com/incident201/brutal-morrowind/blob/5fd92e77ad5b3be084ea74467b6184e104c01821/apps/openmw/mwmechanics/character.cpp): `canPlayGroundFinisher/startGroundFinisher/updateGroundFinisher/cancelGroundFinisher/hitGroundFinisher` и управление целью. | Отдельный переход состояний с подтверждённым окончанием; урон и смерть через штатный разрешённый игровой результат, совместимо со Второй жизнью, воскрешением и групповыми правилами. |
| Расширенные KF/NIF | [mwrender/animation.cpp](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/apps/openmw/mwrender/animation.cpp): `addAnimSource/hasAnimation/play/getTextKeyTime/handleTextKey/getNodeWorldTransform`; `NpcAnimation::setWeaponGroup/showWeapons`. | Свои группы `brutal_*`, маски/приоритеты, клинч/реакции, отдельные переходы первого и третьего лица. | Новый каталог групп и событий KF, проверка наличия ресурсов, безопасный штатный fallback для несовместимого скелета. Вторая рука, щиты, луки, метательное оружие и одноручный каст BTW должны сохраняться. |

### Отличие современного боевого API

В RC2 `Npc::evaluateHit` вычисляет цель, а `Npc::hit` и `Creature::hit` принимают цель, позицию контакта, силу и фазу замаха. В `Npc::hit` физический расчёт и зачарование идут отдельно; `blockMeleeAttack` остаётся штатным щитовым блоком. Затем вызывается [LuaManager::onHit](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/apps/openmw/mwlua/luamanagerimp.cpp), публикующий локальное событие Hit с таблицей повреждений и типом источника.

Современный [Combat interface v4](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/files/data/scripts/omw/combat/interface_local.lua) предоставляет `addOnHitHandler`, а [AnimationController](https://github.com/OpenMW/openmw/blob/6faeafe1b60997cb2234b1a0d682f4cd451c77c4/files/data/scripts/omw/mechanics/animationcontroller.lua) — `playBlendedAnimation`, `addPlayBlendedAnimationHandler`, `addTextKeyHandler`, `addAnimationEndedHandler`. Это полезные образцы разделения событий, а не готовые API Lua TES3MP 0.8.1.

Для BTW особенно важно не дублировать `Npc::onHit` и не пропускать зачарование дважды. При проектировании оружейного парирования следует отдельно определить порядок физического блокирования, зачарованного контакта и защитных эффектов Spellforge. Исправление EnchantmentFix 226 лишь сохраняет корректный контекст штатного магического уведомления; оно не является новой системой парирования.

## Точное соответствие старому движку

| Участок | Проверенный фрагмент TES3MP 0.8.1 в BTWCore |
|---|---|
| Штатная точка удара | `source/vendor/tes3mp_0_8_1/rc49_spellforge/apps__openmw__mwclass__npc.cpp`: `Npc::hit(ptr, attackStrength, type)`, `Npc::onHit(ptr, float damage, bool ishealth, ...)`; аналогичные методы Creature. Сигнатуры существенно отличаются от 0.52. |
| Щитовой блок | `source/vendor/tes3mp_0_8_1/rc49_spellforge/apps__openmw__mwmechanics__combat.cpp`: `blockMeleeAttack`; текущая надстройка — `source/skills/combat_brutal_runtime225.h`, `combat_forge_runtime49.h`. |
| Контроллеры боевого ИИ | `source/vendor/best_attack82/apps__openmw__mwmechanics__character.cpp` и `...__aicombat.cpp`: `handleTextKey`, `updateWeaponState(CharacterState& idle)`, `update`, `isReadyToBlock`, `AiCombatStorage::startAttackIfReady/updateAttack`. |
| Старый физический шаг | `source/vendor/tes3mp_0_8_1/rc53_necromancer/apps__openmw__mwphysics__physicssystem.cpp`: `getHitContact`, `applyQueuedMovement`, `stepSimulation`. Не совпадает с современным планировщиком. |
| Сетевая авторитетность | `source/vendor/necro81/apps__openmw__mwmp__{ActorList,CellController,LocalActor,MechanicsHelper}.cpp`: локальная симуляция, обновление поз/действий, обработка полученного результата в `MechanicsHelper::processAttack`. Для реплик — `DedicatedActor.cpp` из rc47_ai и `DedicatedPlayer.cpp` из rc53_netsync. |
| Текущая анимационная синхронизация | `source/netsync/`, `source/skills/combat_*runtime*.h`, `source/vendor/animation67/`, `source/vendor/performance187/`: существующие слои позы, рук, экипировки и сглаживания. |

В существующем TES3MP предусмотрены события атаки, динамических статов, позиции и проигрывания анимаций. В сетевом обработчике `MechanicsHelper::processAttack` также присутствуют вызовы штатного блока и `onHit`. Поэтому порт нельзя выполнять как независимо работающий расчёт на каждом клиенте: это привело бы к рассогласованию одного действия. Нужно согласовать обработчики владельца и наблюдателей и передавать только подтверждённый результат.

## Предлагаемый интерфейс движка и порядок реализации

Ниже — проектируемые функциональные возможности, а **не существующие экспорты**. Сохраняем текущий внешний ABI ClassicGrid: `BTWSkills_Load` и `BTWShop_Load`. В новой сборке EXE/DLL внутренний версионированный C-интерфейс может предоставлять:

- `ContactOutcome`: тип физического контакта и завершённое действие с локальным идентификатором; результат не пересчитывается репликой.
- `GuardState` / `NpcReaction`: фактически поднятая защита, стадия анимации и реакция авторитетного актёра.
- `MovementState`: разрешённый режим спринта, валидные условия старта/остановки, состояние пола и выносливости.
- `PoseSession`: участники и фаза парной анимации; операция атомарно освобождает обоих при отмене.
- `RagdollLifecycle`: создание, обновление и остановка физической позы на владельце; наблюдателю — компактное визуальное состояние, а не все Bullet-объекты каждый кадр.

Никакие `osg::Node`, C++ STL или внутренние структуры другого поколения OpenMW не должны передаваться как совместимые сырые указатели. В протоколе 10 новые статусы требуют явного согласования версий клиента/сервера; до него следует сохранять штатную механику для старых и Android-клиентов. Новые кнопки также должны проходить единый диспетчер ввода BTW: не перехватывать уже используемую ПКМ класса/щита или управление левой рукой.

Порядок:

1. Выпуск и проверка 226 на исходном ClassicGrid: аукцион/Boosty, двери, зачарования, включение и отключение режима 225.
2. Реальный C++ порт оружейной защиты и реакции NPC: сначала локальный контакт и анимация, потом совместимый сетевой итог.
3. Спринт и падения через штатный общий цикл контроллера и физики; проверка сетевого перемещения и расхода ресурсов.
4. Физические позы: сначала погибшие NPC в загруженной области, затем падения живых акторов и подъём. Ограничить активные тела по расстоянию и бюджету; засыпание и удаление должны освобождать все связанные ресурсы.
5. Клинч и добивания: пары участников, общая фаза/отмена и только один подтверждённый игровой результат. Отдельно проверять первое и третье лицо, оружие и защиту, эффект Spellforge и реакцию NPC.

Требования к нагрузке: использовать существующий шаг симуляции, не добавлять отдельный глобальный цикл по всем NPC; кэшировать профили скелетов/группы KF по ресурсу, ограничить число активных ragdoll, не синхронизировать все кости по каждому кадру, не размещать игровые операции в рендер-потоке. Конкретный лимит тел и частоту сетевых обновлений выбираем по измерениям Win64/Android, а не по произвольным числам.

## Что нужно для следующего этапа

Корневое дерево BTWCore содержит источники DLL и фрагменты эталонного TES3MP, но не полный исходный проект именно используемого ClassicGrid EXE. Для настоящего порта нужен этот проект Win64 (коммит/локальная папка с изменениями и CMake), его согласованные версии Bullet, OSG, MyGUI и TES3MP, оригинальный ClassicGrid EXE для ABI-проверки, а также набор действительных моделей и KF/NIF Brutal для принадлежащей пользователю игры. Android-оверлеи не являются полной заменой Win64-проекта. Числовые адреса новой версии из исходников 0.52 не выводятся без сборки и проверки именно целевого EXE.

При прямом использовании исходников Brutal/OpenMW следует учитывать условия GPLv3. Импортированные игровые анимации, модели и звуки Dark Messiah — отдельные сторонние материалы: не включать их в публичный GitHub/дистрибутив без соответствующего разрешения. Сам алгоритмический порт может строиться с сохранением имеющихся ресурсов BTW и законно предоставленных моделей.

Проверка готовности — минимум два клиента в одной ячейке: по одному результату каждого действия, корректное прекращение при переходе ячейки/разрыве соединения, одинаковые итоговые статы, отсутствие зависших поз и утечек физики. Замена движка целиком на OpenMW 0.52 не предлагается как быстрый путь: это отдельное обновление сетевого клиента, сервера и ABI всего BTWCore.
