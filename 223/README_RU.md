# Правка BTWCore 223 для TES3MP 0.8.1 ClassicGrid

Эта правка применяется к исходникам из `BTW_190_223_World_Boss_Tier3_Win64.zip`. SHA-256 исходного архива — `72d6ee883874518c6cec179992d8bcc15fc0392b7dd7c4f97f6e100cee4105d9`. Исходный `BTWCore.dll` в этом выпуске имеет SHA-256 `5e247044331e321b97c46a44d624e96bdcbbf73216873253fc286d7048e1b81a`.

Из корня распакованной 223 примените файл [BTW_223_Door_Reanimate.patch](BTW_223_Door_Reanimate.patch). Для проверки ABI при сборке используйте установленный ClassicGrid EXE в `client/BTWmp-ClassicGrid.exe`. Зависимости сборки указаны в `BUILD_RU.md` исходного проекта.

```sh
git apply --check /path/to/BTW_223_Door_Reanimate.patch
git apply /path/to/BTW_223_Door_Reanimate.patch
python tools/build_zig.py
```

Сборщик выпускает `client/BTWCore.dll` и `client/BTWDoorPreview.dll`, затем добавляет SHA-256 собранного Core в существующие списки допуска. Сохраните допуски действующего сервера и добавьте хэш установленной DLL. При повторной сборке метаданные PE могут дать другой SHA-256.

Новый SHA-256 `BTWCore.dll` — `87c0d3bc23c5ad0bb643080d908c13855f835b768c643c29e8b7f1bc83518320`.

Стендовая проверка использовала ClassicGrid EXE с SHA-256 `61b69a1d9313e2e653c9b0a1c2b2a286ca1547a1bb3a4c5ed0ca8ad18c2a13fd`. Lua 5.1 и LuaJIT проверили запись NPC, старые сохранения, перенос вещей, восстановление тела и выдачу наград мирового босса. Игровой запуск на Windows и боевом сервере ещё предстоит.
