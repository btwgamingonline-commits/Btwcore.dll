# Сборка BTWCore 227 (3.6.107) для Windows x64

## 1. Единая DLL для действующего ClassicGrid

Полный проект основан на 226. Используются корневые `source/`, `tools/`, `tests/`, `scripts/custom/` и `backend/`. Исторические DLL 225 не заменяют новую сборку.

Проверенный хост — приложенный ClassicGrid Win64 с SHA-256 `763b09f94b4c78c3a5c5a972233733b2efc61ea39309275419167f8612cfc985`, доступен в [ветке с EXE](https://github.com/btwgamingonline-commits/Btwcore.dll/tree/9232b107991f2308f475042014caab7682ec998f). Привязки нельзя переносить на другой хост.

```bash
python3 -m pip install ziglang==0.13.0 pefile==2024.8.26 lupa==2.8
python3 tools/verify_classicgrid227.py /path/to/BTWmp-ClassicGrid.exe
python3 tools/test_engine227.py
python3 tools/test_hotfix226.py
python3 tools/build_zig.py --reference-exe /path/to/BTWmp-ClassicGrid.exe
```

Для Linux-стендов также нужны GCC/G++ (C++17), binutils и Python. При отсутствии Lupa возможен тест на Lua 5.4, не подменяющий игровую Lua 5.1/LuaJIT.

Успешная сборка — единый `client/BTWCore.dll`; DoorPreview и EnchantmentFix линкуются напрямую. Старые отдельные компаньоны архивируются в `build/retired_companions_225/`. Сохраняются два публичных экспорта, закрытые внутренние функции и точный хост. Новые паспорта: `BUILD_IDENTITY_RC12_107.json`, `LOADER_CONTRACT_RC12_107.json`, `SYSTEM_IMPORTS_RC12_107.json`, `OSG_EXPORTS_RC12_107.json`; только после успешных проверок.

Сборка 227 уже выполнена в [GitHub Actions](https://github.com/btwgamingonline-commits/Btwcore.dll/actions/runs/47397690100) на коммите `b31d2a8b7d921db065735dfc1bb060c1b3d93739`. SHA-256 кандидата `052f01ca1a1d316a68dfdfd134d1a5d15b57c9332b09046a9b49931fbccbfc4f`. Историческую DLL из дерева `client/` не выдавать за этот артефакт.

**Сборка теперь не публикует новый допуск автоматически.** Кандидат проверяется отдельно; согласованное обновление допусков требует `--publish-current` с точным `--reference-exe`. Не применять к неподтверждённому кандидату. `--retain-equivalent` предназначен только для PE-эквивалентной повторной сборки, не перехода версий.

## 2. Новый EXE

[Инструкция исходного порта](source/engine227/README_RU.md). C++-патч применяется к официальному коммиту TES3MP 0.8.1. Для действующего кастомного ClassicGrid нужен его собственный C++-проект со всеми отклонениями от upstream. Пересобранный официальный EXE не получает старый допуск и двоичную совместимость.

## 3. Приёмка

Проверить двери и регрессии 226: аукцион, Gift, зачарование, Spellforge и щиты. Нативные этапы включить по одному только после сборки и штатной проверки нового хоста. См. [DOOR_AND_ENGINE_227_RU.md](docs/DOOR_AND_ENGINE_227_RU.md).
