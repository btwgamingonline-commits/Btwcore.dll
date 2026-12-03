# Исходники BTWCore 224

База выпуска — `BTW_190_223_World_Boss_Tier3_Win64.zip` с SHA-256 `72d6ee883874518c6cec179992d8bcc15fc0392b7dd7c4f97f6e100cee4105d9`. Примените `223/BTW_223_Door_Reanimate.patch` и `223/BTW_223_Combat_Doors.patch` из корня репозитория, затем `224/BTW_224_Spellforge.patch`. Приложенный патч содержит весь diff 224, включая генерируемые каталоги и бинарный меш. Готовые серверные Lua также доступны по отдельности в `224/server_install/scripts/custom/`.

Исходник каталога — `source/skills/generate_catalog.py`. После изменения каталога выполните `python3 source/skills/generate_catalog.py` и синхронизируйте серверную и установочную копии Lua. Меш пересобирается командой `python3 tools/make_lightning224.py` с установленной PyFFI.

Сборка `python3 tools/build_zig.py --reference-exe PATH_TO_CLASSICGRID_EXE` проверяет PE, сигнатуры ClassicGrid, импорты OSG и добавляет SHA-256 Core в список разрешённых клиентов. Список, приложенный в комплекте, содержит хэш собранной DLL и сохраняет ранее добавленные Windows и Android записи.

Проверки мастерств и книги находятся в `server/tests/test_combat_balance193.lua` и `server/tests/test_spellbook_ranks194.lua`. Тест `tests/test_projectile210.c` проверяет попадание конца меша в заданную точку во всех направлениях, включая почти противоположное родной оси меша.
