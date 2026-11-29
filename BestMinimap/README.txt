BEST MINIMAP (QoL)

Миникарта в углу экрана. Требуется RE_Kenshi.


ЧТО ПОКАЗЫВАЕТ

  * Картинку карты игры - ту же, что на большой карте. Моды на карту
    (другая картинка, другая раскраска) подхватываются сами.
  * Персонажей рядом точками: ваш отряд, союзников, нейтралов, врагов,
    животных. Выделенные - крупнее и с белой обводкой. Мёртвые - по желанию,
    блёкло.
  * Метки мода Map-markers (из текущего сохранения) и цели WantedMap.
    Метки за пределами обзора прижимаются к краю и показывают направление.
  * Стрелку в центре: куда смотрит камера. Цвет и размер настраиваются отдельно;
    размер задаётся числом от 4 до 64 пикселей и не зависит от меток.
  * Границу камеры: пунктир или сплошная линия, с цветом и толщиной 1-8 пкс.
    Дальность 0 берётся из проверенного ограничения игры, а не из старого
    максимального расстояния. Высота и рельеф могут уменьшать реальную
    досягаемость относительно проекции на карту. Неизвестные изменения
    камеры требуют ручного расстояния.
  * Тревогу: если персонажа вашей фракции атакуют - пульсирующее кольцо
    на месте атаки (за краем обзора - у края), мигающая рамка и строка в
    сообщениях игры.
  * Поселения и места большой карты (только открытые): значок как на
    большой карте игры (из её интерфейса и модов на интерфейс) или ромб
    (цвет - по отношениям фракции), название, тонкий круг радиуса.
    Подсказка при наведении: фракция и отношения.
  * Носики у точек - куда смотрит персонаж; названия отрядов; награду за
    голову (золотое кольцо и сумма).
  * ПКМ по миникарте - выделенные идут в эту точку (зелёный флажок).
  * Двойной щелчок по миникарте - камера переносится в эту точку, если игра пускает
    её так далеко от ваших персонажей (до линии предела камеры). Камера,
    следившая за персонажем, перестаёт за ним следить.
  * Необязательную панель под картой: масштаб в процентах, координаты
    центра X/Z в метрах, курс камеры и местное время компьютера. Каждое
    поле включается отдельно в MCM; все выключены - панель скрыта.

Цвета точек по умолчанию - «auto»: тот же цвет, которым игра отмечает
персонажа на большой карте. Каждой категории можно задать свой.


УПРАВЛЕНИЕ

  CTRL+M            показать / скрыть
  =  /  -           приблизить / отдалить (удержание - повтор)
  CTRL+=  /  CTRL+- больше / меньше сама миникарта
  колесо мыши       над миникартой - масштаб (до всей карты)
  правая кнопка     над миникартой - выделенные идут туда
  двойной щелчок    по миникарте - камера туда (в пределах дальности)
  CTRL+колесо       над миникартой - размер
  левая кнопка      тащить миникарту (если не закреплена)

Клавиши, форма (круг, квадрат, прямоугольник), рамка, поворот за камерой,
кого показывать и цвета - во вкладке «Моды» окна «Настройки» игры (нужен
ModConfigMenu) или в BestMinimap.ini. Место, размер и масштаб запоминаются.

Пока открыта большая карта или спрятан интерфейс игры (F7), миникарта
спрятана.


WANTEDMAP И MAP-MARKERS

Оба мода необязательны: нет мода - нет и его меток, остальное работает.

Цели WantedMap ищет, пока открыта большая карта (чтобы не тратить на это
каждый кадр). Поэтому на миникарте они - «на момент последнего взгляда на
карту»: открыл карту - метки освежились. Нужна версия WantedMap с
WantedMap_GetMarkers (из этого же набора).


ЕСЛИ ЧТО-ТО НЕ ТАК

  * Нет фона, только точки на тёмном - картинку карты прочитать не вышло;
    в RE_Kenshi_log.txt строка «BestMinimap: could not read the map picture».
  * Синий песок вместо жёлтого - SwapRedBlue=1.
  * Точки сдвинуты относительно карты - пришлите строку «map calibrated» из
    RE_Kenshi_log.txt (Debug=1 не нужен, она пишется всегда).
  * Игра тормозит с миникартой - Debug=1 («Подробный журнал»): раз в 5 с
    в RE_Kenshi_log.txt строка «BestMinimap: render ... ms» - сколько
    времени уходит на каждую часть. Пришлите её.


КАК УСТРОЕНО

Миникарта - своя текстура MyGUI, которую плагин заполняет сам: кусок
картинки карты вокруг центра, с поворотом, маской формы, рамкой и точками.
Никаких шейдеров - работает с любым рендером игры. Картинка карты один раз
читается в память (уменьшенная до MaxSourceSize), дальше - 20 раз в секунду
(UpdateFps) перерисовка. Пиксели считает отдельный поток; основной поток
игры только собирает, что и где рисовать, и пишет готовую картинку в
текстуру - так миникарта не дёргает кадры.

Значки поселений берутся из того же места, откуда их берёт большая карта
игры: атлас интерфейса один раз читается в память, значок вырезается и
уменьшается. Пока большая карта ни разу не построила свои метки (бывает до
первого её открытия), вместо значков - ромбы.

Где мировая точка на картинке, плагин спрашивает у самой игры
(MapScreen::worldToMapCoords) - поэтому и карты модов, где мир другого
размера, ложатся правильно.


ENGLISH GUIDE

Best Minimap uses the game's map image and follows map replacements. Requires
RE_Kenshi; MCM provides in-game settings. UI text supports English, Russian and
Chinese. The same minimap works with vanilla and modified interface themes.

Features: nearby characters by relation, selected-character highlights, discovered
towns, tooltips, attack alerts, Map-markers and WantedMap integration. A camera
arrow shows direction; its colour and size are independent settings. Size is an absolute 4-64 pixel value that can be reduced independently of markers. The camera boundary supports dotted and solid
lines, colour and a 1-8 pixel width. Range 0 reads the verified game restriction;
unknown camera modifications require a manual distance. The planar map outline
can slightly overestimate actual reach when camera height or terrain differs.

Controls: drag to move an unlocked minimap; wheel zooms, Ctrl+wheel resizes.
Right-click sends selected characters to a point, double left-click moves the
camera within reach. The assigned keys toggle visibility, zoom and resize.
MCM settings or BestMinimap.ini control appearance, filters, alerts and colours.
Camera arrow size, line width and manual range apply without a game restart.
Detailed logging is the last setting and defaults to off.

Optional information strip below the map: each field has a separate live MCM
switch (InfoScale, InfoCoordinates, InfoHeading, InfoClock), all off by default.
Zoom is the current zoom percentage, X/Z the map
centre in metres, Dir the camera bearing from map north (000-359), and PC time
the local computer clock in 24-hour format. The default Range=2000 is 100%;
zooming in increases the percentage (2000 / current Range * 100%). This stable
reference does not depend on map size or shape. Turning every field off hides
the strip; hiding the minimap also hides it. It follows the minimap while
dragging/resizing. The minimum strip width is 100 pixels to fit vanilla borders.
The four fields share compact lines in this order: zoom, clock, combined X/Z,
heading. Each row is centred as one group, with at least 12 pixels of frame
clearance. A readable 22-pixel font and measured text size determine wrapping;
very narrow panels shorten an individual field with dots. Panel clicks do not
send characters or move the camera.

Информационная панель: InfoScale - масштаб в процентах, InfoCoordinates - X/Z центра,
InfoHeading - курс камеры от севера карты (000-359), InfoClock - часы компьютера.
Все поля по умолчанию выключены. Применяются без перезапуска. Исходный Range=2000
соответствует 100%; при приближении процент растёт (2000 / текущий Range * 100%).
База не зависит от размера и формы карты. Координаты переводятся в метры.
Панель перемещается вместе с миникартой и скрывается вместе с ней. Если все поля
выключены, панель исчезает. Минимальная ширина панели - 100 пикселей для рамки
ванильного интерфейса. Поля идут компактно: масштаб, часы, X/Z одной строкой,
курс камеры. Шрифт 22 пикселя; перенос зависит от реального размера текста.
Каждая строка центрируется целиком, отступ от рамки - не меньше 12 пикселей.
На узкой панели длинное поле сокращается с точками. Щелчки по панели не
отправляют персонажей и не переносят камеру.

Update 2 / Выпуск 2
EN: Added independent camera arrow size and adjustable, clearer boundary width.
Auto range uses the verified game limit instead of a persisted maximum observed
distance. Range checks include the complete player-character list used by the
game. Existing personal settings are preserved; obsolete CameraRangeLearned is
ignored. UI translations remain English, Russian and Chinese.
RU: Добавлены отдельный размер стрелки камеры и настройка толщины более заметной
границы. Автодальность берётся из проверенного предела игры вместо сохранённого
максимального замера. Проверки учитывают полный список персонажей игрока, как
сама игра. Личные настройки сохраняются; CameraRangeLearned игнорируется.
Интерфейс переведён на английский, русский и китайский.

Implementation / Реализация
Auto range verifies a 359-byte Native restrictPosition profile resolved through
KenshiLib, masking only 12 audited RIP-relative operands, then reads the actual
radius and squared threshold within readable main-image pages. Unknown opcodes,
detours or inconsistent constants disable automatic range with a diagnostic;
manual override remains available. Steam 1.0.65 was verified from the actual
unpacked executable. GOG has not been tested at runtime; its RVA alone does not
establish support. No code patching or calls to restrictPosition are performed.
The checked limit is cached once; the old four-per-second observation scan and
periodic learned-range INI writes were removed. Worker jobs own line-width values;
arrow size is copied into draw commands. Dotted and solid circles are capped at
20,000 samples each. Runtime FPS and long-run memory still require game testing.

Legacy CameraArrowSize=0 is migrated once to the actual previous pixel size,
so the displayed value can be reduced. Russian in-game text uses ASCII hyphens;
typographic dashes are unsupported by the game font.

Information-strip implementation (release 5):
one root-owned strip with at most four reusable inline fields; the rectangular
game-framed map shares its outer background/frame with that strip; WidgetRef
clears every reference on game-UI destruction. Text and background use the
current interface skins, including their text colour. Root placement bounds
include the strip, while map texture, world projection and click bounds keep
their original dimensions. TextBox::getTextSize supplies the nominal advance and line height at FontFor(22).
GlyphInfo supplies the actual scaled glyph bounds, including bearings and the
one-pixel shadow. Each row shares a font baseline and reserves the combined
visible bounds of its captions. Each TextBox keeps four spare pixels above and
below the guarded native line without moving its baseline. The footer contains
the complete vertical text viewport. Actual text-region origins and borders are
respected even when asymmetric; no guessed
glyph widths or empty grid columns. Narrow fields are shortened by UTF-32 code point
with a natively measured ASCII-dot suffix. Row groups are centred with 12px
side margins and at least 16px above and below the measured ink. Panel mouse
focus consumes clicks.
Local correction (2026-11-16): rectangular maps using the game frame now share
  one continuous native background and outer border with the information strip.
  The strip starts at the image's bottom edge; it has no second framed skin.
  The previous two-skin overlap still left a visible seam in the owner's game.
  Circle/bare maps retain their standalone strip. Centred text rows, 12px text
  padding and measured wrapping remain unchanged. Live frame/shape changes
  rebuild only the strip's bounded widget subtree; no additional polling.
Локальная правка (16.11.2026): у прямоугольной карты с игровой рамкой теперь
  общий непрерывный фон и внешний контур с информационной строкой. Строка
  начинается сразу под изображением, отдельной рамки у неё больше нет.
  Прежнее наложение двух скинов оставляло видимый просвет в игре владельца.
  Для круга и карты без игровой рамки отдельная панель сохранена. Центрирование,
  отступы текста 12 пикселей и перенос по реальной ширине сохранены. Смена
  рамки/формы пересоздаёт только панель с четырьмя полями, без нового опроса.
Numeric work is limited to four updates per second
plus changes to settings/zoom; captions update only when their content changes.
The clock is sampled at the next minute boundary, with no per-frame clock/INI
polling or world traversal. Native world positions use ten units per metre.
Local text correction (2026-11-16, release 5): the strip now
  centres visible letters and their shadow in both directions instead of the
  nominal font line rectangle. Full glyph bearings/descenders are kept inside
  the native text clipping region. The owner's 02:05 screenshot showed the
  previous text sitting low; it did not accept the latest text placement.
Локальная правка текста (16.11.2026, выпуск 5): строка
  центрирует видимые буквы вместе с тенью по горизонтали и вертикали, а не
  номинальный прямоугольник шрифта. Нижние выносные элементы и смещения
  глифов помещаются в область текста без обрезания. На скриншоте владельца
  02:05 прежний текст расположен низко; новая раскладка в игре не проверена.
The current text correction has offline geometry/lifecycle coverage; its game
appearance remains unverified. No game run or capture was requested for this
change. Separate long-run FPS/memory measurements were not performed; native
policy tests do not replace them.


Localization diagnostics / Журнал локализации (2026-11-01)
Locale and catalogue-size summaries are written only while this plugin's Detailed log is enabled. Enabling it after translations have loaded reports the existing catalogue once. Loading/format errors remain visible with detailed logging off.
Сводка языка и числа переводов записывается только при включённом подробном журнале этого плагина. Включение журнала после загрузки переводов выводит сводку существующего каталога один раз. Ошибки загрузки и формата видны и при выключенном подробном журнале.

Prepared release 3 / Подготовленный выпуск 3 (2026-11-02)

English

- Optional language diagnostics. Language and translation-catalogue summaries follow this plugin's Detailed log setting, which is off by default.
- Useful errors remain visible. Translation loading and format errors are still reported with Detailed log disabled. Enabling the setting after loading reports the saved summary once without reloading translations.
- Clean update package. English, Russian and Simplified Chinese each use one compiled runtime catalogue. Personal settings and gameplay saves are preserved.

Русский

- Необязательная диагностика языка. Сводки языка и каталога переводов подчиняются настройке подробного журнала этого плагина, выключенной по умолчанию.
- Ошибки остаются видимыми. Ошибки загрузки и формата переводов записываются и при выключенном подробном журнале. Включение настройки после загрузки выводит сохранённую сводку один раз без перезагрузки переводов.
- Чистый пакет обновления. Английский, русский и упрощённый китайский используют по одному скомпилированному рабочему каталогу. Личные настройки и игровые сохранения сохраняются.

## Release 4 / Выпуск 4

English

- Added an optional compact strip below the minimap: zoom, X/Z coordinates, camera direction and PC time.
- Each field has its own MCM switch. All fields are off by default; the strip is absent when none is enabled.
- Text is centred with padding and wraps on a narrow minimap. Clicking the strip does not issue character orders.

Русский

- Добавлена необязательная компактная панель под миникартой: масштаб, координаты X/Z, направление камеры и время ПК.
- Каждое поле включается отдельно в MCM. Все поля по умолчанию выключены; когда они отключены, панели нет.
- Текст центрируется с отступами и переносится на узкой миникарте. Щелчки по панели не отдают приказы персонажам.


LOCAL STABILITY FIX AFTER VERSION 4 / ЛОКАЛЬНОЕ ИСПРАВЛЕНИЕ ПОСЛЕ ВЕРСИИ 4

- Town icon lookup no longer retains native marker records between updates.
  Cached icon widgets are forgotten when MyGUI destroys them; rebuilding the
  big map with an unchanged marker count cannot reuse these deleted widgets.
- Поиск значков поселений больше не хранит объекты меток игры между обновлениями.
  При удалении значков MyGUI ссылки сбрасываются. Перестроение большой карты с
  прежним количеством меток больше не позволяет использовать удалённые виджеты.
- Offline regression and UI checks passed. No controlled gameplay verification
  of the reported crash, performance measurement or new release was performed.
- Проверки логики и интерфейса вне игры пройдены. Повторного игрового прогона
  этого краша и замеров производительности не было; новый выпуск не публиковался.


## Release 5 / Выпуск 5

English

- Joined the rectangular minimap and information strip in one game-style frame, removing the gap between them.
- Centred the visible text and its shadow horizontally and vertically, with room for descenders and skin-specific margins.
- Fixed stale town-icon references when the game replaces or destroys map widgets, including during long trips. The rendering worker is preserved.

Русский

- Прямоугольная миникарта и информационная строка объединены общей игровой рамкой без зазора.
- Видимый текст вместе с тенью центрируется по горизонтали и вертикали; нижние элементы букв и отступы скина помещаются целиком.
- Исправлены устаревшие ссылки на значки городов при замене или удалении виджетов карты, в том числе на дальних переходах. Рабочий поток отрисовки сохранён.


Release 6 / Выпуск 6

English

- Aligned zoom and time below the minimap and added space around the text so letters and shadows stay fully visible.

Русский

- Подписи масштаба и времени под миникартой выровнены. У текста добавлены отступы, чтобы буквы и тени помещались целиком.
