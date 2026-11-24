# BTWCore 217

Код клиентского модуля и сервера Morrowind BTW для TES3MP 0.8.1, Windows x64.

| Путь | Содержимое |
| --- | --- |
| [source/](source/) | Исходники DLL, встроенные ресурсы и адаптеры движка |
| [source/auction/layouts/](source/auction/layouts/) | Редактируемые MyGUI-разметки аукциона и крафта |
| [client/](client/) | DLL выпуска, INI, клиентские MyGUI-файлы и ресурсы поставки |
| [server/](server/) | Lua-модули, серверные данные и тесты |
| [server_install/](server_install/) | Файлы для установки на сервер |
| [backend/](backend/) | Сервис Boosty и примеры конфигурации |
| [tools/](tools/) и [tests/](tests/) | Сборка DLL и проверки |

[Серверный хотфикс 217](INSTALL_217_RU.md) · [Установка 216](INSTALL_216_RU.md) · [Сборка Win64](BUILD_RU.md) · [Разбор ошибок и оптимизация](docs/WORKFLOW_216_RU.md)

Содержимое выпуска проверяется по [SHA256SUMS.txt](SHA256SUMS.txt). Для ABI-проверок при пересборке нужен игровой `BTWmp-ClassicGrid.exe` из совместимой установки. Статус игрового прогона указан в [инструкции выпуска](INSTALL_216_RU.md).
