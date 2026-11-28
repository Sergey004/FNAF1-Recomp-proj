# FNAF-Recomp-FontPack 1.0 — стартовый набор

Это архив с реальными TTF/OTF-файлами, лицензиями и CSV-маппингом для шрифтов из извлечённого Clickteam registry.

## Важно

- Проприетарные Microsoft / Monotype / Adobe файлы сюда не включены.
- Не все замены метрически совместимы. Статус каждой пары указан в `FONT-MAPPING.csv`.
- В Recomp сохраняй исходное имя гарнитуры, размер, стиль, выравнивание и layout metadata. Подменяй только физический font asset.
- Генерация glyph atlas сама по себе не отменяет лицензию на исходный font software.
- Перед принятием замены сравни скриншоты в исходном разрешении игры: ширины, baseline, line-height, kerning и переносы.

## Структура

- `Fonts/Metric` — Liberation Sans / Serif / Mono / Sans Narrow.
- `Fonts/General` — DejaVu и Noto: sans, serif и mono.
- `Fonts/Display` — EB Garamond, Cinzel и Cinzel Decorative.
- `Fonts/Script` — Comic Neue и Lobster Two.
- `Fonts/Extras` — Roboto, Lato и PT Sans Narrow.
- `Licenses` — тексты лицензий и copyright notices.
- `FONT-MAPPING.csv` — исходное имя, частота использования, выбранная замена и степень сходства.
- `Tools/Get-OptionalFonts.ps1` — скачивает дополнительные Open Metric Fonts и OCR-A на машине с интернетом.

## Что не включено

- OCR A Extended / OCR A Std: скачиваются скриптом из Tsukurimashou Project; их страница разрешает коммерческое использование.
- LCD Solid: не включён, потому что точная лицензия именно той бинарной версии не установлена.
- 5 Computers In Love: автор указывает personal + commercial use, но это само по себе не подтверждает право перепубликовывать бинарник в этом паке.
- Оригинальные проприетарные Microsoft / Monotype / Adobe гарнитуры не включены.

Запускай `Tools/Get-OptionalFonts.ps1` в PowerShell на Windows с доступом в интернет. Скрипт сохраняет архивы в `Optional-Upstream`. Лицензии из скачанных архивов нужно сохранить.

В исходной таблице перечислено 28 названий, хотя заголовок говорит о 29 уникальных лицах. В CSV оставлен placeholder для неназванной гарнитуры, а не выдумано название.
