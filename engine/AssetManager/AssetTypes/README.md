# AssetTypes
Краткие сведения о используемых типах. **Нулевые слоты** являются подтверждающими и лежат прямо в этой папке.

ВАЖНО!! Будьте осторожны с обращением к слотам

`auto* entity = a->Imported[...].get<Importer::EntityName>();`

## Mesh и Model
В основном опознает только gltf (и слабо его вариацию в JSON)

### Слоты:
0. `MipuWorldAssetManager::AssetTypes::Model::State` [в корне](./Model.hpp)
1. Свободен (планирутеся добавить мини-информацию о моделе)
2. Свободен (я не знаю, почему)
3. [Физ. тело](/engine/physics/mdlImport.hpp)
4. [Client-only модель: Текстуры, Вершины, Смещения, Кости и т.д.](/client/idk/ClientMeshImport.hpp) 

## image
В основе используется `stb_image.h`. Планируется расширить поддержку некими другими форматами, помимо него. В основном полезно только для клиента

### Слоты
0. `MipuWorldAssetManager::AssetTypes::Image::State` [в корне](./Image.hpp)
1. [Client-only изображения: Текстура(и всё)](/client/idk/ClientImageImport.hpp)
2. [Client-only: Отложенная загрузка ассета RmlUi, как в вебе](/client/rui/RmlTextureDefferedLoader.hpp)
3. Свободен
4. Свободен
