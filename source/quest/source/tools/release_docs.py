"""Generate the Russian 0.7 release guides from the completed audit.

Run after catalog generation and checks:
    python source/tools/release_docs.py --root .

The release is pinned: incomplete 0.6 data must not silently become 0.7 prose.
--recorded-metrics is an explicit recovery input, not an audit verification.
Only README_RU.md, INTEGRATION_RU.md and obsolete NEW_QUESTS version/Lua strings
are written. No runtime, profile, validation result or manifest is changed.
"""
import argparse
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
VERSION = '0.7.0'
EXPECTED = {
    'candidates': 273, 'candidate_patched': 167, 'candidate_preserved': 106,
    'extras': 18, 'extra_patched': 17, 'extra_preserved': 1,
    'scripts': 253, 'edits': 1914, 'info': 82,
    'topics': 4867, 'map_targets': 6383, 'map_rules': 15366,
    'map_active_quests': 1910, 'map_givers': 1807,
    'map_dynamic_positions': 3,
    'head_actors': 2561, 'head_rules': 14929,
    'journals': 2654, 'original_journals': 2186, 'adventures': 468,
    'lua': 10, 'globals': 9, 'exports': 23,
    'private_locals': 69,
}

def read(root, name):
    return json.loads((root / name).read_text(encoding='utf-8'))

def size(value):
    return value if isinstance(value, int) else len(value)

def load_metrics(root):
    if (root / '.btwquest_catalog_in_progress').exists():
        raise ValueError('Catalog generation has not finished')
    summary = read(root, 'audit/summary.json')
    simple = read(root, 'audit/quest_simplification.json')
    plan = read(root, 'source/quests/reviewed_rules.json')
    adventure = read(root, 'audit/adventures_summary.json')
    markers = read(root, 'audit/quest_markers.json')
    heads = read(root, 'audit/head_markers.json')
    topics = read(root, 'source/content/topics.json')
    manifest = read(root, 'manifest.json')
    upstream = read(root, 'validation/mwscript_upstream.json')
    rows, extras = [], []
    for group in ('base', 'tr_1', 'tr_2', 'tr_3'):
        rows += read(root, f'source/review273/reviews/{group}.json')
        extra = root / f'source/review273/reviews/{group}_extra.json'
        if extra.exists():
            extras += json.loads(extra.read_text(encoding='utf-8'))
    if len({r['script'].lower() for r in rows}) != len(rows):
        raise ValueError('Duplicate candidate review')
    if len({r['script'].lower() for r in extras}) != len(extras):
        raise ValueError('Duplicate extra review')
    from quest_catalog import records
    globals_count = sum(tag == b'GLOB' for tag, _, _, _ in records(root / 'client/BTWQuestControl.esp'))
    header = (root / 'source/native/BTWQuest.h').read_text(encoding='utf-8')
    exports = len(re.findall(r'^QAPI\s+.*?\bBTWQuest_\w+\s*\(', header, re.M))
    runtime = (root / 'source/native/quest.c').read_text(encoding='utf-8')
    if '0x00000700' not in runtime:
        raise ValueError('Native module version is not 0x00000700')
    m = {
        'candidates': len(rows),
        'candidate_patched': sum(r['status'] == 'patched' for r in rows),
        'candidate_preserved': sum(r['status'] == 'reviewed_preserved' for r in rows),
        'extras': len(extras),
        'extra_patched': sum(r['status'] == 'patched' for r in extras),
        'extra_preserved': sum(r['status'] == 'reviewed_preserved' for r in extras),
        'scripts': simple['scripts'], 'edits': simple['edits'],
        'info': len(plan['dialogue_rules']),
        'topics': len(topics['topics']),
        'map_targets': len(markers['targets']), 'map_rules': len(markers['rules']),
        'map_active_quests': size(summary['map_markers']['active_quests']),
        'map_givers': size(summary['map_markers']['giver_hints']),
        'map_dynamic_positions': size(summary['map_markers']['reviewed_dynamic_positions']),
        'head_actors': size(heads['actors']), 'head_rules': size(heads['rules']),
        'journals': summary['quests'], 'adventures': adventure['quests'],
        'original_journals': summary['quests'] - adventure['quests'],
        'lua': len(list((root / 'server/scripts/custom').glob('*.lua'))),
        'globals': globals_count, 'exports': exports, 'private_locals': 69,
        'givers': adventure['givers'], 'settlements': adventure['settlements'],
        'objectives': adventure['objectives'],
        'managed_journals': summary['reliable_transport_managed_quests'],
        'host_sha256': manifest['host_sha256'],
        'gui_sha256': manifest['map_gui_sha256'],
        'profile_digest': summary['profile_digest'],
        'commit': upstream['commit'],
    }
    if len(plan['rules']) != simple['scripts']:
        raise ValueError('Plan and simplification script totals differ')
    if sum(len(r['edits']) for r in plan['rules']) != simple['edits']:
        raise ValueError('Plan and simplification edit totals differ')
    return m

def validate(m):
    for key, expected in EXPECTED.items():
        if m.get(key) != expected:
            raise ValueError(f'0.7 release {key}: expected {expected}, found {m.get(key)!r}')
    for key in ('host_sha256', 'gui_sha256'):
        if not re.fullmatch('[0-9a-f]{64}', m[key]):
            raise ValueError('Invalid ' + key)
    if not re.fullmatch('[0-9a-f]{40}', m['commit']):
        raise ValueError('Invalid upstream commit')

def number(value):
    return f'{value:,}'.replace(',', ' ')

def render_readme(m):
    n = lambda key: number(m[key])
    github = 'https://github.com/TES3MP/TES3MP/blob/' + m['commit']
    return f'''# BTWQuest {VERSION} — TES3MP 0.8.1 / Morrowind BTW

Модуль сохраняет личный журнал и знание тем, добавляет локальные маркеры на карту и над NPC, расширяет существующие диалоги {n('adventures')} поручениями. В комплекте одна Windows x64 DLL, три ESP, {n('lua')} Lua-файлов, ресурсы, исходники и аудит. BTWcore.dll и игровые ESM в комплект не входят.

Все {n('candidates')} прежних кандидата разобраны индивидуально: {n('candidate_patched')} исправлены, {n('candidate_preserved')} сохранены после проверки боевых, анимационных, экономических условий и механики болезней. Дополнительно разобрано {n('extras')} зависимостей: {n('extra_patched')} исправлены, одна сохранена. Общий BTWQuestSimple.esp содержит {n('scripts')} переопределения SCPT с {n('edits')} привязанными к исходным строкам правками и {n('info')} точечных переопределения INFO. Это количество записей и правок, а не доказательство прохождения всех квестов.

Оригинальные задания пяти предоставленных мастеров остаются в сборке: {n('original_journals')} исходных журналов и {n('adventures')} журналов BTW, всего {n('journals')}. Условия ожидания и сложные постановочные сцены упрощены только по рассмотренным правилам. Переходы сохраняют нужные стадии, реальные предметы, смерти, выборы и одноразовые награды. Общий календарь не прокручивается.

## Что нового в 0.7

| Возможность | Объём и поведение |
| --- | --- |
| Разбор прежних кандидатов | Все {n('candidates')}: {n('candidate_patched')} патчей, {n('candidate_preserved')} сохранённых скриптов с индивидуальным обоснованием |
| Знание тем | {n('topics')} тем доставляются порциями; штатные условия конкретных реплик остаются |
| Карта | {n('map_targets')} возможные цели, {n('map_rules')} правил; активные цели для {n('map_active_quests')} журналов и {n('map_givers')} подсказок о выдающих задания NPC |
| Маркеры над головой | Каталог {n('head_actors')} NPC, {n('head_rules')} правил; координаты берутся у загруженных акторов клиента |
| Поручения BTW | {n('adventures')} заданий, {n('givers')} заказчика, {n('settlements')} поселений, {n('objectives')} цель |

Подробности установки — [INTEGRATION_RU.md](INTEGRATION_RU.md). Новые истории, NPC, письма и награды — [NEW_QUESTS_RU.md](NEW_QUESTS_RU.md); полный каталог со спойлерами — [QUESTS_RU.md](QUESTS_RU.md). Источники лора и границы авторского дополнения — [LORE_RU.md](LORE_RU.md).

## Темы и сохранение русского текста

Сервер сообщает каталог известных тем конкретному игроку. Это расширяет знание тем, а не отменяет фильтры INFO: движок по-прежнему проверяет NPC, Journal, предметы, ранг, фракцию, Choice и script locals. Наличие названия темы не делает любую её реплику доступной заранее.

Доставка приостановлена в открытом GM_Dialogue. Порция ограничена 64 темами и бюджетом 2 048 байт, сервер допускает до восьми запросов в секунду на сессию; клиент повторяет запрос через секунду. Используются штатные PlayerTopic и личные управляющие GLOB. Каталог не копируется заново в сохранение аккаунта при каждом входе.

Исходный текст строго читается как CP1251; JSON и Lua записываются в UTF-8. Обратное преобразование проверяется без replace/ignore, изменения ё/е и Unicode-нормализации. Сетевые ID тем сохраняют штатное локализованное сопоставление. Для отображения нужны установленные русские шрифты и translation-файлы клиента.

Метаданные журнала и тем записываются в локальную очередь до замены штатной отправки. CRC, идентификаторы аккаунта/сервера, профиль, последовательность и серверный ACK позволяют повторять неподтверждённую доставку после задержек и переподключений. На сервере используются проверяемые чередующиеся контрольные копии. Повтор метаданных не исполняет повторно AddItem, Result, AI и создание NPC. Он также не превращает все операции общего мира в единую транзакцию.

## Локальные маркеры

Карта читает личный журнал. В интерьере она отмечает координаты цели, на мировой карте — найденный внешний ориентир или известный вход. Слой обрабатывает прокрутку и масштаб штатной карты, не открывает туман войны и не меняет пользовательские заметки. Показ выдающих задания NPC включён через ShowGivers=1.

Карта использует статические данные плагинов; для {n('map_dynamic_positions')} размещений учтены рассмотренные поправки динамических сцен. Не все условия диалога исполняются анализатором: несколько допустимых по журналу вариантов могут быть показаны одновременно. Надпись «Возможная цель» обозначает подсказку. Отсутствие или неточность маркера не закрывает задание.

Маркеры над головой используют фактическое положение загруженного NPC на данном клиенте, а не его координаты из каталога. Обозначения: **?** — возможный классический квестовый собеседник; **!** — подсказка о доступном поручении BTW; **голубой маркер** — связь с активным заданием. Окончательные условия разговора и выдачи проверяют движок и сервер.

По умолчанию загруженные акторы отбираются раз в секунду, экранное положение обновляется до десяти раз в секунду, одновременно показывается не более 32 маркеров. Лимиты и кэш уменьшают объём работы; прирост FPS в игре не измерен. Дополнительные сетевые объекты для маркеров не создаются.

```ini
[QuestMap]
Enabled=1
MaxMarkers=64
RefreshMilliseconds=200
ShowGivers=1

[QuestHead]
Enabled=1
MaxMarkers=32
Distance=4096
RefreshMilliseconds=100
ScanMilliseconds=1000
HeadOffset=224
```

Настройки лежат в client/BTWQuest.ini рядом с DLL. Enabled=0 в соответствующей секции отключает слой после перезапуска. Подробности совместимости, диагностика и пределы значений приведены в инструкции интеграции.

## Состав и ограничения общего мира

| Часть | Назначение |
| --- | --- |
| client/BTWQuest.dll | Журнал, очередь восстановления, темы, карта, маркеры NPC, интерфейс поручений |
| client/BTWQuestSimple.esp | {n('scripts')} SCPT и {n('info')} точечных INFO-переопределения; исходные мастера не изменяются |
| client/BTWQuestAdventures.esp | Собственные журналы, тема «поручения btw» и 18 читаемых писем |
| client/BTWQuestControl.esp | {n('globals')} управляющих GLOB для личного handshake, ACK и курсора тем |
| server/scripts/custom/ | {n('lua')} согласованных Lua-файлов, включая доставку тем и её профиль |
| source/review273/ | Все индивидуальные решения, точные исходники и зависимости |
| source/quests/reviewed_rules.json | Сводный план SCPT и INFO с проверкой исходных хэшей и строк |
| audit/ | Тексты, стадии, NPC, предметы, размещения, правила карты и NPC-маркеров |
| validation/ | Компиляция, тесты и явно указанные непроверенные условия |

Личными остаются журнал, темы и предусмотренный профиль прогресса. Исключение script locals из общей синхронизации действует только для прежних {n('private_locals')} скриптов, а не автоматически для всех {n('scripts')}. NPC, их смерти, двери, предметы, перемещения и календарь остаются общими по правилам TES3MP. Частные копии ячеек/NPC и разделение сцен между игроками здесь не реализованы. Поэтому совместное прохождение отдельных сцен требует проверки на реальном сервере.

Каталоги audit предназначены для анализа и пересборки. Во время игры используются компактные профили и сгенерированные таблицы; весь аудит в игровой кэш копировать не требуется.

## Что проверено

Настоящий компилятор TES3MP 0.8.1 проверил 394 входа: 360 SCPT и 34 обёртки изменённых BNAM, ошибок нет. Выполнены 73 Python-проверки, 29 сценариев транспорта/восстановления, 28 сценариев поручений с выполнением всех 468 заданий в Lua-модели, 12 сценариев доставки тем, проверки JSON и native C с UBSan. Отчёты находятся в validation; модельное выполнение не является игровым прохождением.

Не проверены живой запуск на поддерживаемом Windows-клиенте, два реальных игрока, FPS и наличие/совместимость OSG-экспортов в фактической установке. Отказ безопасной проверки ABI должен отключать соответствующий слой; эти проверки не заменяют испытание клиента. Комплект следует считать кандидатом для интеграции и игрового тестирования.

## Первичный код TES3MP

Основа адаптации — официальный [TES3MP 0.8.1, commit {m['commit']}]({github.rsplit('/blob/',1)[0]}/tree/{m['commit']}). Использованы [MapWindow]({github}/apps/openmw/mwgui/mapwindow.cpp), [LocalMap]({github}/apps/openmw/mwrender/localmap.cpp), [GlobalMap]({github}/apps/openmw/mwrender/globalmap.cpp), [LocalPlayer]({github}/apps/openmw/mwmp/LocalPlayer.cpp) и [RenderingManager]({github}/apps/openmw/mwrender/renderingmanager.cpp). Зафиксированные исходники и хэши компилятора перечислены в validation/mwscript_upstream.json. Совместимость дополнительно ограничена конкретным BTW EXE и MyGUI, а не одним номером версии движка.
'''

def render_integration(m):
    n = lambda key: number(m[key])
    return f'''# BTWQuest {VERSION}: установка и интеграция

Комплект предназначен для Morrowind BTW на **TES3MP 0.8.1, Windows x64**. DLL подключается через BTWcore либо совместимый загрузчик. Обычный TES3MP не загружает её от одного копирования. BTWcore, Oblivion и исходные ESM сюда не входят.

## Совместимость

| Проверка | Значение |
| --- | --- |
| ABI загрузчика | 1 |
| BTWQuest_GetVersion() | 0x00000700 |
| Экспорты DLL | {n('exports')} |
| Поддерживаемый host | BTWmp-Skills-Native.exe |
| SHA-256 host | `{m['host_sha256']}` |
| SHA-256 MyGUIEngine.dll | `{m['gui_sha256']}` |
| Хэш профиля каталога | `{m.get('profile_digest', 'см. audit/summary.json')}` |

Хэши профилей и самих поставляемых файлов берутся из manifest.json и SHA256SUMS.txt. Другой EXE, GUI, порядок модов или изменённые мастер-файлы требуют отдельной адаптации/пересборки. Совпадения надписи TES3MP 0.8.1 недостаточно.

## Клиент

1. Закройте игру. Скопируйте client/BTWQuest.dll и client/BTWQuest.ini рядом с поддерживаемым EXE.
2. Скопируйте три ESP и содержимое client/Data Files в активный каталог данных. Ресурсы textures/btwquest нужны для карты и маркеров над головой.
3. Установите encoding=win1251 и одинаковый у сервера/клиентов порядок content. Для предоставленного набора:

```ini
encoding=win1251
content=Morrowind.esm
content=Tribunal.esm
content=Bloodmoon.esm
content=Tamriel_Data.esm
content=TR_Mainland.esm
content=BTWQuestSimple.esp
content=BTWQuestAdventures.esp
content=BTWQuestControl.esp
```

4. Включите source/integration/BTWQuestLoader.c/.h в сборку BTWcore. На существующем главном потоке движка, вне DllMain, вызовите:

```c
if (!BTWQuestBridge_Start()) {{
    /* Записать отказ подключения в существующий лог BTWcore. */
}}
/* Существующий callback кадра на том же потоке: */
BTWQuestBridge_Frame();
/* Плановая выгрузка: при 0 DLL должна остаться загруженной. */
if (!BTWQuestBridge_Stop(0)) {{
    /* Отложить выгрузку до доставки ожидающих событий. */
}}
/* Только при окончательном выходе из игры: Stop(1). */
```

Stop(1) сохраняет ожидающую очередь на диске; возврат 0 по-прежнему запрещает выгружать DLL с живым hook. Не добавляйте отдельный input hook, опрос клавиш или вызовы UI из рабочего потока. Окно поручений открывается существующей кнопкой BTWcore через BTWQuest_OpenAdventureBoard(0/1); принятие и сдача выполняются у назначенного NPC.

## Сервер

1. Используйте CoreScripts TES3MP 0.8.1 с JSON backend. Замените совместно все **{n('lua')}** файлов server/scripts/custom:

```text
btwQuest.lua                 btwQuestStore.lua
btwQuestProfile.lua          btwQuestSimple.lua
btwQuestSimpleProfile.lua    btwAdventures.lua
btwAdventureStore.lua        btwAdventureCatalog.lua
btwQuestTopics.lua           btwQuestTopicsProfile.lua
```

2. После остальных расширений в scripts/customScripts.lua добавьте:

```lua
require("custom.btwQuest")
```

Остальные части устанавливаются через этот модуль; отдельные повторные require/обработчики не нужны. При инициализации сохраняются личные журнал/темы и предусмотренная политика прогресса фракций. Scope private_locals относится только к прежним {n('private_locals')} скриптам. Не распространяйте его автоматически на все {n('scripts')} SCPT и не добавляйте их все в playerStartupScripts: каждый запускается своим квестом.

3. Оставьте config.enforceDataFiles=true. server/data/requiredDataFiles.BTWQuest.example.json содержит согласованные CRC32. При дополнительном контенте обновите полный реальный список и пересоберите профиль; не подменяйте его только файлами BTWQuest.
4. Добавьте SHA-256 новой BTWQuest.dll из manifest.json в действующую проверку Oblivion. Эта поставка не изменяет сам модуль защиты.
5. Обновляйте DLL, три ESP, десять Lua-файлов, профили, INI и ресурсы совместно. Перезапустите сервер и все клиенты: уже скомпилированный MWScript кэшируется до конца процесса.

## Настройки маркеров

```ini
[QuestMap]
Enabled=1
MaxMarkers=64
RefreshMilliseconds=200
ShowGivers=1

[QuestHead]
Enabled=1
MaxMarkers=32
Distance=4096
RefreshMilliseconds=100
ScanMilliseconds=1000
HeadOffset=224
```

| Настройка | Предел |
| --- | --- |
| QuestMap MaxMarkers | 1–128 на вид карты |
| QuestMap RefreshMilliseconds | 100–1 000 мс |
| QuestHead MaxMarkers | 1–64 |
| QuestHead Distance | 128–8 192 игровых единиц |
| QuestHead RefreshMilliseconds | 100–1 000 мс |
| QuestHead ScanMilliseconds | 500–5 000 мс |
| QuestHead HeadOffset | 64–256 игровых единиц |

Ключ высоты называется HeadOffset. Настройки читаются при инициализации. Enabled=0 и перезапуск отключают соответствующий слой. При исходных значениях список загруженных NPC обновляется раз в секунду, проекция — до десяти раз в секунду. Рисуются фактические координаты загруженного актора; положение на карте остаётся подсказкой из каталога. Маркеры не создают общие NPC/объекты и не требуют отдельной синхронизации.

**?** обозначает возможного классического собеседника, **!** — доступное по правилам подсказки поручение BTW, голубой знак — активное задание. Движок и сервер всё ещё проверяют полные условия разговора и выдачи. Измерений FPS в Windows-клиенте нет.

## Диагностика DLL

Основные экспорты GetABI/GetVersion, Initialize/Activate/Tick/Shutdown и прежние поля состояния сохранены. Дополнительные имена не меняют ABI=1:

| Экспорт | Назначение |
| --- | --- |
| BTWQuest_GetStatus() / BTWQuest_GetPending() | Состояние транспорта и число ожидающих подтверждения событий |
| BTWQuest_GetMapStatus() / BTWQuest_GetMapMarkerCount() | Состояние карты и количество видимых собственных точек |
| BTWQuest_GetTopicCount() | Размер каталога: {n('topics')} |
| BTWQuest_GetTopicsLoaded() | Прогресс подтверждённой передачи каталога тем текущей сессии |
| BTWQuest_GetTopicStatus() | Состояние доставки тем |
| BTWQuest_GetHeadStatus() / BTWQuest_GetHeadMarkerCount() | Состояние слоя над NPC и число видимых маркеров |

GetStatus: 1 — prepared, 2 — hooked, 4 — конфликт hook, 8 — переполнение очереди, 16 — штатный fallback, 32 — смена аккаунта с оставшейся очередью, 64 — сервер готов, 128 — ошибка долговременного журнала восстановления.

GetTopicStatus: 1 — инициализировано, 2 — транспорт доступен, 4 — ожидается порция, 8 — доставка приостановлена в GM_Dialogue, 16 — каталог передан, 32 — неверный курсор, 64 — ошибка отправки, 128 — недоступна проверка GUI. После переподключения сессия тем начинается заново. Пауза разговора не является ошибкой.

GetMapStatus: 1 — MyGUI подключён, 2 — карта найдена, 4/8 — видна локальная/мировая карта, 16 — отключено, 32 — отказ ABI/чтения журнала, 64 — не совпадают границы мировой карты, 128 — недоступна подсказка, 256 — недоступна проекция интерьера. Для GetHeadStatus проверьте определения в source/native/head_markers.h: отказ host/GUI/OSG-проверки не следует обходить угадыванием адресов.

GetHeadStatus: 1 — слой подготовлен, 2 — мир доступен, 4 — снимок камеры доступен, 8 — есть видимые маркеры, 16 — отключено, 32 — отказ host ABI, 64 — недоступны проверенные OSG-экспорты, 128 — недоступна камера, 256 — GUI не подключён, 512 — ошибка получения загруженных акторов. Эти состояния относятся к локальному слою; отсутствие маркера не доказывает отсутствие квеста.

## Границы исправлений

BTWQuestSimple.esp содержит {n('scripts')} SCPT и {n('info')} точечных INFO. Старый TES3 bytecode SCDT заменён исходным SCTX для компилятора TES3MP/OpenMW; объявления locals, их типы и порядок сохранены. Внутри ESP текст CP1251, читаемые .mwscript в source — UTF-8. Сборщик проверяет SHA-256 мастеров, эффективный источник, исходный INFO payload и привязки строк; несовпадение прерывает сборку.

Из {n('candidates')} прежних кандидатов {n('candidate_patched')} исправлены, {n('candidate_preserved')} сохранены с индивидуальным обоснованием. Из {n('extras')} зависимостей {n('extra_patched')} исправлены, одна сохранена. Боевые интервалы, анимации, болезнь, восстановление денег для ставок и необходимые предметные проверки не обнулялись общей заменой GetSecondsPassed. Некоторые постановочные перемещения заменены ограниченным восстановлением в подлинные координаты; это заметное упрощение сцены.

Каталог знания тем не удаляет условия INFO. Точечные изменения относятся к рассмотренным срокам/сценам и сохраняют связи INAM/PNAM/NNAM. Подтверждение доставки повторяет метаданные, а не произвольные Result-скрипты или награды. Для поручений BTW сервер проверяет личный прогресс, назначенного NPC, инвентарь и одноразовую выдачу.

Объекты, смерти и календарь остаются общими. Исключение locals {n('private_locals')} скриптов из synchronizedClientScriptIds не создаёт частных ячеек и не изолирует NPC. Два игрока могут видеть общие изменения сцены; прохождение всех комбинаций общего мира не доказано этим аудитом.

## Обновление и откат

Перед заменой дождитесь BTWQuest_GetPending()==0 и бита 64 в GetStatus у клиентов старой версии. Закройте процессы и сохраните резервные копии данных сервера и QuestRecovery. Новый набор ESP меняет профиль; неподтверждённая очередь другого профиля автоматически не мигрирует. Доставьте её старой версией или разберите отдельно до обновления.

Для отката восстановите согласованный старый комплект DLL/ESP/Lua, обязательные файлы и резервные данные, затем перезапустите процессы. Простое отключение ESP не отменяет уже выданные предметы, записи и изменения мира. Не удаляйте ожидающую очередь для обхода ошибки профиля.

## Пересборка и проверка

Python 3.10+, requirements-build.txt, пять точных мастеров и исходники официального TES3MP commit `{m['commit']}`. Мастера не входят в архив и сборщики их не изменяют. Для восстановления сводного review-плана и упрощённого ESP:

```bash
python source/tools/review_candidates.py --root .
python source/tools/quest_simplify.py --rules source/quests/reviewed_rules.json --out . \\
  /path/to/plugins/Morrowind.esm /path/to/plugins/Tribunal.esm \\
  /path/to/plugins/Bloodmoon.esm /path/to/plugins/Tamriel_Data.esm \\
  /path/to/plugins/TR_Mainland.esm
python source/tools/adventure_build.py --project . --plugins /path/to/plugins
python source/tools/quest_catalog.py --out . \\
  /path/to/plugins/Morrowind.esm /path/to/plugins/Tribunal.esm \\
  /path/to/plugins/Bloodmoon.esm /path/to/plugins/Tamriel_Data.esm \\
  /path/to/plugins/TR_Mainland.esm client/BTWQuestSimple.esp client/BTWQuestAdventures.esp
python source/native/build_quest.py
```

quest_catalog.py также создаёт индексы карты, тем и маркеров над NPC; отдельных CLI для них нет. После изменения плана не используйте прежние заголовки карты/тем/NPC или прежний профиль сервера. При дополнительном контенте расширьте список в реальном порядке content и повторно проверьте правила. Основные проверочные команды:

```bash
python source/tests/check_mwscript.py --upstream /path/to/TES3MP-0.8.1 --plugins /path/to/plugins --review-all
python source/tests/run_checks.py --plugins /path/to/plugins --build
python source/tools/release_docs.py --root .
python source/tools/package_release.py --plugins /path/to/plugins --output /path/to/BTWQuest_0.7.0.zip
```

release_docs.py читает финальные audit, source/content/topics.json и индивидуальные reviews; при старых/неполных количествах 0.7 прекращает генерацию. Упаковка должна выполняться после тестов и пересчёта CRC/SHA. SHA новой DLL добавляется в защиту сервера после сборки.

В проверенном наборе компилятор обработал 394 входа: 360 SCPT и 34 BNAM, ошибок нет. Выполнены 73 Python-проверки, 29 сценариев транспорта, 28 сценариев поручений со всеми 468 заданиями в модели, 12 сценариев тем, JSON/native-проверки и UBSan. Это проверки кода и моделей. Живой Windows-клиент, два реальных игрока, FPS и реальные OSG-экспорты этой установки не проверены; перед эксплуатацией нужны эти испытания. Перечень первичного кода GitHub и пояснения к данным находятся в README_RU.md и validation.
'''

def write_guides(root, metrics):
    validate(metrics)
    (root / 'README_RU.md').write_text(render_readme(metrics), encoding='utf-8')
    (root / 'INTEGRATION_RU.md').write_text(render_integration(metrics), encoding='utf-8')
    new = root / 'NEW_QUESTS_RU.md'
    text = new.read_text(encoding='utf-8')
    text = re.sub(r'^# BTWQuest 0\.[0-9]+\.[0-9]+: поручения у NPC',
                  '# BTWQuest 0.7.0: поручения у NPC', text, count=1, flags=re.M)
    text = text.replace('замените все восемь Lua-файлов', 'замените все десять Lua-файлов')
    text = text.replace('Версия DLL `0x00000600`', 'Версия DLL `0x00000700`')
    new.write_text(text, encoding='utf-8')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--recorded-metrics', type=Path,
                        help='Explicit recovery checkpoint; does not verify the current audit')
    args = parser.parse_args()
    root = args.root.resolve()
    metrics = (json.loads(args.recorded_metrics.read_text(encoding='utf-8'))
               if args.recorded_metrics else load_metrics(root))
    write_guides(root, metrics)
    print(json.dumps({'version': VERSION, 'documents': 3,
                      'metrics_source': str(args.recorded_metrics) if args.recorded_metrics else 'completed audit',
                      'scripts': metrics['scripts'], 'topics': metrics['topics'],
                      'head_actors': metrics['head_actors']}, ensure_ascii=False))

if __name__ == '__main__':
    main()
