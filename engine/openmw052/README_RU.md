# BTW на OpenMW 0.52

Целевая база — OpenMW 0.52.0 RC2 `6faeafe1b60997cb2234b1a0d682f4cd451c77c4`. Источник полной реализации Brutal Morrowind — v0.4.4 `344b50bcc63e32793aedf57af326fb068791ee66`. Серверные скрипты, сетевой формат и допуск принадлежат BTW на TES3MP 0.8.1. Исходная реализация BTW 231 находится в `engine/tes3mp` этой ветки. [OpenMW](https://github.com/OpenMW/openmw/releases/tag/openmw-52-rc2) · [Brutal v0.4.4](https://github.com/incident201/brutal-morrowind/tree/v0.4.4) · [BTW 231](https://github.com/btwgamingonline-commits/Btwcore.dll/tree/60ee03617148da433aa2247d3915795795e6bd1c/engine)

## Что проверяет сборка этой папки

Поля `ESM::RefId` и `ESM::Position` берутся из OpenMW 0.52. `PacketPlayerAttack` и `PacketPlayerCast` компилируются из исходников BTW TES3MP 0.8.1 вместе с CrabNet `19e66190e83f53bcdcbcd6513238ed2e54878a21`. Старый декодер получает удар с анимацией добивания 231, выстрел из арбалета и заклинание по NPC. Тест сравнивает ID и координаты, проверяет наличие исходных полей пакета и расход всех его битов. Внутренние типы ESM старого формата изолированы в сетевой библиотеке.

В той же сборке запускается существующий тест BTW 231. Он проверяет разрешения для живого падения, клинча и добивания по подтверждённой сессии, одноразовые сетевые сигналы, завершение парного действия и очистку состояния при смене ячейки или сессии.

```bash
cmake -S engine/openmw052 -B build/wire052 \
  -DBTW_OPENMW_SOURCE=/path/to/openmw-52-rc2 \
  -DBTW_CRABNET_ROOT=/path/to/crabnet-install
cmake --build build/wire052
ctest --test-dir build/wire052 --output-on-failure
```

## Слияние движка Brutal

Команда выгружает закреплённые версии upstream и Brutal, повторяет трёхстороннее слияние и применяет подготовленные изменения. Укажите новый каталог. Скрипт проверяет SHA-256 патча и исходных и итоговых файлов, после чего перечисляет конфликты, требующие ручного разрешения.

```bash
python3 engine/openmw052/prepare_brutal052.py build/brutal052
```

Слияние Brutal с OpenMW 0.52 RC2 относительно 0.51.0 началось с 58 конфликтующих путей. Патч затрагивает 86 файлов и разрешает 46 из этих конфликтов. В `brutal052-core.json` перечислены оставшиеся конфликты в документации, локализации лаунчера и GitHub Actions.

На Linux собрана цель `openmw`. Исполняемый файл `brutalmorrowind --version` вывел `Brutal Morrowind 0.4.4 (OpenMW 0.52.0)` и завершился с кодом 0. Для сборки этой цели использованы системные OSG 3.6.5, ICU, LZ4 и LuaJIT, а Bullet собран с двойной точностью.

```bash
cmake -S build/brutal052 -B build/brutal052-build -G Ninja \
  -DBUILD_LAUNCHER=OFF -DBUILD_OPENCS=OFF -DBUILD_WIZARD=OFF \
  -DOPENMW_USE_SYSTEM_BULLET=OFF -DOPENMW_USE_SYSTEM_MYGUI=OFF -DUSE_LUAJIT=ON
cmake --build build/brutal052-build --target openmw
build/brutal052-build/brutalmorrowind --version
```

Состояние снаряда содержит время замаха OpenMW 0.52 и дополнительные поля Brutal для добивания. Веса скелета, коллизии и анимационные контроллеры используют типы 0.52. Заклинания передают в штатную очередь Lua координаты и направление попадания. Отдельные проверки Lua охватывают прямое попадание и попадание по области, коэффициенты сложности и подавление повторного звука удара.

## Чтение BTW.btw

POSIX-ридер BTW подключается при сборке с `-DBTW_CONTAINER_SDK_DIR=/path/to/work/container-sdk`. Используйте SDK проекта с заголовком `include/btw_container.h` и парные файлы контейнера и лаунчера.

```bash
build/brutal052-build/brutalmorrowind \
  --btw-content-container /path/to/BTW.btw \
  --btw-content-launcher /path/to/BTW.exe
```

Файлы из `Data Files` доступны движку через VFS. На подписанном тестовом `BTWPCK03` проверены CRC плагина, чтение BSA и отдельных ресурсов, переход через границу блока и ограничение длины чтения. Усечённый файл и лаунчер без привязки отклонены. SHA-256 контейнера совпал до и после проверки. Этот тест выполнен на Linux.

## Полнота клиента BTW

Прямой перенос TES3MP относительно OpenMW 0.47.0 на чистую 0.52 RC2 показал 175 конфликтующих путей. Сетевой вход, игровые вызовы, допуск и интеграция с BTWCore требуют подключения в новом клиенте. Два импорта и семь переходников старого PE описаны в разборе ClassicGrid. Для 0.52 нужны вызовы функций по интерфейсам нового движка, поскольку прежняя DLL использует адреса и контрольные сигнатуры старого PE. [Декомпиляция ClassicGrid](https://github.com/btwgamingonline-commits/Android/blob/1e3a056c0312bf49a1ae13650f317f45077c11ca/CLASSICGRID_NATIVE_WINDOWS_RU.md)

Проверка Linux-бинарника охватывает сборку и запуск с `--version`. Игровая приёмка требует нового Win64 EXE, парного лаунчера, подписанного контейнера и двух клиентов с действующим тестовым сервером BTW.
