# Дорожная карта ObjectInfo

## Цель
Сделать ObjectInfo стабильной DLL для RA2:YR, которая показывает информацию об объектах и не ломается при совместной загрузке с Phobos, Ares и другими модами.

## Этап 0. Подготовка
- [x] Зафиксировать целевой бинарь: `gamemd.exe` 1.001 (YR). Проверять все адреса под него.
- [x] Добавить в репозиторий ссылки на источники: YRpp, RA2YR_ReSource, ra2-decomp, YR-Hook-Encyclopedia.
- [x] Проверить, что проект собирается в Debug и Release без предупреждений.

## Этап 1. Поля и типы объектов
- [ ] Взять описания классов из YRpp как основной источник. (ручная работа с внешними источниками)
- [ ] Сверить смещения с RA2YR_ReSource (`src/object/object.hpp`, `src/object/abstract.hpp`). (ручная работа с внешними источниками)
- [ ] Сверить структуры с ra2-decomp (`include/object.h`, `include/techno.h`, `include/abstype.h`, `include/objtype.h`, `include/techtype.h`). (ручная работа с внешними источниками)
- [ ] Проверить адреса через `manifest.csv` из ra2-decomp. (ручная работа с внешними источниками)
- [ ] Сформировать список полей для панели: `Health`, `EstimatedHealth`, `Owner`, `Ammo`, `Veterancy`, `CloakState`, `Disguised`, `MindControlledBy`, `Passengers`, `Transporter`, `HasTurret`, `GetWeapon`, `IniName`, `UINameLabel`, `UIName`, `GivenName`. (ручная работа с внешними источниками)
- [ ] Добавить проверку порогов цвета здоровья через `Get_Health_Ratio`, `GetHealthStatus`, `Is_Red_HP`, `Is_Yellow_HP`, `Is_Green_HP`. (ручная работа с внешними источниками)

## Этап 2. Хуки и адреса
- [x] Проверить каждый используемый адрес в YR-Hook-Encyclopedia.
- [x] Убедиться, что размер stolen bytes совпадает с реестром (например, `0x5` для `0x6F4500`, `0x5` для `0x6F9E50`, `0x6` для `0x702050`).
- [x] Проверить конфликты адресов в `registry/conflicts.md`.
- [ ] Использовать `phobos_hooks.tsv` из ra2-reverse-AI как список точек, где моды уже влезают в объектные методы. (ручная работа с внешними источниками)
- [ ] Добавить хуки для отрисовки поверх объектов: `ObjectClass_DrawIfVisible` `0x5F4B3E`, `TechnoClass_DrawExtras` `0x6F5190`. (ручная работа с внешними источниками)

## Этап 3. Отображение информации
- [ ] Использовать паттерн `TechnoExt::GetValuesForDisplay` из Phobos как образец. (ручная работа с внешними источниками)
- [ ] Показывать `UIName` при наличии, иначе `IniName`. (ручная работа с внешними источниками)
- [ ] Добавить отображение здоровья, владельца, боеприпасов, ветеранства, маскировки, пассажиров. (ручная работа с внешними источниками)
- [ ] Проверить визуальную совместимость с Phobos (цвет/прозрачность фона, ширина, лимит символов). (ручная проверка в игре)

## Этап 4. Совместимость и загрузка
- [x] Ориентироваться на SyringeEx v0.1.0.2+.
- [x] Проверить, что DLL грузится через `DEFINE_HOOK` и экспорт `extern "C" __declspec(dllexport) DWORD __cdecl Name(REGISTERS* R)`.
- [x] Добавить `declhost(exename, checksum)` для версионной привязки.
- [x] Проверить feature flags: `SyringeFeatures::ESPModification`, `ZFPreservation`, `ReladdrInstructionFixup`.
- [x] Не грузить вместе с Ares/Phobos/Kratos/DynamicPatcher (ограничение YRDict).

## Этап 5. Отладка и тестирование
- [x] Использовать `syringe.log` для отладки.
- [x] Проверять флаги `--detach`, `--nodetach`, `--nowait`.
- [ ] Добавить тесты для новых полей и хуков. (не применимо до появления новых полей и хуков)
- [ ] Провести ручную проверку по `docs/manual-check.md`. (ручная проверка в игре)

## Этап 6. Документация
- [x] Обновить `Readme.md` с новыми источниками.
- [ ] Добавить в `CHANGELOG.md` записи о новых полях и хуках. (не применимо до появления новых полей и хуков)
- [x] Документировать ограничения и известные проблемы.

## Аудит (Senior Architect + QA Lead)

### Краткое резюме
- Оценка: 8/10.
- Сильные стороны: engine-free заголовки, 273 проверка, CI с ASan, чистая сборка, документация.
- Главные риски: нулевые указатели в хуках и отрисовке, глобальное состояние, крупные файлы, тесты только helper-ов.

### Критические (High)
- `src/TriggerDebug.cpp`, хук `0x7265D1` (`TriggerClass_FireActions`): нет проверки `pTrigger` на null перед `TriggerStore.Get(pTrigger)` и чтением `pTrigger->Type`.
- `src/TriggerDebug.cpp`, `DrawTriggerDebug`: уничтоженный триггер с `ext.Type == nullptr` приводит к разыменованию в `row.id = ext.Type->get_ID()`.
- `src/ObjectInfo.cpp`, `PrintCommonTechnoInfo`: `pType` используется без проверки на null (`pType->UINameLabel`, `pType->ID` и др.).
- `src/ObjectInfo.cpp`, `buildingFields`: `pBuilding->Type` используется без проверки на null перед доступом к `Upgrades`.
- `src/DisplayList.h`, `ObjectInfoDisplay::GetList`: при непустом `DisplayLists` и выходе `DisplayListIndex` за пределы возможен выход за границы.

### Улучшения (Medium/Low)
- `src/Common.h`: слишком большой заголовок, смешивает типы, утилиты и шаблоны; разбить по модулям.
- `src/ObjectInfo.cpp`: большой файл с вложенными лямбдами; вынести `footFields` и `buildingFields` в отдельные функции.
- `src/TriggerRowText.h`: `std::string_view` из `row.id`/`row.name` может указывать на null; добавить проверку.
- `src/AITriggerDebug.cpp`: маркировка `DrawTextInColumn` может не выполняться при больших ширинах текста; проверить границы.
- Тесты: нет проверок null-безопасности для `TriggerRowText` и `ObjectInfoDisplay::GetList`.
- Документация: не описаны ограничения совместной загрузки с Ares/Phobos.

### План действий
1. [x] Добавить null-проверки в хуки и отрисовку (High).
2. [x] Добавить проверку границ в `ObjectInfoDisplay::GetList` (High).
3. [x] Разбить `Common.h` и `ObjectInfo.cpp` на модули (Medium).
4. [x] Добавить тесты для null-безопасности и границ (Medium).
5. [x] Обновить документацию по совместимости (Low).

## Проверка адресов хуков (YR-Hook-Encyclopedia)

Проверены адреса из `src/TriggerDebug.cpp` и `src/ObjectInfoOverlay.cpp`.

| Адрес | В энциклопедии | Имя | Stolen bytes у нас | Stolen bytes в реестре | Конфликт |
|---|---|---|---|---|---|
| 0x4F4583 | Да | GScreenClass_DrawOnTop_TheDarkSideOfTheMoon | 6 | 0x6 | Да: Ares, Kratos, Phobos |
| 0x6851F0 | Да | Scenario_ClearClasses_Start (Kratos) | 6 | 0x6 | Нет |
| 0x7264C0 | Да (PR) | TriggerClass_RegisterEvent_ForceSequentialEvents (Phobos PR#1989) | 7 | 0x0 | Нет; наш хук обычный, реестр использует полную замену функции |
| 0x692F85 | Нет | — | 7 | — | Нет данных; рядом CnCNet-Spawner 0x692E34 |
| 0x69300B | Нет | — | 6 | — | Нет данных; рядом CnCNet-Spawner 0x692E34 |
| 0x6931A5 | Нет | — | 6 | — | Нет данных; рядом CnCNet-Spawner 0x692E34 |
| 0x693268 | Нет | — | 5 | — | Нет данных; рядом CnCNet-Spawner 0x692E34 |
| 0x726564 | Нет | — | 6 | — | Нет данных; рядом Phobos 0x726577 (0x7) |
| 0x7265D1 | Нет | — | 5 | — | Нет данных; рядом Phobos PR 0x7265F7 (0x6) |
| 0x726720 | Нет | — | 7 | — | Нет данных; рядом Phobos PR 0x726727 (0x5) |

Несовпадение `0x7264C0` (7 vs 0) объясняется: наш хук обычный, а запись в реестре относится к полной замене функции через `DEFINE_FUNCTION_JUMP`.

### Оставшаяся неопределённость
- `0x6851F0`: размер 6 подтверждён по `gamemd.exe` 1.001: `a1 30 b2 a8 00` (5 байт) + `53` (1 байт).
- Незарегистрированные адреса (`0x692F85`, `0x69300B`, `0x6931A5`, `0x693268`, `0x726564`, `0x7265D1`, `0x726720`) не имеют записей в реестре; их размеры взяты из ObjectInfo и могут конфликтовать с неизвестными модами.
- `0x7264C0` остаётся обычным хуком на 7 байт; совместная загрузка с Phobos по этому адресу не проверялась.

## Критерии готовности
- [x] Сборка Debug и Release без предупреждений.
- [x] Все тесты проходят.
- [ ] Ручная проверка в игре пройдена. (ручная проверка в игре)
- [x] Документация актуальна.
- [x] Нулевые указатели в хуках и отрисовке устранены.
- [x] Границы массивов проверены.

## Следующие шаги (предложенные)
- [ ] Ручная проверка в игре по `docs/manual-check.md`.
- [x] Тесты null-безопасности и границ для `TriggerRowText` и `ObjectInfoDisplay::GetList`.
- [x] Fuzzing для `Format`, `AppendFormat` и `TextFormat.h`.
- [ ] Перенос большей части логики из `AITriggerDebug.cpp` в тестируемые заголовки.
- [x] CI-этап с OpenCppCoverage и порогом покрытия.
- [ ] Проверка совместимости с Ares/Phobos и документация конфликтов адресов.
- [ ] Разбиение `Common.h` и `ObjectInfo.cpp` на модули.
- [x] Golden-тесты для текста строк триггеров.
- Примечание: полный текст строки AI trigger зависит от объектов движка и не проверяется в engine-free наборе тестов; тестируется только текст колонки Condition.
- [x] Статический анализ (clang-tidy) в CI.
- [x] Проверка версии `gamemd.exe` при загрузке DLL (PE timestamp 0x3BDF544E; опубликованный checksum/version resource недоступны, проверка безопасна под loader lock).

## Совместимость с Ares/Phobos

Известные конфликты адресов хуков описаны в `docs/compatibility.md`.
ObjectInfo не должен загружаться вместе с Ares, Phobos, Kratos или DynamicPatcher.

## Оставшееся
- Обратный инжиниринг полей и хуков: ручная работа с YRpp, RA2YR_ReSource, ra2-decomp и другими источниками.
- Новые хуки отрисовки и отображение новых полей: не реализованы.
- Визуальная совместимость с Phobos: ручная проверка в игре.
- Ручная проверка по `docs/manual-check.md`: не выполнена, так как игра недоступна в этом окружении.
- Тесты и записи в `CHANGELOG.md` для новых полей и хуков: не применимы до появления таких полей и хуков.