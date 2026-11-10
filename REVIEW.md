# MipuWorld: сводка статического анализа

**Легенда статусов:** ✅ исправлено · ⚠️ частично исправлено · ❌ открыто · ➖ гипотеза опровергнута

Исходная ревизия: `dc58710`. Статусы обновлены по коммитам до `8475260` и по текущему `Instance.hpp` (blob `cc99e5c`). Статусы «исправлено» взяты из чтения кода. Сборку и запуск на GPU не проверял, их нужно подтвердить на вашей машине.

Уровни уверенности: **[код]** подтверждено чтением, **[гипотеза]** вывод без запуска, **[сборка]** нужна компиляция или запуск.

---

## Сводка по статусам

| Раздел | ✅ | ⚠️ | ❌ | ➖ |
|---|---|---|---|---|
| 1. Крэши | 3 | 3 | 3 | 0 |
| 2. Рендер | 5 | 1 | 9 | 0 |
| 3. Шейдеры | 3 | 0 | 0 | 0 |
| 4. Ассеты и память | 3 | 1 | 3 | 0 |
| 5. Инстансы, камера, сеть | 1 | 1 | 3 | 1 |
| 6. Сборка | 1 | 0 | 8 | 0 |
| 7. Гигиена | 0 | 0 | все открыты | 0 |

Новые пункты (раздел 10) отдельно.

---

## 1. Крэши и зависания

### 1.1 ✅ `drawRoot`: `Lighting` и `World` не инициализированы
**Статус:** инициализация `nullptr`, `DrawLighting` только при `Lighting != nullptr`, при отсутствии `World` функция возвращается.

### 1.2 ⚠️ `getBlueNoiseTexture()` возвращал `nullptr`
**Статус:** вместо `nullptr` возвращается `NoTextureFallback`. Но fallback 1×1 красного цвета `(255, 0, 0, 255)`, AO читает канал R, шум становится постоянным. Заменить на нейтральное значение, например `(128, 128, 128, 255)`.
**Ассет:** `idk/assets/bluenoise.png` есть в репозитории, клиент ищет его в `<папка exe>/assets/`. Автокопирования в CMake нет, см. 6.1.

### 1.3 ❌ `bgfx::frame()` только при наличии `Root`
**Где:** `client/client_ver2.cpp`. `bgfx::frame()` по-прежнему внутри `if (client.Root && …)`. Окно обрабатывает события SDL и не зависает, но без мира не выводит кадр.

### 1.4 ❌ `Camera` может быть `nullptr`
**Статус:** `dynamic_cast` заменён на `static_cast`, проверки на `nullptr` нет. Вернуть `dynamic_cast` и проверку.

### 1.5 ✅ `LocalPlayer` разыменовывался до `HEWWO`
**Статус:** `GameClient.hpp` использует `i->OwnerID == inf.PlayerID`. Проверить, что `inf.PlayerID` заполнен к моменту мутации.

### 1.6 ✅ Свёрнутое окно даёт нулевой размер
**Статус:** `updateGBuffer` и `drawRoot` пропускаются при нулевом размере.

### 1.7 ❌ `DrawInstancing` не проверяет доступность instance-буфера
**Где:** `rootDrawer.hpp`: `bgfx::allocInstanceDataBuffer` без `getAvailInstanceDataBuffer`.

### 1.8 ⚠️ Стейл-указатели в `InstancesByIndices` при удалении поддеревьев
**Статус для удаления:** исправлено. `removeChild` собирает поддерево (`seeWhatIWillLossIfRemove`) и вызывает `onRemove` на каждом предке один раз. `MeshPart` обрабатывает кости и морфы и сбрасывает `_bindedWith`. Сценарий `MeshPart → Model → SkinningBone` закрыт. Вложенные `MeshPart` закрыты через владельца `_bindedWith`.
**Статус для переноса (открыто):** в `appendChild` перенос узла делается через `p->removeChild(i, false)`. При `e == false` `onRemove` не срабатывает, а `_onChildMoved "moved"` поднимается только на самом `p`. Старый владелец кости не узнаёт, что она ушла, `slot` и `_bindedWith` остаются. В новом `MeshPart` кость не привяжется, потому что владелец уже не `nullptr`. См. 10.9.

### 1.9 ⚠️ `PlayerCamera::getPinnedTo()` кэширует сырой указатель
**Статус:** `pinnedToCached` сбрасывается при смене `PinnedTo`. Когда цель уничтожается, указатель остаётся висячим. Нужен `InstancePointer` или проверка при каждом обращении.

---

## 2. Неверная отрисовка

### 2.1 ✅ Bloom: имена сэмплеров не совпадали
**Статус:** `fs_brightpass`, `fs_downsample`, `fs_upsample` и C++ используют согласованные имена. `fs_downsample` работает, по вашему наблюдению. Bloom на DirectX 11 всё ещё неверен, см. 10.2.

### 2.2 ✅ Финальный проход: сэмплеры
**Статус:** `fs_final` использует `s_gBufferAlbedo` и `s_gBufferAO`, совпадающие с C++.

### 2.3 ⚠️ Неинициализированные текстуры при выключенных эффектах
**Статус:** `fs_final` при `Bloom == 0` возвращает альбедо, безопасно. `fs_post` при `AOEnabled == 0` всё ещё читает `gBufferAOBL1Textures[0]`, который не записан. Открыто.

### 2.4 ✅ `s_gBufferLight` создан с именем `s_gBufferMaterial`
**Статус:** имя `"s_gBufferLight"`.

### 2.5 ✅ `fs_transparency`: `mat4 u_MeshParams`
**Статус:** объявление `vec4`, обращение `u_MeshParams.x > 0.0`.

### 2.6 ❌ Не-инстансинговый путь в шейдерах
**Где:** `vs_simple.sc`, `vs_3d_simple1.sc` строят модельную матрицу из `i_data`, которые не привязываются без инстансинга. Скиннинг тоже не работает.

### 2.7 ❌ Проекции и глубина: соглашения не учитывают бэкенд
**Статус:** `glm::perspective` (NO), `orthoRH_ZO` для тени, `getPositionFromDepth` использует `z = depth` и `(1 - uv.y)`. Не учитываются `homogeneousDepth` и `originBottomLeft`. На OpenGL это даёт инверсию неба, света, AO и теней. На D3D11 и Vulkan соглашения внутри проекта совпадают, поэтому Vulkan работает. Исправление — см. 10.1.

### 2.8 ❌ Прозрачность смешивается с буфером освещения
**Где:** `values.hpp`: `gBufferTransparencyTextures[0] = gBufferLightTextures[0]`. Прозрачность попадает в `light.rgb`, который потом умножается на альбедо.

### 2.9 ❌ Двойные источники света в не-инстансинговом пути
**Где:** `rootDrawer.hpp`, `DrawWorld()` добавляет свет, и при не-инстансинговом пути тень вызывает его повторно.

### 2.10 ❌ Тень на OpenGL
**Статус:** `biasMatrix` с `-0.5` по Y и `Orto` ZO не учитывают бэкенд. См. 2.7.

### 2.11 ❌ Нормали в RGBA8
**Где:** `fs_simple.sc`. Возможны ступеньки.

### 2.12 ❌ Гамма и тон-мэппинг
**Где:** `fs_final.sc`: ACES и гамма закомментированы, sRGB для albedo отключён.

### 2.13 ✅ HiDPI: размер буфера
**Статус:** `SDL_GetWindowSizeInPixels` вместо `SDL_GL_GetDrawableSize`.

### 2.14 ❌ Световые объёмы без отсечения
**Где:** `drawRoot()`, проход 2. Гипотеза: при нахождении камеры внутри объёма свет исчезает.

### 2.15 ❌ Батч по 16384 и карта костей
**Где:** `BoneMap`, `DrawInstancing`. Граничный случай для мешей с более чем 16384 инстансами.

---

## 3. Шейдеры

### 3.1 ✅ Неявные преобразования float ↔ bool/int, vec4 → float
**Статус:** исправлено в `vs_simple`, `vs_3d_simple1`, `fs_post`, `fs_transparency`, `fs_ao`.

### 3.2 ✅ GLSL-массивы
**Статус:** `fs_ao` и `fs_blur` используют `vec3[](...)` и `float[](...)` в ветке `BGFX_SHADER_LANGUAGE_GLSL`. Замечание: значения семплов 10–15 `fs_ao` в GLSL- и HLSL-ветках различаются, их нужно выровнять.

### 3.3 ✅ `fs_downsample`: `return;` и заглушка
**Статус:** заглушка убрана, шейдер работает по вашему наблюдению.

---

## 4. Ассеты и память

### 4.1 ❌ `Mesh::destroy()` не освобождает `vert` и `indx`
**Где:** `some.hpp`. Не перепроверено после последних коммитов.

### 4.2 ❌ `processNode` кэширует текстуры локально для ноды
**Где:** `some.hpp`. Не перепроверено.

### 4.3 ✅ `BoneMeshMap` ключуется `Mesh*`
**Статус:** карта костей перенесена в `Mesh::boneMaps[2]`, `unordered_map` и `tickUnused` удалены.

### 4.4 ✅ `Instance::destroy()` не вызывал `unuse`
**Статус:** исправлено коммитом `123ba1a`. Флаг `haveActiveAsset` заменил сравнение `assetIdx > -1`, которое для `size_t` всегда было ложным. Индекс 0 больше не теряется. Подтверждено в `Instance.hpp`: деструктор использует `data.bindedWithAssetManager && data.haveActiveAsset`.

### 4.5 ✅ Framebuffer при ресайзе
**Статус:** `updateGBuffer` уничтожает все framebuffer перед пересозданием.

### 4.6 ⚠️ Blue noise и путь загрузки
**Статус:** README требует скопировать `assets`, автокопирования нет. См. 6.1.

### 4.7 ❌ Регистр в `#include` для `AssetManager`
**Где:** `client/GameClient.hpp`: `"../engine/assetmanager/finalize.hpp"`, папка `engine/AssetManager/`. Не перепроверено. На Linux и macOS сборка не соберётся.

---

## 5. Инстансы, камера, сеть

### 5.1 ⚠️ `isDescendantOf` назван неверно
**Статус:** семантика верна, `isAncestorOf(other)` вызывает `this->isDescendantOf(other)`. Но сам `isDescendantOf(other)` проверяет, что `this` является предком `other`, то есть название перевёрнуто. Переименовать, например в `containsDescendant`.

### 5.2 ✅ `_onPropertyChanged` для `Indice` не проверяет потомство
**Статус:** исправлено. Вытеснение предыдущего владельца (`_bindedWith = nullptr`), ранний выход для чужих костей, проверка владельца в `_onBeforePropertyChanged`. Вложенные `MeshPart` обрабатываются через `_bindedWith`.

### 5.3 ❌ `PlayerCamera`: статические углы
**Где:** `PlayerCamera.hpp`, `handleInput`: `static float currentYaw/currentPitch` общие для всех камер.

### 5.4 ➖ Орбитальная камера смещается относительно начала координат
**Статус:** гипотеза не подтвердилась. `drawRoot()` умножает матрицу камеры на перенос позиции `pinnedTo`.

### 5.5 ❌ `dt` не ограничен для анимации
**Где:** `GameClient.hpp`, `tick()`: `Root->update(dt)`.

### 5.6 ❌ Сеть: проверки и блокировки
- `enet_host_create` не проверяется на `NULL`.
- `enet_host_service(..., 5000)` в конструкторе `GameClient` блокирует поток до 5 секунд.
- Аутентификации на сервере нет.

---

## 6. Сборка (CMakeLists.txt)

### 6.1 ❌ Копирование `idk/assets` и `dream.json` не настроено
**Статус:** шага копирования в CMake нет, README описывает ручное копирование.

### 6.2 ✅ Строка `architecture` без `$`
**Статус:** исправлено в `5e4a6c6`.

### 6.3 ❌ Имена бинарников в README
**Статус:** README описывает `mainclient.exe`, CMake собирает `mpclient`/`mpserver`. Файлы `mainclient.exe` и `mainserver.exe` в корне (~9 МБ) устарели и закоммичены.

### 6.4 ❌ Компилятор жёстко задан
**Где:** `C:/msys64/ucrt64`, установка `CMAKE_CXX_COMPILER` после `project()`.

### 6.5 ❌ `NDEBUG` и `JPH_DISABLE_ASSERTS` глобально
**Статус:** Debug-сборка не отлаживается.

### 6.6 ❌ `JPH_SHARED_LIBRARY` задан глобально
**Статус:** при статическом Jolt возможны ошибки линковки.

### 6.7 ❌ Библиотеки по голому имени
**Статус:** `SDL2`, `enet`, `bgfx`, `bx`, `bimg` без `find_package`.

### 6.8 ❌ Submodule `bgfx.cmake/`, `tinygltf/`, `magic_enum/` не в репозитории
**Статус:** в корне их нет.

### 6.9 ❌ `-march=native`, `-fopenmp` без линковки, пустой `target_include_directories`, shaderc только для Windows
**Статус:** не изменено.

---

## 7. Гигиена и хрупкость

Открыто:
- Неинлайновые глобальные переменные и функции в заголовках (`rootDrawer.hpp`, `values.hpp`, `some.hpp`, `BoneMap.hpp`, `shaderloader.hpp`), включая `NoTextureFallback`.
- `some.hpp` использует `std::numbers`, `std::iota`, `std::function`, `std::memcpy`, `std::map`, `std::sort` без подключения заголовков.
- В `some.hpp` не найдены `getLocalTransform`, `getAccessorFloats`, `getAccessorIndices`. Возможно, в `ClientMeshImport.hpp`, которого я не читал.
- Магические индексы `Imported[0]`, `Imported[1]`, `Imported[4]`.
- `isA("...")` на каждый объект каждый кадр.
- Затенение `int m` в `generateBoneMapForInstancing`.
- `Flags8::make` и `Flags32::make` при `n > 7` и `n > 31` дают UB. Добавить `assert`.
- `_bindedWith` сравнивается с указателями на уничтоженные `MeshPart` при уничтожении владельца. Разыменования нет, поэтому безопасно, см. 10.10.

`issues.md` в корне описывает известные проблемы, ссылка в README. Рекомендуется связать его с этим файлом.

---

## 8. Не проверено

- `client/idk/handleEvent.hpp`, `dump.hpp`, `ClientMeshImport.hpp`.
- `engine/AssetManager/Handler.hpp`, `finalize.hpp`, `AssetTypes/`.
- `engine/instance/InstanceDeserialize.hpp`.
- Подклассы инстансов: `light/`, `model/`, `skinning/`, `constraint/`, `gui/`, `character/`, `script/`, `values/`, `Transformable/`.
- `engine/physics/`, `engine/scripting/`.
- `engine/structures/`, `engine/utils/` (кроме `lightDir.hpp`, `IDGenerator.hpp`).
- `server/` полностью.
- Полный список `client/shaders/` не сверен с C++ для всех проходов.

---

## 9. Что проверить на практике

1. `shaderc` на каждом `.sc` для всех бэкендов, проверить `.bin`.
2. Скопировать `idk/assets` рядом с клиентом и проверить AO.
3. Подключиться к пустому миру: клиент не должен падать.
4. Свернуть окно и восстановить.
5. `MeshPart → Model → SkinningBone`, удаление `Model`, `ClearGarbage` под AddressSanitizer.
6. Две кости с одинаковым `indice`, смена `indice` у непривязанной.
7. Вложенный `MeshPart` с костями.
8. Перенос кости из одного `MeshPart` в другой и наружу (см. 10.9).
9. Удаление `MeshPart` и проверка счётчика ассета (см. 4.4).
10. Bloom на DirectX 11 по стадиям: градиент UV на каждом проходе.

---

## 10. Новые пункты после ревизии

### 10.1 ❌ Соглашения о глубине и Y-флипе не учитывают бэкенд
См. 2.7. Главный пункт для OpenGL: небо, свет, AO, тени. Исправление: `u_DepthParams` с `homogeneousDepth` и `originBottomLeft`, `z = depth * 2 - 1` при `homogeneousDepth`, `uv.y` без флипа при `originBottomLeft`. Сопутствующее: `biasMatrix` и `Orto` строить по тем же флагам.

### 10.2 ❌ Bloom и AO на DirectX 11 не работают
**Наблюдение:** bloom выходит однотипными пикселями без прозрачности, при этом bright pass работает. AO не работает до и после введения blue noise.
**Гипотезы:** привязка текстур промежуточных проходов на D3D11, формат RT, различия HLSL и GLSL при сэмплировании, соглашение глубины. Проверять по стадиям: UV-градиент, формат `values.hpp`, вывод реконструированного Z.

### 10.3 ❌ `fs_transparency` на Vulkan
**Наблюдение:** на D3D11 `u_MeshParams[0].x` компилировался, потому что HLSL допускает `.x` у скаляра. В GLSL такого нет. Исправлено на `.x`, но проверить, рисуются ли прозрачные объекты на Vulkan.

### 10.4 ❌ `fs_post`: зависимость от `homogeneousDepth`
См. 2.7 и 10.1.

### 10.5 ✅ Регрессия `isAncestorOf` (исправлено)
**История:** в `56dbe72` и `2f97e81` `isAncestorOf` стал `other->isDescendantOf(this)`, инвертируя проверку скиннинга. В `abc3907` исправлено.

### 10.6 ✅ `seeWhatIWillLossIfRemove` не компилировался
**История:** в `44d05fd` ошибки `childrens` и вызов с одним аргументом. Исправлено в `de4041b`, `4fa63c2`: поле `children`, `std::vector<Instance*>&`.

### 10.7 ✅ Опечатка `Insatnce` в обработчике удаления
**Статус:** обработчик переписан на `onRemove` с `std::vector<Instance*>&`.

### 10.8 ✅ Неопределённое `indx` в ветке кости
**Статус:** исправлено в `4fa63c2`.

### 10.9 ❌ Перенос узла не снимает привязку старого `MeshPart`
**Где:** `Instance.hpp`, `appendChild`: `p->removeChild(i, false)` и `if (e) p->_onChildMoved.fire(i, "moved");`.
**Что:** при `e == false` не срабатывает `onRemove`, а `_onChildMoved` поднимается только на `p`, не по цепочке предков. Старый `MeshPart` не сбрасывает `slot` и `_bindedWith`. В новом `MeshPart` кость с владельцем не привяжется.
**Почему `e == false` не убрать:** в `appendChild` при `e == false` он нужен, чтобы не слать лишние события на переносе. Простое удаление параметра даст двойные события.
**Исправление:** в `appendChild` вызывать `p->removeChild(i, e)` и не слать отдельный `p->_onChildMoved.fire(i, "moved")`. Тогда старые предки получат полноценное `removed` с `onRemove`, новые — `moved` или `created`.
**Как проверить:** кость из `MeshPart` A в `MeshPart` B, затем обратно; кость наружу из `MeshPart`. После переноса должна работать анимация в новом месте, а в старом слот должен быть пуст.

### 10.10 ✅ Висячий владелец `_bindedWith`
**Статус:** принято. Кости уничтожаются вместе со своим `MeshPart`, `_bindedWith` только сравнивается, не разыменовывается. Кость, вынесенная до уничтожения владельца, получает сброс через `onRemove`.

---

## 11. Список коммитов, которые проверял

- `dc58710`: базовая ревизия.
- `56dbe72`: BoneMap в `Mesh`, null-проверки, framebuffer при ресайзе, `u_MeshParams` vec4, сэмплеры bloom.
- `2f97e81`: GLSL-совместимые шейдеры, `static_cast` для камеры, `isAncestorOf`.
- `5e4a6c6`: CMake `architecture`.
- `abc3907`: откат `isAncestorOf`.
- `44d05fd`: `issues.md`, `onDescendantRemoved`, `Flags` (не компилировалось).
- `de4041b`, `4fa63c2`: `Instance.hpp` и `BasePart.hpp`, `onRemove`.
- `9e47915`, `5eae76c`, `af2d95f`, `4fa63c2`: правки `_binded`, `Indice`, `_onBeforePropertyChanged`.
- `b00a4d7`: `_bindedWith` вместо `_binded`.
- `123ba1a`: `haveActiveAsset`, исправлен `unuse`.
- `8475260`: исправлены ошибки в ветках морфа и привязки.
