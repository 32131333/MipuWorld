# MipuWorld: сводка статического анализа

Базовый коммит: `dc58710` (main, 2026-11-03). Часть файлов читалась на более ранних ревизиях (`4aa5097`, `7b3c219`), это отмечено в тексте.

Это результат чтения кода, а не запуска. Сборку и отладку на GPU не проводил, поэтому каждый пункт помечен уровнем уверенности:

- **[код]**: подтверждено чтением кода, место указано.
- **[гипотеза]**: вывод из кода, без проверки запуском.
- **[сборка]**: проверяется только компиляцией или запуском.

Серьёзность: **Крэш** (падение или зависание), **Рендер** (неверная картинка), **Утечка**, **Гигиена** (стиль и хрупкость).

Покрытие: прочитаны клиентский рендер (`client/idk/rootDrawer.hpp`, `values.hpp`, `some.hpp`, `BoneMap.hpp`, `shaderloader.hpp`, `ClientImageImport.hpp`), `client/client_ver2.cpp`, `client/GameClient.hpp`, все шейдеры `client/shaders/*.sc`, `engine/instance/part/BasePart.hpp`, `engine/instance/game/PlayerCamera.hpp`, `engine/instance/Instance.hpp`, `engine/AssetManager/AssetManager.hpp`, `engine/AssetManager/IOGetter.hpp`, `CMakeLists.txt`, `server/` (частично). Непрочитанное перечислено в разделе 8.

---

## 1. Крэши и зависания

### 1.1 `drawRoot`: `Lighting` и `World` не инициализированы [код]
**Где:** `client/idk/rootDrawer.hpp`, `drawRoot()`.
**Что:** `Instance* Lighting; Instance* World;` объявлены без значения. Цикл по `Root->children` может их не найти. Потом `DrawLighting(Lighting)` и `DrawWorld(World, ...)` разыменовывают мусор.
**Когда:** до прихода `WORLD_FULL_DATA` или если в мире нет `Lighting`/`World`.
**Как проверить:** подключиться к серверу с пустым или неполным `dream.json`.
**Исправление:** инициализировать `nullptr`, пропускать отрисовку, если не найдены.

### 1.2 `getBlueNoiseTexture()` может вернуть `nullptr`, AO разыменовывает его [код]
**Где:** `rootDrawer.hpp`, `getBlueNoiseTexture()` и проход 4 в `drawRoot()`: `bgfx::setTexture(2, s_BlueNoise, *getBlueNoiseTexture());`.
**Что:** если `blueNoiseAsset` не загружен как `Image`, функция возвращает `nullptr`. Также `blueNoiseAsset->confirmedType` разыменовывается без проверки на `nullptr`.
**Почему вероятно:** ассет лежит в `idk/assets/bluenoise.png`, а клиент ищет его в `<папка exe>/assets/` (`IOGetter.hpp`). CMake, насколько я видел, эту папку не копирует. Без ручного копирования загрузка не удаётся, и AO падает.
**Исправление:** проверять указатель; при отсутствии текстуры либо отключать AO, либо подставлять однотонную текстуру. Добавить шаг CMake, который копирует `idk/assets` рядом с exe.

### 1.3 `bgfx::frame()` вызывается только при наличии `Root` [код]
**Где:** `client/client_ver2.cpp`, главный цикл.
**Что:** `bgfx::frame()` стоит внутри `if (client.Root)`. Пока мира нет, кадры не отправляются, окно зависает.
**Исправление:** вынести `bgfx::frame()` из условия.

### 1.4 `Camera` может быть `nullptr` [код]
**Где:** `rootDrawer.hpp`, `drawRoot()`: `Camera->cf`, `Camera->mode`, `Camera->fov`.
**Что:** `dynamic_cast<PlayerCamera*>` может вернуть `nullptr`, а вызовы разыменовывают указатель без проверки.

### 1.5 `LocalPlayer` разыменовывается до `HEWWO` [код]
**Где:** `client/GameClient.hpp`, обработка `INSTANCE_MUTATION`: `i->OwnerID == LocalPlayer->InstanceID`.
**Что:** если мутация пришла раньше `HEWWO_MY_CUTE_PLAYER`, `LocalPlayer == nullptr`. Это сегфолт, а не исключение, поэтому `catch (std::exception&)` не сработает.

### 1.6 Свёрнутое окно даёт нулевой размер буфера [код]
**Где:** `client_ver2.cpp` (ресайз), `values.hpp`, `rootDrawer.hpp`.
**Что:** при сворачивании `drawableWidth/Height` могут быть `0`. Тогда `updateGBuffer(0, 0)` создаёт текстуры 0×0 (bgfx ассертит), а `(float)drawableWidth / drawableHeight` делит на ноль.
**Исправление:** пропускать кадр и обновление буферов при нулевом размере.

### 1.7 `DrawInstancing` не проверяет доступность instance-буфера [код]
**Где:** `rootDrawer.hpp`, `DrawInstancing()`: `bgfx::allocInstanceDataBuffer(&idb, size, sizeof(InstanceInfo))`.
**Что:** нет проверки через `bgfx::getAvailInstanceDataBuffer`. Батч до 16384 элементов по 80 байт (около 1.3 МБ) может не поместиться в transient-буфер. Тогда `idb.data` невалиден.

### 1.8 Стейл-указатели в `InstancesByIndices` при удалении поддеревьев [код]
**Где:** `engine/instance/part/BasePart.hpp`, `MeshPart`, обработчик `_onChildMoved`; `Instance.hpp`, `destroy()`.
**Что:** `destroy()` сначала отсоединяет корень поддерева от родителя (событие уходит на `MeshPart` с `i = Model`), потом рекурсивно уничтожает детей. Их `removeChild` поднимает событие только до уже отсоединённого `Model`. `MeshPart` не узнаёт, что кость удалена. `InstancesByIndices` держит указатель на кость, которая потом уничтожается через `ClearGarbage()`. `generateBoneMapForInstancing` читает освобождённую память.
**Когда:** `MeshPart → промежуточный узел → SkinningBone` (или `Morph`), и удаляется промежуточный узел.
**Как проверить:** построить такую иерархию, удалить промежуточный узел, подождать `ClearGarbage` (раз в 7200 тиков), затем запустить с AddressSanitizer.
**Исправление:** при `removed` и `created` обходить `getDescendants()` удалённого или добавленного поддерева и (от)привязывать все `SkinningBone` и `Morph`.

### 1.9 `PlayerCamera::getPinnedTo()` кэширует сырой указатель [код]
**Где:** `engine/instance/game/PlayerCamera.hpp`, `pinnedToCached`.
**Что:** указатель на цель камеры кэшируется и никогда не сбрасывается, даже если цель уничтожена или сменилось свойство `pinnedto`. `drawRoot` дальше использует его для позиции орбитальной камеры.
**Исправление:** хранить `InstancePointer` и резолвить на каждый кадр, либо сбрасывать кэш при смене `pinnedto`.

---

## 2. Неверная отрисовка

### 2.1 Bloom не получает текстуру: имена сэмплеров не совпадают [код]
**Где:** `fs_brightpass.sc` объявляет `SAMPLER2D(s_f, 0)`, `fs_downsample.sc` и `fs_upsample.sc` объявляют `SAMPLER2D(s_tex, 0)`. C++ (`rootDrawer.hpp`, проходы 8–12) привязывает `s_gBufferAlbedo`.
**Что:** bgfx привязывает текстуру по uniform-хэндлу, которого нет в программе, поэтому сэмплер остаётся непривязанным. Bloom выходит чёрным или мусорным.
**Исправление:** привести имена сэмплеров к одному виду (например, `s_gBufferAlbedo` везде или отдельные uniform для каждого прохода).

### 2.2 Финальный проход: имена сэмплеров не совпадают [код]
**Где:** `fs_final.sc`: `SAMPLER2D(s_f, 0)`, `SAMPLER2D(s_b, 1)`. C++: `s_gBufferAlbedo` и `s_gBufferAO`.
**Что:** результат композита не определён. Кроме того, слот `s_gBufferAO` в финале получает текстуру `gBufferUpSamplePassTextures[0]` (результат bloom), а это, по комментарию, «переиспользован». Одно имя уникально для двух разных данных.

### 2.3 Неправильная текстура или неинициализированная в проходе композита [код]
**Где:** `rootDrawer.hpp`, проход 7: `bgfx::setTexture(6, s_gBufferAO, gBufferAOBL1Textures[0])`.
**Что:** текстура AO пишется только при `AOEnabled`. Если AO выключен, читается неинициализированная текстура. Аналогично финал читает `gBufferUpSamplePassTextures`, которая пишется только при `Bloom`.

### 2.4 `s_gBufferLight` создан с именем `s_gBufferMaterial` [код]
**Где:** `values.hpp`: `s_gBufferLight = bgfx::createUniform("s_gBufferMaterial", ...)`.
**Что:** два сэмплера с одним именем. В `fs_post.sc` свет и материал могут читаться из одного и того же места.
**Исправление:** переименовать в `"s_gBufferLight"`.

### 2.5 `fs_transparency` объявляет `mat4 u_MeshParams`, C++ задаёт `Vec4` [код]
**Где:** `client/shaders/fs_transparency.sc`, `values.hpp`.
**Что:** тип uniform не совпадает. `u_MeshParams[0].x` читает из неправильного места.

### 2.6 Не-инстансинговый путь в шейдерах не работает [код]
**Где:** `client/shaders/vs_simple.sc`, `vs_3d_simple1.sc`: модельная матрица строится из `i_data0..3` безусловно. `rootDrawer.hpp`, `DrawPart()`: инстансный буфер не задаётся.
**Что:** на GPU без инстансинга (это поддерживается кодом через `isInstancingSupported`) геометрия схлопывается в ноль или рисуется в начало координат. Скиннинг тоже: текстура `s_BoneInstancingMatricesMap` не привязана.
**Исправление:** в не-инстансинговом пути передавать матрицу через `u_model` и заводить отдельную ветку в шейдере.

### 2.7 Проекции: смешаны конвенции глубины [код] + [сборка]
**Где:** `rootDrawer.hpp`: `glm::perspective(...)` (по умолчанию глубина −1..1), `glm::orthoRH_ZO(...)` для тени (0..1), `biasMatrix` для тени (предполагает 0..1). `fs_post.sc` и `fs_3d_light.sc` восстанавливают позицию по глубине через `u_invProj`.
**Что:** на D3D11 (рендер по умолчанию на Windows) глубина и восстановление позиции будут неверными. На OpenGL бизнес-логика теней тоже ломается из-за `-0.5` по Y в `biasMatrix`.
**Исправление:** строить матрицы через `bx::mtxProj`/`bx::mtxOrtho` с учётом `bgfx::getCaps()->homogeneousDepth` и проверить на обоих бэкендах.

### 2.8 Прозрачность смешивается с буфером освещения [код]
**Где:** `values.hpp`: `gBufferTransparencyTextures[0] = gBufferLightTextures[0]`. `fs_post.sc`: `finalColor.rgb = mix(solidColor, light.rgb, transparentAlpha)`.
**Что:** прозрачные объекты рисуются в тот же буфер, что и свет, и потом `light.rgb` умножается на альбедо как освещение. Прозрачность получает неверное освещение. Сортировки по глубине для прозрачности тоже нет (`InstancePart` группирует по указателю на меш).

### 2.9 Двойные источники света в не-инстансинговом пути [код]
**Где:** `rootDrawer.hpp`, `DrawWorld()`: `lights.push_back(l)`. Вызывается и в основном проходе, и в проходе тени для не-инстансинга (`DrawWorld(World, nullptr, 1, &shadowMapProgram, true)`).
**Что:** каждый источник учитывается дважды, яркость завышается.

### 2.10 Смещённая позиция тени при разных бэкендах [гипотеза]
Тень сэмплируется по `shadowCoord.z` без учёта различий между GL и D3D в диапазоне глубины (см. 2.7).

### 2.11 Нормали в RGBA8 [код]
**Где:** `fs_simple.sc`: `normal * 0.5 + 0.5` в RGBA8.
**Что:** заметные ступеньки на плавных поверхностях. Лучше `RG16F` с octahedral-кодированием или `RGB10A2`.

### 2.12 Гамма и тон-мэппинг [код]
**Где:** `fs_final.sc`: ACES и гамма закомментированы, sRGB для albedo отключён (`enableSRGBMode = false` в `some.hpp`).
**Что:** изображение выглядит темнее и менее насыщенным, чем задумано. Линейные значения выводятся без преобразования.

### 2.13 HiDPI: неверный размер буфера [код]
**Где:** `client_ver2.cpp`: `SDL_GL_GetDrawableSize` вызывается для D3D и Vulkan тоже. Функция предназначена для GL-окон.
**Исправление:** `SDL_GetWindowSizeInPixels` (SDL 2.26+) или `SDL_Vulkan_GetDrawableSize`.

### 2.14 Световые объёмы без отсечения [код] + [гипотеза]
**Где:** `drawRoot()`, проход 2: каждый источник рисует полный объём, без ограничения по радиусу. Если камера внутри объёма, передние грани отсекаются, и свет исчезает (гипотеза по поведению, без запуска).

### 2.15 Батч по 16384 и карта костей [код]
**Где:** `BoneMap.hpp`, `rootDrawer.hpp`: карта костей считается на весь меш, а `DrawInstancing` режет на батчи по 16384. Во втором батче `gl_InstanceID` начинается с нуля, и инстанс читает матрицы первого.
**Что:** для меша с более чем 16384 инстансами поза будет неверной. Граничный случай.

---

## 3. Шейдеры: вероятно, не компилируются [код] + [сборка]

В строгом GLSL (glslang через shaderc) неявные преобразования float ↔ bool/int и vec4 → float не допускаются. Найдено:
- `vs_simple.sc`: `bool hasSkinning = u_MeshSkinningParams.x;`, `int boneCount = round(...)`, `clamp(ivec4, vec4, ...)`.
- `vs_3d_simple1.sc`: та же логика скиннинга.
- `fs_post.sc`, `fs_transparency.sc`: `if (u_Brightness.y)`, где условие float.
- `fs_ao.sc`: `float blueNoise = texture2D(...)` (vec4 → float). Комментарий в файле «ШЕЙДЕР НЕ РАБОТАЕТ», и выводится запасной красный цвет.

**Как проверить:** запустить shaderc на каждом файле и посмотреть логи. Если `.bin` не созданы, программа не загружается, и `loadShaders` только печатает `NOT OK`, а клиент продолжает работу с невалидными хэндлами.

Прочее по шейдерам:
- `fs_downsample.sc`: в начале `return;`, остальной код недостижим (комментарий «экран двоится»).
- `fs_blur.sc` и `fs_aobl.sc` используют один uniform `u_AOBLDir` для разных направлений; это «переиспользован».
- `fs_aobl.sc`: весовая функция `exp(-depthDiff * 100.0)` на сырой глубине. Для дальних объектов веса почти одинаковые, размытие не различает края.
- `vs_3d_simple.sc` использует `u_modelViewProj` для примитивов, это корректно, но путь не согласован с `vs_simple`.

---

## 4. Ассеты и память

### 4.1 `Mesh::destroy()` не освобождает `vert` и `indx` [код]
**Где:** `client/idk/some.hpp`. Освобождаются текстуры и морф-текстуры, буферы вершин и индексов нет.
**Что:** GPU-память утекает при каждой выгрузке модели.

### 4.2 `processNode` кэширует текстуры локально для ноды [код]
**Где:** `some.hpp`, `processNode()`: `texturesByIndex` объявлен внутри функции.
**Что:** одна текстура загружается заново для каждой ноды. Если два примитива одной ноды используют один индекс текстуры, оба `Mesh` держат один хэндл, и `destroy()` вызовется дважды.

### 4.3 `BoneMeshMap` ключуется `Mesh*` [код]
**Где:** `BoneMap.hpp`, `getMap()`, `tickUnused()`.
**Что:** ключ — сырой адрес меша. После выгрузки адрес может быть переиспользован новым мешем с другим числом костей. `getMap()` проверяет только `instancesCount`, поэтому `bonesPerInstance` и `height` остаются от старого меша. Запись в буфер может выйти за пределы выделенного. `tickUnused()` уменьшает счётчик на 1 раз в 3600 кадров, так что неиспользуемые карты живут до часа.
**Исправление:** ключ по `Mesh*` вместе с `bonesPerInstance`, при несовпадении пересоздавать текстуру.

### 4.4 `Instance::destroy()` не вызывает `unuse` для ассетов [код]
**Где:** `engine/instance/Instance.hpp`, `destroy()`.
**Что:** `MeshPart` держит счётчик `usedCount` ассета через `setProperty`, но при уничтожении он не уменьшается. Ассет никогда не освобождается.
**Важно:** это утечка, а не висячий указатель. Гипотеза о висячем `blueNoiseAsset` через `tickUnused` не подтвердилась: `usedCount` для него равен 1 и не сбрасывается, поэтому ассет не удаляется.

### 4.5 Frame buffers при ресайзе [код]
**Где:** `values.hpp`, `updateGBuffer()`. Уничтожаются только `gBuffer`, `gBufferLight` и `gBufferTransparency`. Остальные (AO, AOBL, AOBL1, Post, BrightPass, DownSample, UpSample, BlurBlum, BlurBlum1) не уничтожаются и пересоздаются поверх старых переменных.
**Что:** утечка хэндлов, framebuffer ссылаются на удалённые текстуры. `updateGBuffer` вызывается на каждый `SIZE_CHANGED`, а событий много.

### 4.6 Ассет blue noise и путь загрузки [код]
**Где:** `client_ver2.cpp`: `use("asset://bluenoise.png")`, `IOGetter.hpp`: путь `<exe>/assets/`.
**Что:** файл есть в репозитории (`idk/assets/bluenoise.png`, 148 КБ), но не копируется в сборку. См. 1.2.

### 4.7 Имена папок и регистр путей [код]
**Где:** `client/GameClient.hpp`: `#include "../engine/assetmanager/finalize.hpp"`. Папка называется `engine/AssetManager/`.
**Что:** на Windows сработает, на Linux и macOS сборка не соберётся.

---

## 5. Инстансы, камера, сеть

### 5.1 `isDescendantOf` назван неверно [код]
**Где:** `engine/instance/Instance.hpp`: `isDescendantOf(other)` возвращает `this->isAncestorOf(other)`, то есть проверяет, что `other` лежит внутри `this`.
**Что:** название противоположно смыслу. Текущие вызовы в `BasePart.hpp` (`this->isDescendantOf(b)`) корректны, но легко ошибиться при правке.
**История:** в коммите `7b3c219` («Unstable. Fixes») направление перевернули, и привязка костей и морфов сломалась. В `4aa5097` («Bugs removed») откатили.
**Исправление:** переименовать (например, `containsDescendant`) и не полагаться на название.

### 5.2 `_onPropertyChanged` для `Indice` не проверяет потомство [код]
**Где:** `BasePart.hpp`, `MeshPart`.
**Что:** кость привязывается при смене `Indice`, даже если она не внутри этого `MeshPart`. Для текущих иерархий работает, при переносе кости возможна двойная привязка.

### 5.3 `PlayerCamera`: статические углы [код]
**Где:** `PlayerCamera.hpp`, `handleInput`: `static float currentYaw/currentPitch`.
**Что:** общие для всех камер, не инициализируются из текущего поворота. Переподключение или смена камеры вызывает скачок.

### 5.4 Орбитальная камера: гипотеза не подтвердилась [код]
Раньше я предполагал, что орбита строится вокруг начала координат. `drawRoot()` умножает матрицу камеры на перенос позиции `pinnedTo` (`a.toMat4() * CameraMatrix`), так что опорная точка верна.

### 5.5 Время кадра не ограничено для анимации [код]
**Где:** `GameClient.hpp`, `tick()`: `Root->update(dt)` вызывается с необрезанным `dt`. Физика обрезает до 0.1 с, анимация нет. Первый кадр после подключения может дать скачок.

### 5.6 Сеть: проверки и блокировки [код]
- `enet_host_create` не проверяется на `NULL`, а `enet_host_connect` на нём вызывается.
- В конструкторе `GameClient` `enet_host_service(..., 5000)` блокирует поток до 5 секунд, а конструктор вызывается уже после инициализации окна.
- Аутентификации на сервере нет: защита сводится к проверке владения свойствами (`ownableByPlayer` и `OwnerID`).

---

## 6. Сборка (CMakeLists.txt)

Насколько я видел, CMake не копирует `idk/assets` и `dream.json` в сборку (см. 1.2).

- **Имена бинарников.** README описывает `mainclient.exe` и `mainserver.exe`, CMake собирает `mpclient` и `mpserver`. Файлы `mainclient.exe` и `mainserver.exe` в корне репозитория устарели. Файлы закоммичены (~9 МБ) и не исключены `.gitignore`.
- **Компилятор жёстко задан** (`C:/msys64/ucrt64`), и установка `CMAKE_CXX_COMPILER` стоит после `project()`, поэтому значение может быть проигнорировано.
- **Ошибка в архитектуре:** `set(architecture CMAKE_SYSTEM_PROCESSOR)` без `${}`.
- **Debug не отлаживается:** `NDEBUG` и `JPH_DISABLE_ASSERTS` добавлены глобально, включая Debug. Флаги продублированы.
- **`JPH_SHARED_LIBRARY`** задан глобально. Если Jolt собран статически, возможны ошибки линковки.
- **Библиотеки линкуются по голому имени** (`SDL2`, `enet`, `bgfx`, `bx`, `bimg`) без `find_package`. Зависит от ручного размещения.
- **`bgfx.cmake/`, `tinygltf/`, `magic_enum/`** упоминаются в CMake, но в корне репозитория их нет. Возможно, это submodule не инициализирован.
- **`-march=native`** в Release: бинарники могут падать на других CPU.
- **`-fopenmp`** только на этапе компиляции, без флага линковки.
- **Shaderc только для Windows** (`SHADERC_EXE` указывает на `.exe`).
- **`target_include_directories(mpserver PRIVATE)`** пустой, ничего не делает.

---

## 7. Гигиена и хрупкость

- Неинлайновые глобальные переменные и функции в заголовках: `rootDrawer.hpp` (`lights`, `transparency`, `Instancing`, `setPartDrawState`, `DrawPart` и др.), `values.hpp`, `some.hpp`, `BoneMap.hpp`, `shaderloader.hpp`. Работает, пока файлы включаются один раз.
- `some.hpp` использует `std::numbers`, `std::iota`, `std::function`, `std::memcpy`, `std::map`, `std::sort`, но не подключает соответствующие заголовки.
- В `some.hpp` не найдены определения `getLocalTransform`, `getAccessorFloats`, `getAccessorIndices`. Они используются, возможно определены в другом файле (`ClientMeshImport.hpp`, которого я не читал).
- Магические индексы ассетов: `Imported[0]`, `Imported[1]`, `Imported[4]` без проверки размера.
- `isA("...")` (строковое сравнение) на каждый объект каждый кадр в `DrawWorld`, `DrawPart`, `InstancePart`. Лучше поле-тег.
- В `generateBoneMapForInstancing` внутренний `for (int m ...)` затеняет внешний `Mesh* m`.
- В `rootDrawer.hpp` есть закомментированная копия `DrawInstancing(Mesh*...)`, неиспользуемые uniform (`u_lightDir`, `u_BlueNoiseSize` в композите).
- `BasePart::shape` используется как индекс в `GeometricalPrimitives` без проверки границ (проверка есть в `DrawPart`, но не в `Part`-логике).
- `GeometricalPrimitives[1]` считается сферой, `[0]` кубом; порядок нигде не записан.
- `static` переменные в заголовке (`Brightness`, `AOEnabled`, `Bloom`, ...) с внутренней связью: каждая единица трансляции получает свою копию.

---

## 8. Не проверено

- `client/idk/handleEvent.hpp`, `client/idk/dump.hpp`, `client/idk/ClientMeshImport.hpp`.
- `engine/AssetManager/Handler.hpp`, `engine/AssetManager/finalize.hpp`, `engine/AssetManager/AssetTypes/`.
- `engine/instance/InstanceDeserialize.hpp` (порядок привязки при загрузке мира).
- Подклассы инстансов: `light/`, `model/`, `skinning/`, `constraint/`, `gui/`, `character/`, `script/`, `values/`, `Transformable/`.
- `engine/physics/` (`jolt.hpp`, `jsetup.hpp`, `jsome.hpp`, `mdlImport.hpp`) и `engine/scripting/` (Lua).
- `engine/structures/`, `engine/utils/` (кроме `lightDir.hpp`, `IDGenerator.hpp`).
- `server/` полностью (прочитаны `main.cpp` и часть `server.hpp`).
- `client/shaders/fs_aobl.sc`, `fs_blur.sc`, `fs_brightpass.sc`, `fs_downsample.sc`, `fs_upsample.sc`, `fs_depth_only.sc`, `vs_3d_simple.sc`: прочитаны, но не сверены с полными C++-путями (см. раздел 2).

---

## 9. Что проверить на практике (по убыванию важности)

1. Шейдеры: `shaderc` на каждом `.sc`, проверить `.bin` (раздел 3).
2. Копирование `idk/assets` рядом с клиентом и запуск без AO (раздел 1.2).
3. Подключение к пустому или неполному миру (1.1, 1.3).
4. Сворачивание окна (1.6).
5. Удаление промежуточного узла с костями и `ClearGarbage` под AddressSanitizer (1.8).
6. Bloom: включить и посмотреть, сэмплируется ли текстура (2.1).
7. Сравнить картинку на D3D11 и OpenGL (2.7).
8. Не-инстансинговый путь: форсировать `isInstancingSupported = false` (2.6).
9. Утечки: многократная загрузка и выгрузка модели, счётчик GPU-буферов (4.1, 4.4).
