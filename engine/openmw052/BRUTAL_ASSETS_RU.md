# Анимации Brutal Morrowind 0.4.4 в контейнере BTW

Для полного набора нужен результат штатного импорта `recipe 45` из установленных Dark Messiah и Morrowind. В лаунчере Brutal 0.4.4 откройте «Dark Messiah», выполните импорт и возьмите путь из сообщения о готовности. В Windows стандартный путь к результату — `Документы\My Games\brutalmorrowind\dm-assets\45`. В папке результата находятся `dm-import-ready.json` и восемь каталогов `*-data`. [Выпуск Brutal Morrowind 0.4.4](https://github.com/incident201/brutal-morrowind/releases/tag/v0.4.4)

Скрипт `stage_brutal_assets.py` проверяет рецепт, комплектность импорта и ресурсы, по которым движок включает анимации Dark Messiah. Затем он собирает дерево `Data Files`, сохраняя относительные пути и очередность переопределений штатного загрузчика. В готовом Windows-архиве скрипт лежит рядом с папкой `update`.

```powershell
py -3 .\stage_brutal_assets.py "D:\BrutalMorrowind\dm-assets\45" "D:\BTW\brutal-update"
```

Для работы из исходников используйте `engine/openmw052/tools/stage_brutal_assets.py`. Чтобы выпустить анимации вместе с клиентом, положите собранную папку `Data Files` в `update` рядом с `BTWmp-ClassicGrid.exe` и `BTWCore.dll`. В Publisher 0.8.5 откройте «ZIP обновления», снимите флажок «Только ресурсы — всё в Data Files» и выберите `update` как папку с файлами обновления. Для выпуска одних анимаций выберите `brutal-update` в том же режиме.

| Часть импорта | Пути в контейнере | Содержимое |
| --- | --- | --- |
| `kick-data` | `Data Files/Animations/xbase_anim/brutal_kick.kf` и `Data Files/Animations/xbase_anim.1st/brutal_kick.kf` | Базовый пинок |
| `npc-data` | `Data Files/Animations/brutal_npc/` и `Data Files/Animations/brutal_npc_wounded/` | Стойки, атаки и реакции NPC, включая `brutal_hit.kf` |
| `firstperson-data` | `Data Files/Animations/brutal_fp/`, семейства `brutal_fp_*` и `Data Files/Meshes/brutal_fp/xbase_anim.1st.nif` | Руки, щит, клинки, посох, лук и метательное оружие, включая `brutal_blockhit1.kf`, с соответствующим скелетом |
| `effects-data` | `Data Files/Sound/`, `Data Files/Textures/` и остальные пути вывода | Звуки удара, экипировки и шагов, частицы и текстуры |
| `slide-data` | `Data Files/Animations/{brutal_fp,brutal_fp_shield,brutal_firstperson}/brutal_slide.kf` | Руки, щит и тело при подкате |
| `clinch-data` | `Data Files/Animations/brutal_fp/brutal_clinch*.kf`, клипы NPC в `Animations/brutal_npc/` и `Data Files/scripts/brutal_assets/clinch_head.lua` | Начало, победа и проигрыш клинча, кривая камеры |
| `body-data` | `Data Files/Animations/brutal_firstperson/`, `Data Files/Animations/brutal_beast_body/` и остальные пути вывода | Тело от первого лица, движение, прыжки и удары ногой, отдельные клипы для зверорас |
| `creature-data` | `Data Files/brutal/creature_rigs.txt` и остальные пути вывода | Физические скелеты существ |

Берите каталоги целиком. Сохраняйте пары `.kf` и `.yaml`, а также сгенерированные Lua, меши, текстуры и звуки. При старте Brutal проверяет `animations/brutal_npc/brutal_hit.kf`, `animations/brutal_fp/brutal_blockhit1.kf` и `sound/brutal_dm/armor_heavy_01.wav`. Если хотя бы одного из этих ресурсов нет, движок выбирает анимации Morrowind и отключает зависящие от Dark Messiah механики. В профиле Brutal переключатель `allowThirdPerson` также влияет на доступность пинка, клинча и ряда комбо. [Исходники импорта](https://github.com/incident201/brutal-morrowind/blob/344b50bcc63e32793aedf57af326fb068791ee66/tools/dm-import/dm_import.py) · [Условия включения](https://github.com/incident201/brutal-morrowind/blob/344b50bcc63e32793aedf57af326fb068791ee66/files/data-brutal/scripts/brutal_morrowind/settings.lua)

Движок подхватывает дополнительные группы анимаций при `[Game] use additional anim sources = true`. Это значение включено по умолчанию. Клиентские Lua Brutal входят в ресурсы движка и загружаются через `builtin.omwscripts`.
