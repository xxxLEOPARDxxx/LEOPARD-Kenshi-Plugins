UI Tweaks — доработки интерфейса, которых не сделать разметкой
Дерево исследований / Research tree

Вкладка «Изучение» открывается с деревом на всю рабочую область. «Дерево»
и «Список» переключают вид с сохранением категории и выбранной технологии.
В списке категории слева, технологии сгруппированы по уровню. В дереве
категории вверху, стрелки открывают остальные. «Все» показывает все ветки.

- Удерживайте ЛКМ на фоне или карточке, чтобы двигать дерево. Колесо
  меняет масштаб у курсора. «Вписать» центрирует схему и подбирает масштаб
  от 45 до 100%. Кнопка с процентом возвращает 100%.
- При сдвиге дерева карточки и линии перемещаются вместе. Связи между
  дальними колонками проходят в промежутках между рядами. Длинные названия
  переносятся, полный текст всегда доступен в карточке справа.
- Превью предметов у курсора действует только во вкладке «Ремесло».
  Новые миниатюры исследований загружаются по одной после перемещения.
  Уже загруженные в этой вкладке картинки используются повторно.
- «Уровни» показывает уровень на самих карточках дерева. «Миниатюры»
  переключает картинки результатов. Цвета поясняет легенда внизу.
- Наведите мышь для просмотра связей и сведений о технологии. Щёлкните
  ЛКМ, чтобы закрепить выбор. Под очередью справа прокручиваются стоимость,
  требования, результаты и описание. Нажмите на требуемую технологию
  для перехода к ней, в том числе в другой категории.
- Двойной щелчок или «В очередь» запрашивает доступное исследование.
  Для отмены и перестановки используйте очередь справа вверху.
- Технологии, доступные только по чертежам, исключены. Для возврата
  штатной вкладки отключите «Дерево исследований» в MCM. Настройка
  по умолчанию в разделе [Tweaks] файла INI - ResearchTree=1.

Research opens with a full-tab tree. Tree and List keep the category and
selected technology when switching views. List groups technologies by
tier and puts categories on the left. In Tree, use the arrows to browse
categories along the top. All shows every branch.

- Left-drag the background or a card to pan. Scroll to zoom at the cursor.
  Fit centres the tree at 45-100%. Click the percentage to reset to 100%.
- Cards and links move together when you pan. Links across multiple
  columns run between rows. Long titles wrap, with the full text in the
  right panel.
- Item previews at the pointer only appear in Crafting. New research
  thumbnails load one at a time after panning. Images already loaded
  while this tab is open are reused.
- Levels shows the tier on tree cards. Thumbnails toggles preview images.
  The legend at the bottom explains the five status colours.
- Hover to preview connections and details. Click to pin the selection.
  Scroll through costs, requirements, unlocks and the description below
  the queue. Click a prerequisite to find it, even in another category.
- Double-click or press Queue to request an available technology. Reorder
  and cancel in the usual queue at the top right.
- Blueprint-only technologies are excluded. Turn Research tree off in MCM
  to restore the original tab. The INI default is ResearchTree=1 in [Tweaks].

UI Tweaks 17 / Подготовленный выпуск / Prepared release

- Дерево и список исследований с общей очередью, масштабом, переходами
  по требованиям и карточкой технологии. См. руководство выше.
- Просмотр связей использует индекс текущего дерева. При движении камеры
  скрываются только те элементы, которые покинули область просмотра.
- Сведения о 128 последних слотах сохраняются в памяти до изменения
  размера файла или времени записи. При ошибке чтения индекса F9
  предлагает выбрать сейв вручную.

- Research tree and list with a shared queue, zoom controls, clickable
  prerequisites and a details panel. See the controls above.
- Hover uses the current tree's dependency index. Panning only hides
  elements that have just left the viewport.
- Metadata for up to 128 saves is reused while file size and modification
  time match. If the quicksave index is unreadable, F9 prompts you to
  load from the menu.

Новое меню сохранения и загрузки заменяет опцию снимков. Поиск, сортировка,
фильтр автосохранений, виртуальные папки и карточка справа. Прежние снимки
и настройки сохраняются. Повторное открытие того же окна больше не создаёт
дублирующиеся обработчики выбора строки. Выбранная строка выделена даже
после ухода курсора. Удалить выбранный сейв можно клавишей Del. Исправлено
наложение текста в окнах папок. Быстрые сохранения получили настраиваемый
лимит слотов. См. раздел 11.

New save and load menu replaces Save screenshots. Search, sort, filter
autosaves, group saves in virtual folders and see details on the right.
Existing screenshots and settings are kept. Reopening the same dialog no
longer registers duplicate selection handlers. Persistent row highlight,
Delete shortcut, readable folder dialogs and adjustable quicksave rotation.
See SAVE PREVIEWS below.

Prepared release 13 / Подготовленный выпуск 13 (2026-11-02)

English

- Save and load previews. Select an existing slot in Save Game or Load Game to see its screenshot below the window. Successful manual saves, quicksaves and autosaves capture the game with its HUD while excluding save/load and pause menus. Slots without an image show no preview frame.
- Stable, sharper previews. The dialog opens higher before selection and stays put when changing rows. Its full-width preview frame fits the complete image without cropping. New screenshots use filtered resizing and lossless PNG up to 1600x900; older JPEG previews remain readable.
- A taller save list. MCM offers Save/load window height from 100% to 160%, default 120%. It applies on the next opening and respects the screen and preview space.
- Optional language diagnostics. Language and translation-catalogue summaries follow this plugin's Detailed log setting, which is off by default.
- Useful errors remain visible. Translation loading and format errors are still reported with Detailed log disabled. Enabling the setting after loading reports the saved summary once without reloading translations.
- Clean update package. English, Russian and Simplified Chinese each use one compiled runtime catalogue. Personal settings and gameplay saves are preserved.

Русский

- Предпросмотр сохранений и загрузок. Выберите существующий слот в меню сохранения или загрузки, чтобы увидеть снимок под окном. Успешные ручные, быстрые и автоматические сохранения получают снимок игры с HUD, без меню сохранения, загрузки и паузы. У слотов без изображения рамка предпросмотра скрыта.
- Стабильный и чёткий снимок. Окно сразу открывается выше и не двигается при смене строки. Рамка идёт по ширине окна, изображение вписывается целиком без обрезки. Новые снимки используют качественное уменьшение и PNG без потерь до 1600x900; старые JPEG по-прежнему читаются.
- Более высокий список сейвов. В MCM настраивается высота окон сохранения и загрузки от 100% до 160%, по умолчанию 120%. Изменение применяется при следующем открытии с учётом экрана и места под снимок.
- Необязательная диагностика языка. Сводки языка и каталога переводов подчиняются настройке подробного журнала этого плагина, выключенной по умолчанию.
- Ошибки остаются видимыми. Ошибки загрузки и формата переводов записываются и при выключенном подробном журнале. Включение настройки после загрузки выводит сохранённую сводку один раз без перезагрузки переводов.
- Чистый пакет обновления. Английский, русский и упрощённый китайский используют по одному скомпилированному рабочему каталогу. Личные настройки и игровые сохранения сохраняются.

ИСТОРИЯ: ВЕРСИЯ 12 / VERSION 12 HISTORY

v12 - English
- Sequential squad trading. While trading with one squad member, right-click another portrait and choose Trade. When out of range, the character approaches normally and opens the requested inventory.
- Inventory click-through protection retained. Presses inside inventory and backpack windows cannot send the character to the ground beneath them. Portraits, their context menus and map commands remain available.

v12 - Русский
- Последовательный обмен между персонажами. Пока открыт обмен с одним союзником, можно выбрать «Обмен» у другого через ПКМ по портрету. Если расстояние велико, персонаж штатно подбегает и открывает нужный инвентарь.
- Защита от кликов сквозь инвентарь сохранена. Нажатия в окне инвентаря или рюкзака не отправляют персонажа в точку под окном. Приказы через портреты, их меню и карту остаются доступны.

ИСТОРИЯ: ВЕРСИЯ 11 (30.10.2026)

  * Совместимость с новой верхней строкой Organize the Trader:
    деньги торговца остаются слева, итог сделки — по центру.
    TraderMoneyCentre не перезаписывает разметку этой строки.
    Обычные денежные панели по-прежнему обрабатываются как раньше.
  * Отдельной настройки нет; личный UITweaks.ini сохраняется.
    Для загрузки новой DLL нужен перезапуск игры.
  * Технически пропускается только денежная панель с временной
    меткой LEOPARD_OTT_MoneyHeader. Метку ставит и снимает Organize
    the Trader, когда управляет своей строкой. Остальные окна и
    функция TraderMoneyCentre не отключаются.

VERSION 11 CHANGES (30 OCTOBER 2026)

  * Compatibility with Organize the Trader's custom header:
    trader money stays on the left and the deal in the centre.
    TraderMoneyCentre no longer overwrites this header layout.
    Ordinary money panels retain their previous behaviour.
  * No additional setting is required; UITweaks.ini is preserved.
    Restart the game to load the replacement DLL.
  * The guard applies only to a money panel bearing the temporary
    LEOPARD_OTT_MoneyHeader marker. Organize the Trader acquires and
    releases that marker while managing its custom header. Other
    windows and the TraderMoneyCentre feature remain active.

ИСТОРИЯ: ВЕРСИЯ 10 (30.10.2026)

  * SkipSameMoves теперь пропускает и повторную установку относительного
    размера обычного MyGUI::Widget, если штатное преобразование в
    пиксели даёт прежний IntSize. Игра обновляла так шесть полос
    состояния каждый кадр, заставляя MyGUI заново перестраивать
    неизменный интерфейс. Прежняя оптимизация одинаковых координат
    подписей над персонажами сохранена.
  * Перевод долей в пиксели выполняет сама MyGUI: округление, размеры
    родителя и видимой области не пересчитываются своей формулой.
    Проверка ограничена точным виджетом текущего setRealSize и только
    обычным Widget. Производные элементы и реальные изменения размера
    проходят штатным путём.
  * Явный setSize, в том числе обновление с тем же размером, сохраняет
    обычные уведомления. Временный маркер потребляется до callbacks,
    поэтому повторный вызов из обработчика не блокируется. Предыдущее
    состояние восстанавливается при выходе, включая исключения.
    Обрезка родителем и вложенные обновления не отключаются.
  * Настройка MCM «Пропуск неизменной геометрии» использует прежний
    ключ SkipSameMoves, по умолчанию включена и применяется на ходу.
    Новой личной настройки или ручного переноса INI не требуется.
    Enabled, ScrollDescription и RandomName по-прежнему требуют
    перезапуска и отмечены MCM_RESTART; остальные строки применяются
    сразу. Новая DLL загружается после перезапуска игры.
  * Это ограничение лишних обновлений интерфейса, а не изменение
    игровой симуляции. Диагностический пробник не входит в публичный
    пакет. Число пересборок и вершин MyGUI не является числом вызовов
    отрисовки GPU; README не обещает фиксированного прироста FPS.
  * Подробный журнал — последняя настройка MCM, выключен по умолчанию
    (Debug=0); ошибки пишутся всегда. Личный UITweaks.ini сохраняется.
    Переводы ru_RU/en_GB/zh_CN; в пакете .mo, .po остаются в исходниках.

VERSION 10 CHANGES (30 OCTOBER 2026)

  * SkipSameMoves now also skips repeated relative sizing of plain
    MyGUI::Widget objects when native conversion produces the same
    integer pixel size. The game did this for six status bars every
    frame, repeatedly rebuilding unchanged UI geometry. Existing
    unchanged-position filtering for overhead labels remains active.
  * MyGUI still performs relative-to-pixel conversion, retaining its
    rounding and parent/view dimensions. The guard is limited to the
    exact widget in the active setRealSize call and plain Widget type.
    Derived controls and actual pixel-size changes take the native path.
  * Explicit setSize refreshes, including same-size refreshes, retain
    normal notifications. The temporary marker is consumed before
    callbacks, so reentrant updates are preserved; previous state is
    restored on exit, including exceptions. Parent clipping and nested
    updates remain functional.
  * MCM's "Skip unchanged UI geometry" uses the existing SkipSameMoves
    key, defaults to on and applies immediately. There is no new personal
    setting or manual INI migration. Enabled, ScrollDescription and
    RandomName still require restart and are marked MCM_RESTART;
    other settings apply live. Restart to load the replacement DLL.
  * This reduces redundant UI updates without changing the simulation.
    The diagnostic probe is excluded from public packages. MyGUI
    rebuild/vertex counts are not GPU draw-call counts; no fixed FPS
    improvement is promised.
  * Detailed log is last in MCM and off by default (Debug=0); errors
    are always logged. Updates preserve UITweaks.ini. UI translations:
    ru_RU/en_GB/zh_CN; release .mo catalogs only, .po remains in source.

СПРАВОЧНИК И ИСТОРИЯ

Требуется RE_Kenshi.


ЧТО ДЕЛАЕТ

Всё ниже игра задаёт своим кодом, а не файлами разметки, поэтому ни один
мод на интерфейс этого не меняет. Каждая доработка включается и
выключается отдельно в UITweaks.ini.

1. Строки очередей исследований и ремесла выше.
   Игра даёт строке около 16 пикселей, и на русских шрифтах текст налезает
   сам на себя. Высота — QueueRowHeight (30).
   Значение 0 возвращает штатную высоту. Изменения требуют перезапуска.

2. Полоса в строке очереди — во всю рамку.
   Игра считает сто процентов полосы по ширине надписи со временем
   («2 hrs»), а не по рамке строки, поэтому заливка не доходила до конца.
   Плагин прячет игровую полосу и рисует свою, от чёрной линии рамки до
   чёрной линии. Отступ от края — QueueBarInset (5).

3. Прокрутка в описании на вкладках «Изучение» и «Ремесло».
   Длинное описание (у доспехов — полтора десятка строк) не влезало. У
   панели описания есть штатная прокрутка, игра её просто не включает.
   Плагин включает и держит ползунок на месте, когда описание обновляется.
   ScrollDescription (1).

4. Ячейки отрядов на вкладке «Отряды» выше.
   Портреты в ячейке были видны на полтора ряда. Теперь минимум
   SquadPortraitRows рядов (2), а при SquadAutoGrow=1 ячейки растут под
   самый большой отряд: добавился боец и нужен новый ряд — ячейки
   вырастут, ушёл — сожмутся обратно. Высота у всех ячеек одна (так
   устроен список игры), не больше шести рядов.

5. Полоса «Следующий уровень» в описании навыка.
   Игра делала её тонкой, заливка лежала поверх чёрной каймы, подпись —
   поверх полосы. Плагин делает рамку выше (ProgressBarPad), вписывает
   заливку внутрь каймы, ставит текст по середине (ProgressBarDrop,
   ProgressBarGrowUp) и сдвигает строки ниже, чтобы полоса на них не
   наезжала.

6. Отношение фракции у имени выбранного персонажа.
   В плашке над панелью выбранного после названия фракции - её отношение
   к вам, как в окне фракций игры: «Кочевники (+15)». Скобки серые,
   число зелёным - выше нуля, красным - от -10 и ниже (там уже
   нападают), между -10 и 0 - цветом надписи. Только у персонажей: у
   своих и у построек приписки нет. FactionRelation (1).
   По желанию - только пока зажата клавиша: FactionRelationKey (NONE -
   всегда; ALT, CTRL+B, ...).

7. Глаз на изученных чертежах - с 09.10.2026 в моде Item Markers (там все
   пометки на иконках вещей).

8. Иконка вещи в списке ремесла.
   Во вкладке «Ремесло» при наведении на строку списка «Предметы» у мыши
   появляется иконка вещи. Иконки игра рисует сама (папка data/icons:
   сначала с материалом рецепта, для оружия - с производителем игрока; у
   вещей с готовой картинкой - поле icon). Вещь, которой у вас ещё не
   было, рисуется один раз на лету. CraftIcon (1). Клавиша иконки -
   CraftIconKey (ALT): иконка видна, пока клавиша зажата; NONE - просто по
   наведению.
   В MCM есть кнопка «Нарисовать иконки всех вещей»: в загруженной игре
   рисует иконки всем вещам, у которых их ещё нет, по одной за кадр, ход -
   надписью вверху экрана. Рисунки остаются в data/icons. Вещи, которые
   игра создать не даёт (тренировочное оружие из мода), остаются без иконки.

9. Кнопка «Случайно» у имени в редакторе персонажа (v8, 18.10.2026).
   В окне редактора (новая игра, найм, хирург) справа от поля имени -
   кнопка: случайное имя из списков игры namesM.txt (мужские), namesF.txt
   (женские) и namesMF.txt (общие) - мужчине мужские и общие, женщине
   женские и общие, по полу персонажа в редакторе. Списки читаются тем же
   загрузчиком ресурсов, что у игры, поэтому мод, подменяющий их
   (Expanded Name Set и подобные), учитывается сам. Имя ставится в поле и
   применяется обработчиком самого окна (CharacterEditWindow::nameChanged)
   - так же, как при вводе с клавиатуры. Поле имени становится уже на
   ширину кнопки. RandomName (1), после изменения - перезапуск игры.

10. Сдвиг на то же место (v9, 22.10.2026).
   Игра каждый кадр зовёт Widget::setPosition для каждой подписи над
   персонажами (~150 раз за кадр), почти всегда с теми же координатами.
   MyGUI равенство не проверяет и каждый раз помечает слой Back на
   пересборку: все подписи пересобирались каждый кадр. Плагин пропускает
   такой вызов, когда место то же. SkipSameMoves (1), действует сразу.

11. Новое меню сохранения и загрузки.
   В MCM откройте «Сохранённые игры». Настройка заменяет прежнюю опцию
   снимков и сохраняет её значение (SavePreviews=1). Отключите её, чтобы
   вернуться к штатному меню и выключить создание снимков.
   Введите часть названия, фракции, места или папки для поиска. Нажмите
   заголовок столбца для сортировки, повторно - для обратного порядка.
   Сначала показаны свежие сохранения. Автосохранения можно скрыть.
   Выберите строку для просмотра данных и снимка справа. Двойной щелчок
   в окне загрузки загружает игру. Для нового сейва введите имя внизу.
   Подтверждение перезаписи, удаление одного выбранного слота, сброс позиции
   отряда и параметры импорта обрабатывает игра. Импорт доступен из главного меню.
   Нажмите «+ Новая папка», чтобы создать группу. Выбирайте группы через
   «Все сохранения». Поставьте галочки у нужных строк и нажмите «Переместить...».
   Вариант «Без папки» снимает привязку. Папки виртуальные, пути файлов
   не меняются. Перезапись слота сохраняет его привязку.
   Снимки игры с интерфейсом создаются при ручном, быстром и автоматическом
   сохранении без меню паузы и сохранения. Старые сейвы без снимка работают.
   Клавиша Del после щелчка по строке и красная кнопка «Удалить» открывают
   обычный запрос подтверждения. В полях ввода Del редактирует текст.
   «Слоты быстрых сохранений» (QuickSaveSlots, 1-50, по умолчанию 10)
   работает отдельно от оформления меню. При 1 действуют штатные F5 и F9.
   При 2-50 кнопка быстрого сохранения заполняет quicksave1, quicksave2 и
   следующие номера. При заполнении перезаписывается самый старый из них.
   Занятые вручную номера пропускаются. Быстрая загрузка выбирает последний
   быстрый сейв. Уменьшение лимита не удаляет уже созданные сейвы.
   Высота окна (100-160%, исходно 120%) применяется при следующем открытии.
   На маленьком экране или с несовместимой разметкой остаётся штатный список.


С КАКИМ ИНТЕРФЕЙСОМ РАБОТАЕТ

С любым: с ванильным и с любым модом на интерфейс. Плагин не заменяет ни
одного файла разметки или скина — он правит размеры виджетов, которые
игра строит сама, прямо во время игры.

Оговорки:

  * пункты 1, 3, 4 и 5 от разметки не зависят вовсе;
  * пункт 2 находит в строке очереди надписи ItemValue и полосу Progress
    по их именам из ванильной разметки. Если мод на интерфейс их
    переименует, плагин эту строку просто не тронет — полоса останется
    игровой;
  * отступы заливки (пункты 2 и 5) подогнаны под рамку ванильного скина
    Kenshi_Button1 — у неё кайма в шесть пикселей. Если мод на интерфейс
    рисует рамку иначе, подгоните QueueBarInset и ProgressBarPad в ini.

Правки разметки мода «Russian Dark UI simplistic» (ширина колонок, место
под кнопкой удаления в очереди и т.п.) — не часть плагина: они лежат в
самом моде интерфейса.


НАГРУЗКА

Каждый кадр плагин обходит окна интерфейса и ищет очереди, ячейки
отрядов и панели описания — игра переписывает их размеры постоянно.
Скрытые окна он пропускает целиком: их не видно, и правка им не нужна.
Открытое окно поправляется в том же кадре или в следующем.

Снимки сохранений не сканируют дерево интерфейса или каталоги сейвов
каждый кадр. Читается только выбранный файл; в памяти — одна GPU-миниатюра.
Захват — один раз на принятый запрос сохранения, не более 8 294 400 пикселей
(бюджет 3840×2160). Кадры большего размера пропускаются с записью ошибки.
На CPU снимок уменьшается до 1600×900 без растяжения, с фильтрацией WIC Fant;
один фоновый поток кодирует PNG без потерь и записывает файл, очередь не растёт.
Подробности — ниже.

SAVE PREVIEWS / ТЕХНИЧЕСКИЙ СПРАВОЧНИК

  SavePreviews=1: New save and load menu. The MCM switch replaces Save
  screenshots and keeps its value. Search names, factions, locations and folder
  names. Click a heading to sort, then click again to reverse. Date starts with
  the newest save. Hide autosaves only affects the displayed list.
  Select a row for a screenshot and details. Double-click to load. Enter a
  name in Save Game to create a save. Original confirmation dialogs, squad
  reset and import options remain in Kenshi. Import is available from the
  title screen. Delete works on one selected save at a time.
  Click + New folder to create a group. Use All saves to browse groups.
  Tick several rows, then Move to assign a group or No folder to ungroup.
  Groups use the full slot path, so overwriting a slot keeps its group.
  The private catalog %LOCALAPPDATA%\Kenshi\UITweaks-save-folders.txt
  is separate from the saves. Moving rows never relocates save files.
  Visible rows are reused. Only a background reader inspects quick.save for
  optional table data. Missing metadata does not prevent native selection.
  Delete on a focused row and the red Delete button request the same
  native confirmation. Delete in a text field only edits its contents.
  QuickSaveSlots=10 (1-50) is independent of the menu option. Use 1 for
  native quicksave and quickload. Otherwise quicksave1, quicksave2 etc.
  rotate oldest first. Manual names are skipped. Quickload includes the
  latest numbered save even after shrinking the pool. Extra files remain.
  UITweaks-quicksaves.bin in the active save root indexes successfully
  completed slots by number, size, last-write time and sequence. Back it up
  with saves to retain ownership. Losing it keeps numbered saves available
  for manual load, but the plugin will treat those names as occupied.
  SaveDialogHeightPercent=120 (100-160) applies on next open. At 120 the
  new dialog uses about 5/6 of screen height. Small screens or unsupported
  layouts keep the native list and separate preview. With SavePreviews off,
  100 restores the original window height.

  uitweaks-preview.bin is an optional, separately owned file inside the exact
  save directory. It contains a 40-byte versioned header and a lossless PNG (up to
  1600x900, at most 6 MiB). Old version-1 JPEG sidecars remain readable. The header
  binds the image to quick.save's size and last-write
  time. A stale image after an overwrite is ignored. Copying the complete save
  with preserved quick.save timestamps carries the preview; a missing image does
  not affect loading. External edits deliberately preserving both size and time
  cannot be detected by this lightweight revision stamp.

  Capture reads the current game's backbuffer after HUD drawing, never the
  desktop or undefined old swapchain contents. Only the backend's main
  IRenderTarget is accepted; GUI RTTs and title screens are excluded.
  With no menu open, a single normal GUI pass is captured. If a save/load/pause
  modal is visible, one bounded private GPU scene backup precedes an extra HUD
  draw with only modal draw alpha masked. Native alpha traversal includes
  private skin children and InheritsAlpha=false descendants. Exact own alphas,
  GPU scene pixels and OM render-target bindings are restored before the normal
  full GUI pass for presentation. Widget visibility and input focus are untouched;
  no masked frame is presented. The backup exists for one accepted save only,
  capped at 64 MiB including sample count; no continuous image cache is kept.
  SaveFileSystem::saveGame only accepts the request: commit
  additionally requires COMPLETE and an empty failedToCopyError, inspected before
  native sync clears it, and the same actual save path. Load/new game, disabling
  the option and world/renderer changes invalidate pending work.

  Worker data is owned BGR bytes, a path, revision and synchronization state.
  It never receives game, MyGUI or Ogre objects. Before atomic replacement it
  rechecks the native main-file revision and cancellation. Only one writer and
  one pending capture exist. GUI textures upload through Ogre blitFromMemory,
  which handles driver row pitch. No per-frame INI reads, decode or save scans.

  ForgottenGUI::shutDown releases the owned panel, texture and widget-unlink
  registrations before the native manager dies; registrations can be rebuilt
  after GUI recreation. Ogre::Root::shutdown cancels and waits up to five seconds
  for the CPU worker, outside DllMain. A timed-out job remains bounded and owned
  until process exit; it cannot access engine objects. No thread is terminated.

  Ошибки захвата/формата/записи видны всегда. Успешные снимки и запись файла —
  только при Debug=1. Журнал по умолчанию выключен и остаётся последним в MCM.
  Рабочие INI и сейвы разработчика не включаются в пакет. При отключении функции
  уже записанные файлы не удаляются: их можно удалить отдельно без ущерба сейву.

  Offline tests cover revision gating, copy errors cleared by native sync,
  refused saves, load/new cancellation, writer cancellation/atomic replacement,
  WIC round trips and malformed inputs, size bounds and aspect-preserving layout.
  Native save/selection/target ABI was audited read-only in Steam 1.0.65 with the
  installed KenshiLib 0.5. Runtime manual/quicksave/rolling-autosave, both Load
  contexts, vanilla/Dark UI, FPS and long-run memory measurements remain required
  before declaring the new feature accepted in game. Offline tests do not prove
  freedom from every possible driver leak or universal UI compatibility.


НАСТРОЙКИ В ИГРЕ

Если установлен мод ModConfigMenu, все настройки есть прямо в игре:
окно «Настройки», вкладка MCM, страница «UI Tweaks». У каждой строки
подсказка внизу окна, изменения сразу пишутся в ini и применяются.
После перезапуска игры действуют «Включено», полоса прокрутки описаний
и кнопка случайного имени — эти строки помечены звёздочкой (*).


НАСТРОЙКИ

UITweaks.ini рядом с DLL, читается при запуске игры; из вкладки
MCM — сразу. Если файла нет,
плагин создаст его сам с настройками по умолчанию.

ПЕРЕИМЕНОВАНИЕ

До 11.10.2026 мод назывался Dark Ui Tweaks (папка и файлы DarkUiTweaks):
название сбивало с толку - мод работает с любым интерфейсом, не только с
Dark UI. После обновления включите UI Tweaks в списке модов заново. Если
ставили вручную - удалите старую папку DarkUiTweaks: два плагина сразу
не нужны (новый, увидев старый, сам выключится и напишет об этом в
журнал). Настройки переносятся сами: при первом запуске UI Tweaks берёт
их из DarkUiTweaks.ini.


ФАЙЛ НАСТРОЕК И ОБНОВЛЕНИЯ МОДА

UITweaks.ini — ваши настройки: обновление мода его не трогает.
В моде лежит UITweaks.defaults.ini — значения по умолчанию с пояснениями.
Нет UITweaks.ini — плагин при запуске сделает его копией defaults.
Появились в обновлении новые настройки — плагин допишет их в ваш файл
со значениями по умолчанию, остальное оставит как было.

ИЗМЕНЕНИЯ 15.10.2026

- Деньги торговца по центру окна (`TraderMoneyCentre`, MCM «Окно торговца»). Только в окне торговца (опознание по именам разметки, как в Organize-the-Trader) и только когда плашка денег шириной почти во всё окно (Dark UI) - ванильное окно не трогается. Строка денег растягивается на ширину блока, правый край надписи суммы - центр окна плюс половина текста. Сама разметка Dark UI правится скриптом D:\DEV\Kenshi\fix_darkui_tradermoney.py (плашка и блок растягиваются с окном).

ИЗМЕНЕНИЯ 16.10.2026

- ПКМ сквозь окно торговли (исправление, без настройки). На паузе в торговле щелчок ПКМ по окну уходил и в мир, и после закрытия окна персонаж бежал в эту точку. Журнал показал: приказ «идти» (addOrderSelectedCharacters, task 29) приходит не в момент щелчка, а после закрытия окна - сериями по ~30 кадров, курсор уже в мире: игра доигрывает нажатие ПКМ, запомненное при открытом окне. Правило: нажатие ПКМ над окном инвентаря (открыто окно инвентаря или торговли и у курсора фокус мыши MyGUI) - «чужое», приказы игрока (addOrderSelectedCharacters, newPlayerTaskSelectedCharacters, updateLastMoveWaypointSelectedCharacters, playerMove, Character::playerMoveOrderDefault) отбрасываются, пока ПКМ не нажмут снова над миром. Нажатие ловится по переходу кнопки (GetAsyncKeyState, с учётом обмена кнопок) каждый кадр и в самих хуках. В журнал - одна строка на серию.
- Итог разбора (16.10.2026, журнал с диагностикой): виновник - Character::playerMoveOrderDefault. Его зовут прямо при ОТПУСКАНИИ ПКМ над содержимым рюкзака своего персонажа (backpack_content) в окне торговли, на паузе: игра считает, что курсор над миром. Пауза держит персонажа, после закрытия окна он бежит. Перехват этой функции отбрасывает приказ (7 из 7 в пробе, баг не повторился). В строке журнала об отброшенном приказе - откуда он пришёл (модуль и смещение), чтобы понять, игра это или мод.
- Ревью: «над интерфейсом» - только при открытом окне инвентаря и с фокусом мыши на элементе. Шире нельзя: ПКМ по большой карте тоже приказ идти, а с открытым инвентарём можно водить персонажей по миру. Перебор всех окон в поисках окна торговца убран (в торговле открыты три окна инвентаря, фокус на элементе есть всегда).

ИЗМЕНЕНИЯ 21.10.2026 (v9)

- Журнал вкладки «Диалоги» (MessagesTextBox) на тёмном интерфейсе: игра пишет реплики NPC с зашитым в код тегом #000000; при палитре из мода на интерфейс (GameTheme::PaletteFromMod) тег заменяется на #a0a0a0. Перебор - только когда текст журнала изменился (длина), прокрутка сохраняется. На ванильном пергаменте не трогается.

- Сдвиг на то же место (SkipSameMoves, MCM «Производительность»): перехват MyGUI Widget::setPosition(IntPoint) и setPosition(int,int) - вызов пропускается, если место не изменилось. Замер пробой LayerProbe (MyGUI LayerNode::outOfDate, кто помечает слой): слой Back - 156 пометок и 80 пересобранных пачек за кадр, все от игры через setPosition подписей над персонажами; после правки - 1-3 пачки (только то, что действительно сдвинулось).
- Важно: setPosition(IntPoint) - виртуальная из ICroppedRectangle, this в ней - ICroppedRectangle* (Widget+8). Первая сборка принимала его за Widget* и читала место со сдвигом: подписи всё равно пересобирались, а изредка совпавший мусор пропускал нужный сдвиг - пропадали портреты во вкладке «Отряды». Исправлено до выпуска.

30.10.2026, v10: оптимизация повторных размеров интерфейса
- SkipSameMoves теперь включает проверенный путь относительных размеров
  обычных Widget: штатная MyGUI переводит доли в пиксели, затем одинаковый
  размер отсекается. Это убирает повторную перестройку скинов полос состояния.
- Изменение пиксельного размера выполняется как обычно. Производные элементы,
  явные setSize-обновления и обновления из callbacks не блокируются.
- Маркер существует только на время вызова, привязан к конкретному элементу
  и очищается до callbacks; сохранение состояния и потоки рендера не меняются.
- Оптимизация действует вместе с существующим SkipSameMoves; настройка
  применяется на ходу. Сама новая DLL загружается после перезапуска игры.


Localization diagnostics / Журнал локализации (2026-11-01)
Locale and catalogue-size summaries are written only while this plugin's Detailed log is enabled. Enabling it after translations have loaded reports the existing catalogue once. Loading/format errors remain visible with detailed logging off.
Сводка языка и числа переводов записывается только при включённом подробном журнале этого плагина. Включение журнала после загрузки переводов выводит сводку существующего каталога один раз. Ошибки загрузки и формата видны и при выключенном подробном журнале.

Release 14 / Выпуск 14

English

- Reduced startup work for crafting-window handling, tooltip updates, and inventory and interface events.

Русский

- Ускорена стартовая настройка обработки окон ремесла, подсказок и событий интерфейса и инвентаря.


Release 15 / Выпуск 15

English

- At the default row height, research and crafting queues line up as soon as you open them after loading a save.
- Both queues use matching square remove buttons, and labels fit inside their frames.
- Queue row height now takes effect after a restart. Setting it to 0 safely restores the game’s default height.

Русский

- При стандартной высоте строки очередей исследований и ремесла выровнены уже при первом открытии после загрузки сохранения.
- Кнопки удаления в обеих очередях одинаковые и квадратные, а подписи помещаются внутри рамок.
- Изменение высоты строк применяется после перезапуска. Значение 0 безопасно возвращает штатную высоту.

Release 16 / Выпуск 16

English

- UI Tweaks refreshes interface fonts after changes to the game’s font size, including when Mod Config Menu is absent.

Русский

- UI Tweaks обновляет шрифты интерфейса после изменения их размера в игре. Это работает и без Mod Config Menu.
