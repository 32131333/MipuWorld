#pragma once
/*

Пытется повторить иерархию Instance, подобная Roblox
Мне реализацию уже что-то в своем духе кидал Claude

Но есть проблемы:
1. Он слишком не учел ядро: он просто тупо пытался переписать все, что было поверхностно видно
2. В его реализации отсутствует какая-либо связка клиента с бэкендом

Поэтому здесь я пробую по-своему реализовать
Здесь будет представлен класс Instance - самый чистый вид экземпляра, который есть
И в целом все необходимое, что может быть

*/

#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <functional>
#include <chrono>
#include <cstdint>
#include <memory>
#include <typeindex>

#include <random>
#include <sstream>
#include <iomanip>
#include <optional>
#include <algorithm>
#include <variant>
#include <any>

#include <nlohmann/json.hpp>
#include "magic_enum.hpp"

#include "../packets.hpp"
#include "../binarypackets.hpp"

#include "../structures/coords.hpp"
#include "../structures/color.hpp"

#include "../utils/trash.hpp"

#include "InstancePointer.hpp"
#include "Signal.hpp"

#include "../assetmanager/AssetManager.hpp"

template<class> inline constexpr bool always_false_v = false;

using PropertyValue = std::variant<
	int, float, std::string, bool, std::nullptr_t,
	Vec3, Rotation, CFrame, Color4, InstancePointer
>;
using AnyTypeFunction = std::function<std::any(const std::vector<std::any>&)>;

struct PropertyData {
	bool canLerp = false;
	bool ownableByPlayer = false;
	bool cannotBeDirty = false;
	//bool isReplicateable = true;
	StrictPropertyType type = StrictPropertyType::Null;
	long long lastChanged = 0;
	bool isStreaming = false;
	bool isStramingEarlyWent = false;
	//PropertyValue lerpEnd = nullptr;
	bool lerping = false;

	//void* realPointer;
	std::type_index realType = typeid(int);
	size_t offset = 0;
	size_t lerpEndValueOffset = 0;

	bool bindedWithAssetManager = false;
	size_t assetPtrOffset = 0;
	size_t assetIdx = 0;
	bool haveActiveAsset = false;
};

template<typename T>
T string_to_property(const nlohmann::json& val) {
    if (val.is_string()) {
        std::string s = val.get<std::string>();
        if constexpr (std::is_same_v<T, Vec3>) return Vec3::fromString(s);
        else if constexpr (std::is_same_v<T, Rotation>) return Rotation::fromString(s);
        else if constexpr (std::is_same_v<T, CFrame>) return CFrame::fromString(s);
		else if constexpr (std::is_same_v<T, Color4>) {
	        if (s.starts_with("#")) return Color4::fromHEXString(s);
    	    if (s.starts_with("colfloat:")) return Color4::fromFloatTypeString(s);
		}
		else if constexpr (std::is_same_v<T, InstancePointer>) return InstancePointer::fromString(s);
		else if constexpr (std::is_same_v<T, std::string>) return s;
    }
	else {
		if constexpr (std::is_same_v<T, int>) {
			if (val.is_number_integer()) return val.get<int>();
			return 0;
		}
		if constexpr (std::is_same_v<T, unsigned int>) {
			if (val.is_number_integer()) return val.get<unsigned int>();
			return 0;
		}
		if constexpr (std::is_same_v<T, int8_t>) {
			if (val.is_number_integer()) return val.get<int8_t>();
			return 0;
		}
		if constexpr (std::is_same_v<T, uint8_t>) {
			if (val.is_number_integer()) return val.get<uint8_t>();
			return 0;
		}
		if constexpr (std::is_same_v<T, int16_t>) {
			if (val.is_number_integer()) return val.get<int16_t>();
			return 0;
		}
		if constexpr (std::is_same_v<T, uint16_t>) {
			if (val.is_number_integer()) return val.get<uint16_t>();
			return 0;
		}
		if constexpr (std::is_same_v<T, int64_t>) {
			if (val.is_number_integer()) return val.get<int64_t>();
			return 0;
		}
		if constexpr (std::is_same_v<T, uint64_t>) {
			if (val.is_number_integer()) return val.get<uint64_t>();
			return 0;
		}
		else if constexpr (std::is_same_v<T, float>) {
			if (val.is_number()) return val.get<float>();
			return 0.f;
		}
		else if constexpr (std::is_same_v<T, double>) {
			if (val.is_number()) return val.get<double>();
			return 0.f;
		}
		else if constexpr (std::is_same_v<T, bool>) {
			if (val.is_boolean()) return val.get<bool>();
			return false;
		}
	}

	// Если ничто не удовлетворено...
	// Я не знаю, что делать
	return T{};
}

struct SideInfo {
	uint8_t Side = 0;
	uint64_t PlayerID = 0;
};

class Instance {
	private:
		nlohmann::json property_data_to_json(Instance* i, PropertyID key, const PropertyData& prop) const {
			#define mkToString(Type) \
				return i->getProperty<Type>(key, true)->toString()
			#define doNot(Type) \
				return *i->getProperty<Type>(key, true)
	
			switch (prop.type) {
				case StrictPropertyType::CFrame: mkToString(CFrame);
				case StrictPropertyType::Rotation: mkToString(Rotation);
				case StrictPropertyType::Vector3: mkToString(Vec3);
				case StrictPropertyType::InstancePointer: mkToString(InstancePointer);
				case StrictPropertyType::Color: {
					Color4& col = *i->getProperty<Color4>(key);
			
					if (col.fromBytes) return col.toHEXString();
					else return col.toFloatTypeString();
				}
				case StrictPropertyType::Integer: doNot(int);
				case StrictPropertyType::UnsignedInteger: doNot(unsigned int);
				case StrictPropertyType::Integer8: doNot(int8_t);
				case StrictPropertyType::UnsignedInteger8: doNot(uint8_t);
				case StrictPropertyType::Integer16: doNot(int16_t);
				case StrictPropertyType::UnsignedInteger16: doNot(uint16_t);
				case StrictPropertyType::Integer64: doNot(int64_t);
				case StrictPropertyType::UnsignedInteger64: doNot(uint64_t);
				case StrictPropertyType::Float: doNot(float);
				case StrictPropertyType::Double: doNot(double);
				case StrictPropertyType::Bool: doNot(bool);
				case StrictPropertyType::String: {
					std::string& arg = *i->getProperty<std::string>(key);
					auto j = nlohmann::json::parse("\"" + arg + "\"", nullptr, false, true);
    
		    		if (j.is_discarded()) {
		        		return nlohmann::json::binary(std::vector<uint8_t>(arg.begin(), arg.end()));
		    		}
    
		    		return j;
				}
				default:
					return nullptr;
			}

			#undef mkToString
			#undef doNot
		};
	protected:
		std::unordered_map<std::string, SoRawSignal*> SignalRegistry;
		std::unordered_map<std::string, AnyTypeFunction> anyRegisteredMethods;

		/*
		// Вариант 0:
		// Сохранять свойства, как раньше, в std::unordered_map

		// Вариант 1: 
		// std::unordered_map<PropertyID, PropertyData> PropertiesData;


		// Вариант 2: std::vector<std::pair<PropertyID, PropertyData>> PropertiesData; 
		// 1. Вектор скорее предстоит отсортировать
		// 2. В отлчиии от мапа, в векторе данные плоские(хотя и в куче)
		// auto it = std::lower_bound(
		//   PropertiesData.begin(),
		//   PropertiesData.end(),
		//   [](const std::pair<uint8_t, std::string>& element, uint8_t value) {
		//     return element.first < value;
		//   }
		// );

		// void*(*getOffsetPtr)() = nullptr;



		template<class> inline constexpr bool always_false_v = false;

		template <typename T>
		constexpr StrictPropertyType determinePropertyType() {
		    if constexpr (std::is_same_v<T, std::string>) return StrictPropertyType::String;
		    else if constexpr (std::is_same_v<T, float>) return StrictPropertyType::Float;
		    else if constexpr (std::is_same_v<T, int>) return StrictPropertyType::Int;
		    else if constexpr (std::is_same_v<T, bool>) return StrictPropertyType::Bool;
		    else if constexpr (std::is_same_v<T, Vec3>) return StrictPropertyType::Vec3;
		    else if constexpr (std::is_same_v<T, CFrame>) return StrictPropertyType::CFrame;
		    else if constexpr (std::is_same_v<T, Color4>) return StrictPropertyType::Color;
		    else if constexpr (std::is_same_v<T, InstancePointer>) return StrictPropertyType::InstancePointer;
		    else {
		        // Вернёт ошибку ещё на этапе компиляции
				// Либо полный ноль :p
		        static_assert(always_false_v<T>, "Instance: Unsupported property type");
		        return StrictPropertyType::Null; 
		    }
		}

		template<typename ClassType, typename T>
		void registerProperty(const PropertyID& Name, T ClassType::* memberOffset, PropertyData data = PropertyData{}) {
			constexpr StrictPropertyType determinedType = determinePropertyType<T>();

		    data = std::move(data);




			data.type = determinedType; // Важен для сетевой репликации и проверок некоторых вещей
			data.realType = std::type_index(typeid(T));

			data.offset = static_cast<std::size_t>(
    			reinterpret_cast<std::uintptr_t>(&(reinterpret_cast<ClassType const volatile*>(0)->*memberOffset))
			);

			auto it = std::lower_bound(PropertiesData.begin(), PropertiesData.end(), Name,
    			[](const auto& element, const PropertyID& value) {
			        return element.first < value;
			    }
			);


			PropertiesData.insert(it, {Name, std::move(data)});
		}


		PropertyData getPropertyData(const PropertyID& Name) {
			auto it = std::lower_bound(PropertiesData.begin(), PropertiesData.end(), Name,
    			[](const auto& element, const PropertyID& value) {
			        return element.first < value;
			    }
			);
				
			if (it != PropertiesData.end() && it->first == Name) {
				return it->second;
			}

			throw std::out_of_range("Property doesnt exists");
		}

		template<typename T>
		T* getProperty(const PropertyData& data, bool dontlerping = false) {
			if (std::type_index(typeid(T)) != data.realType) throw std::runtime_error("Instance: Incorrect property type");

			if (data.lerping && data.canLerp && dontlerping) {
				// Без интерполяции. Если интерполируется, возвращается конечное значение из структуры
				return &std::get<T>(data.lerpEnd);
			}

			return reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(this) + data.offset);
		}

		template<typename T>
		T* getProperty(const PropertyID& Name, bool lerping) {
			const auto& data = getPropertyData(Name);
			return getProperty<T>(data, lerping);
		}

		*/

		std::vector<std::pair<PropertyID, PropertyData>> PropertiesData;

		template <typename T>
		constexpr StrictPropertyType determinePropertyType() {
		    if constexpr (std::is_same_v<T, std::string>) return StrictPropertyType::String;
		    else if constexpr (std::is_same_v<T, float>) return StrictPropertyType::Float;
		    else if constexpr (std::is_same_v<T, int>) return StrictPropertyType::Integer;
		    else if constexpr (std::is_same_v<T, unsigned int>) return StrictPropertyType::UnsignedInteger;
		    else if constexpr (std::is_same_v<T, int8_t>) return StrictPropertyType::Integer8;
		    else if constexpr (std::is_same_v<T, uint8_t>) return StrictPropertyType::UnsignedInteger8;
		    else if constexpr (std::is_same_v<T, int16_t>) return StrictPropertyType::Integer16;
		    else if constexpr (std::is_same_v<T, uint16_t>) return StrictPropertyType::UnsignedInteger16;
		    else if constexpr (std::is_same_v<T, int64_t>) return StrictPropertyType::Integer64;
		    else if constexpr (std::is_same_v<T, uint64_t>) return StrictPropertyType::UnsignedInteger64;
		    else if constexpr (std::is_same_v<T, bool>) return StrictPropertyType::Bool;
		    else if constexpr (std::is_same_v<T, Vec3>) return StrictPropertyType::Vector3;
		    else if constexpr (std::is_same_v<T, CFrame>) return StrictPropertyType::CFrame;
		    else if constexpr (std::is_same_v<T, Color4>) return StrictPropertyType::Color;
		    else if constexpr (std::is_same_v<T, InstancePointer>) return StrictPropertyType::InstancePointer;
		    else {
		        // Вернёт ошибку ещё на этапе компиляции
				// Либо полный ноль :p
		        static_assert(always_false_v<T>, "Instance: Unsupported property type");
		        return StrictPropertyType::Null; 
		    }
		}

		template<typename ClassType, typename T>
		void registerProperty(const PropertyID& Name, T ClassType::* memberOffset, PropertyData data = PropertyData{}, T ClassType::* lerpEndMemberOffset = nullptr) {
			constexpr StrictPropertyType determinedType = determinePropertyType<T>();

		    data = std::move(data);




			data.type = determinedType; // Важен для сетевой репликации и проверок некоторых вещей
			data.realType = std::type_index(typeid(T));

			data.offset = static_cast<std::size_t>(
    			reinterpret_cast<std::uintptr_t>(&(reinterpret_cast<ClassType const volatile*>(0)->*memberOffset))
			);

			if (lerpEndMemberOffset != nullptr) {
				data.canLerp = true;
				data.lerpEndValueOffset = static_cast<size_t>(
					reinterpret_cast<std::uintptr_t>(&(reinterpret_cast<ClassType const volatile*>(0)->*lerpEndMemberOffset))
				);
			} else {
				if (data.canLerp) {
					data.canLerp = false; // Грубая тезническая ошибка
					std::cerr << "[System] Warning!!!!!! U did the wrong property registration with the lerping (looks like u just have made a.canLerp = true)" << std::endl;
				}
			}

			auto it = std::lower_bound(PropertiesData.begin(), PropertiesData.end(), Name,
    			[](const auto& element, const PropertyID& value) {
			        return element.first < value;
			    }
			);


			PropertiesData.insert(it, {Name, std::move(data)});
		}

		template<typename ClassType>
		void bindPropertyWithAsset(const PropertyID& key, MipuWorldAssetManager::Asset* ClassType::* assetptr = nullptr) {
			auto& prop = getPropertyData(key);
			if (prop.type == StrictPropertyType::String) {
				prop.bindedWithAssetManager = true;
				prop.assetPtrOffset = static_cast<size_t>(
					reinterpret_cast<std::uintptr_t>(&(reinterpret_cast<ClassType const volatile*>(0)->*assetptr))
				);
			} else {
				throw std::runtime_error("Proptype is not a string");
			}
		}

		void registerSignal(const std::string& Name, SoRawSignal* s) {
			SignalRegistry[Name] = s;
		}



		template<typename Returning, typename... Args>
		void registerMethod(const std::string& funcName, Returning(Instance::*func)(Args...)) {
			auto callback = [func, this](const std::vector<std::any>& anyargs) -> std::any {
        		if (anyargs.size() < sizeof...(Args)) {
		            throw std::runtime_error("Not enough args");
		        }

				// any_caster из utils/trash.hpp
				// если что
				// просто и так много кода в классе
				// надо кудато убрать
            	auto unpack_and_call = [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                	// std::invoke автоматически вызовет метод у объекта this,
	                // передав туда распакованные аргументы
	                return std::invoke(func, this, any_caster::cast<Args>(anyargs[Is])...);
    	        };


		        if constexpr (std::is_void_v<Returning>) {
                	unpack_and_call(std::make_index_sequence<sizeof...(Args)>{});
	                return std::any{};
	            } else {
    	            Returning result = unpack_and_call(std::make_index_sequence<sizeof...(Args)>{});
	                return std::any(result);
	            }
			};

			anyRegisteredMethods[funcName] = callback;
		}

		void fillDescendants(Instance* node, std::vector<Instance*>& result) {
			for (Instance* child : node->children) {
				result.push_back(child);      // Добавляем ребенка
				fillDescendants(child, result); // Идем глубже к его детям
			}
		}

		static inline std::unordered_map<uint64_t, Instance*> InstancesByID;

		static std::vector<Instance*>& getGarbage() {
        	static std::vector<Instance*> garbage;
        	return garbage;
    	}
	public:
		// Отложенное удаление
		static void ClearGarbage() {
			auto& Garbage = getGarbage();
			if (Garbage.empty()) return;
			for (auto g : Garbage) {
				delete g;
			}
			Garbage.clear();
		};




		//std::unordered_map<PropertyID, PropertyData> PropertiesData;
		std::vector<Instance*> children;
		std::vector<std::string> classNames;

		SideInfo* si = nullptr;

		// Даем Instance айди, которое важно для репликации
		uint64_t InstanceID;
		uint64_t ParentID = 0;
		uint64_t OwnerID = 0;

		uint16_t InstanceClassID;

		Instance* Owner = nullptr; // Тот, кто может реплицировать свойства
		
		bool destroyable = true; // Объект может уничтожить кто-нибдуь извне(например, скрипт)
		bool saveable = true; // Я незн
		bool destroying = false; // Уничтожен/уничтожается
		bool local = false; // Объект локальный и не реплицируется
		//bool trashed = false; // Готовится к удалению
		bool core = false; // Элемент является корневым и он не может быть удалён при каких-нибудь обстоятельствах
		
		Instance* Parent = nullptr;
		
		Signal<PropertyID, std::string> onBeforePropertyChanged;
		Signal<PropertyID, std::string> onPropertyChanged;
		Signal<Instance*, PropertyID, std::string> _onPropertyChanged;
		Signal<Instance*, PropertyID, std::string> _onBeforePropertyChanged;
		Signal<Instance*, InstanceMoveType> _onChildMoved;
		Signal<Instance*, InstanceMoveType> _onChildMovedInRoot; // Вызывается только из Game
		Signal<Instance*> onMoved;
		Signal<Instance*, std::optional<Instance*>> _onOwnerChanged;
		Signal<PropertyID> onPropertyLerping;
		Signal<std::optional<Instance*>> onOwnerChanged;
		Signal<> onDestroy;
		Signal<Instance*, std::string> _onAny;

		Signal<std::vector<Instance*>&> onRemove;
		Signal<std::vector<Instance*>&> onAdd;

		/*std::string hllo() {
			return "Hewwo world :3!!";
		}*/

		std::string name = "Instance";

		Instance() {
			classNames.push_back("Instance");

			registerProperty(PropertyID::Name, &Instance::name);

			registerSignal("onPropertyChanged", static_cast<SoRawSignal*>(&onPropertyChanged));
			registerSignal("onBeforePropertyChanged", static_cast<SoRawSignal*>(&onBeforePropertyChanged));
			registerSignal("onMoved", static_cast<SoRawSignal*>(&onMoved));
			registerSignal("onDestroy", static_cast<SoRawSignal*>(&onDestroy));
			registerSignal("onOwnerChanged", static_cast<SoRawSignal*>(&onOwnerChanged));

			registerSignal("onDescendantPropertyChanged", static_cast<SoRawSignal*>(&_onPropertyChanged));
			registerSignal("onDescendantBeforyPropertyChanged", static_cast<SoRawSignal*>(&_onBeforePropertyChanged));
			registerSignal("onDescendantMoved", static_cast<SoRawSignal*>(&_onChildMoved));
			registerSignal("onDescendantOwnerChanged", static_cast<SoRawSignal*>(&_onOwnerChanged));
			registerSignal("onPropertyLerping", static_cast<SoRawSignal*>(&onPropertyLerping));

			registerSignal("onRemove", static_cast<SoRawSignal*>(&onRemove));
			registerSignal("onAdd", static_cast<SoRawSignal*>(&onAdd));
			

			//registerMethod("___hllo", &Instance::hllo);
		}
		void born() {
			// Регистрирует самого себя
			// Функция вызывается в фабрике InstanceFactory.hpp
			// Это сделано т.к. класс ещё не успевает приобретать своё айди
			Instance::InstancesByID[this->InstanceID] = this;
		}


		PropertyData& getPropertyData(const PropertyID& Name) {
			auto it = std::lower_bound(PropertiesData.begin(), PropertiesData.end(), Name,
    			[](const auto& element, const PropertyID& value) {
			        return element.first < value;
			    }
			);
				
			if (it != PropertiesData.end() && it->first == Name) {
				return it->second;
			}

			throw std::out_of_range("Property doesnt exists");
		}

		template<typename T>
		T* getProperty(const PropertyData& data, bool dontLerping = false) {
			if (std::type_index(typeid(T)) != data.realType) throw std::runtime_error("Instance: Incorrect property type");

			if (dontLerping && data.canLerp) {
				T* result = reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(this) + data.lerpEndValueOffset);
				return result;
			}

			T* result = reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(this) + data.offset);
			return result;
		}

		template<MipuWorldAssetManager::AssetType awaitedType = MipuWorldAssetManager::AssetType::IDK>
		MipuWorldAssetManager::Asset** getAsset(const PropertyData& propData) {
			if (!propData.bindedWithAssetManager) return nullptr;

			auto* r = reinterpret_cast<MipuWorldAssetManager::Asset**>(reinterpret_cast<uint8_t*>(this) + propData.assetPtrOffset);
			if constexpr (awaitedType != MipuWorldAssetManager::AssetType::IDK) {
				if (*r && (*r)->confirmedType != awaitedType) return nullptr; // Тип не подтверждён
			}
			return r;
		}

		template<typename T>
		T* getProperty(const PropertyID& Name, bool dontLerping = false) {
			const auto& data = getPropertyData(Name);
			return getProperty<T>(data);
		}


		std::any callAny(const std::string& funcName, const std::vector<std::any>& args) {
			auto it = anyRegisteredMethods.find(funcName);
			if (it == anyRegisteredMethods.end()) {
				throw std::runtime_error("Type-Erased method is not defined :P");
			}

			return it->second(args);
		}

		const std::vector<Instance*>& getChildren() {
			// Блокирует любую мутацию, короче
			return children;
		}

		const auto& getSignalRegistry() {
			return SignalRegistry;
		}

		const auto& getTypeErasedFunctions() {
			return anyRegisteredMethods;
		}

		void setNewOwner(std::optional<Instance*> i = std::nullopt, bool e = false) {
			this->Owner = i.value_or(nullptr);

			if (this->Owner != nullptr) { this->OwnerID = this->Owner->InstanceID; }
			else { this->OwnerID = 0; }

			if (e) {
				this->onOwnerChanged.fire(i);		
				Instance* current = this;
				while (current != nullptr) {
					current->_onOwnerChanged.fire(this, i);
					current = current->Parent;
				}
			}
		}
		Instance* getOwner() {
			if (!this->Owner && this->OwnerID == 0) return nullptr;
			if (this->Owner) return this->Owner;
			if (this->OwnerID > 0) {
				Instance* root = this;
				if (root->Parent != nullptr) root = this->getRoot();
				try {
					Instance* maybeOwner = findInstanceByID(this->OwnerID);
					setNewOwner(maybeOwner, true);
					return this->Owner;
				} catch(...) {
					return nullptr;
				}
			}
			return nullptr;
		}

		SideInfo* whoami() {
			Instance* i = this;
			while (i->Parent != nullptr) {
				i = i->Parent;
			}
			return i->si;
		}

		bool isOwnedBy(std::optional<uint64_t> iid = std::nullopt) {
			if (!iid.has_value()) return this->getOwner() == nullptr;
			if (this->getOwner() == nullptr) return iid.value() == 0;
			return this->getOwner()->InstanceID == iid.value();
		}

		bool isA(const std::string& className) const {
		    auto it = std::find(this->classNames.begin(), this->classNames.end(), className);

    		return it != this->classNames.end();
		}

		bool isDescendantOf(Instance* other) {
			Instance* current = other;
			while (current != nullptr) {
				if (current == this) return true;
				current = current->Parent;
			}
			return false;
		}
		
		bool isAncestorOf(Instance* other) {
			return this->isDescendantOf(other);
		}

		Instance* findFisrtChild(const std::string& Name) {
			for (Instance* a : children) {
				if (a->name == Name) return a;
			}
			return nullptr;
		}
		Instance* findFirstChildWhichIsA(const std::string& Name) {
			for (Instance* a : children) {
				if (a->isA(Name)) return a;
			}
			return nullptr;
		}

		Instance* getParentUntilIsA(const std::string& className) {
			Instance* current = this->Parent;
			while (current != nullptr) {
				if (current->isA(className)) {
					return current;
				}
				current = current->Parent;
			}
			return nullptr;
		}

		Instance* getRoot() {
			Instance* current = this;
			while (current->Parent != nullptr) {
				current = current->Parent;
			};
			return current;
		}
		
		std::vector<Instance*> getDescendants() {
			std::vector<Instance*> all;
			fillDescendants(this, all);
			return all;
		}



		void getSubtree(Instance* i, std::vector<Instance*>& out) {
			out.push_back(i);
			for (auto* c : i->children) {
				getSubtree(c, out);
			}
		};

		// Находит общего родителя для двух инстансов
		// Сложность O(N+M)
		Instance* getCommonParent(Instance* i1, Instance* i2) {
		    Instance* p1 = i1;
		    Instance* p2 = i2;

		    while (p1 != p2) {
        		p1 = (p1 == nullptr) ? i2 : p1->Parent;
		        p2 = (p2 == nullptr) ? i1 : p2->Parent;
		    }

		    return p1;
		}

		void appendChild(Instance* i, bool e = true) {
			/*
			if (i == nullptr) {
				// Непонятная ошибка непонятнго происхождения: Почему-то в каком-то месте программа пытается прочитать nullptr
				// Я не знаю, где
				throw std::runtime_error("Tried to append non-existing Instance (their pointer is null)");
			}
			*/

			if (i->isAncestorOf(this)) { return; }
			

			Instance* commonParent = nullptr;
			std::vector<Instance*> whatIWillGet;
			getSubtree(i, whatIWillGet);


			if (i->Parent != nullptr) {
				Instance* p = i->Parent;

				commonParent = getCommonParent(p, this);

				p->removeChild(i, e, commonParent);
				//if (e) {
				//	p->_onChildMoved.fire(i, "moved");
				//}
			};
			i->ParentID = this->InstanceID;
			i->Parent = this;
			children.push_back(i);


			i->onMoved.fire(this);
			Instance* current = this;
			while (current != commonParent) {
				if (e) current->_onChildMoved.fire(i, InstanceMoveType::Created); // Относительно этого парента инстанс "появилсяя"
				current->onAdd.fire(whatIWillGet);

				current = current->Parent;
			}
			if (commonParent != nullptr) {
				while (current != nullptr) {
					if (e) current->_onChildMoved.fire(i, InstanceMoveType::Moved); // Относительно него он просто переместился. Он его не потерял, не получил
					
					current = current->Parent;
				}
			}
		}
		
		void removeChild(Instance* i, bool e = true, Instance* commonParent = nullptr) {
			if (i->ParentID == this->InstanceID) {
				i->ParentID = 0;
				i->Parent = nullptr;
				children.erase(std::remove(children.begin(), children.end(), i), children.end());


				
				std::vector<Instance*> whatIWillLoss;
				getSubtree(i, whatIWillLoss);

				if (e && !commonParent) i->onMoved.fire(nullptr);
					
				Instance* current = this;
				while (current != commonParent) {
					if (e) current->_onChildMoved.fire(i, InstanceMoveType::Removed);
					current->onRemove.fire(whatIWillLoss);

					current = current->Parent;
				}
			}
		}

		void fireOnAny(std::string data) {
			Instance* current = this;
			while (current != nullptr) {
				current->_onAny.fire(this, data);
				current = current->Parent;
			}
		}

        static Instance* findInstanceByID(uint64_t id) {
            /*if (Instance::InstancesByID.count(id)) {
                return Instance::InstancesByID[id];
            }*/
			auto it = Instance::InstancesByID.find(id);
			if (it != Instance::InstancesByID.end()) {
				return it->second;
			}

			return nullptr;
        }

		const std::vector<std::pair<PropertyID, PropertyData>>& getPropertiesData() { return this->PropertiesData; };

		template<typename T>
		void setProperty(PropertyID key, T value, bool f = true, bool l = false, const std::string& whoami = "idk") {
			auto& data = getPropertyData(key);
			T* ptr = getProperty<T>(data);

			T* leptr = nullptr;
			if (data.canLerp) {
				leptr = getProperty<T>(data, true);
			}
			
			// Рефлексия выглядит таким красивым OvO
			if constexpr(std::is_same_v<T, std::string>) {
				if (data.bindedWithAssetManager) {
					auto* assetPtr = getAsset(data);

					if (!ptr->empty()) {
						MipuWorldAssetManager::unuse(data.assetIdx);
						*assetPtr = nullptr;
						data.assetIdx = 0;
						data.haveActiveAsset = false;
					}
					if (!value.empty()) {
						auto p = MipuWorldAssetManager::use(value);
						*assetPtr = p.second;
						data.assetIdx = p.first;
						data.haveActiveAsset = true;
					}
				}
			}


			if (f) {
				onBeforePropertyChanged.fire(key, whoami);

				Instance* current = this;
				while (current != nullptr) {
					current->_onBeforePropertyChanged.fire(this, key, whoami);
					current = current->Parent;
				}
			}

#if defined(CLIENT)
			if (l && data.canLerp) {
				data.lerping = true;
				*leptr = value;
			} else {
				if (data.lerping) {
					data.lerping = false;
				}
				*ptr = value;
				if (leptr != nullptr) *leptr = value;
			}
#else
			// Для сервера.
			// Интерполяция будет лишней нагрузкой, поэтому достаточно применить сами данные
			*ptr = value;
			if (leptr != nullptr) *leptr = value;
#endif

			if (f) {
				onPropertyChanged.fire(key, whoami);
				onPropertyLerping.fire(key);
			
				Instance* current = this;
				while (current != nullptr) {
					current->_onPropertyChanged.fire(this, key, whoami);
					current = current->Parent;
				}
			}

			data.lastChanged = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
		}

		inline void setProperty(PropertyID key, const char* value, bool f = true, bool l = false, const std::string& whoami = "idk") {
			return setProperty<std::string>(key, value ? value : "", f, l, whoami);
		}
		
		
		// Сериализация(JSON)
		nlohmann::json toJSON(bool f = false) {
			nlohmann::json j;
			j["ClassName"] = this->classNames.back();
			j["InstanceID"] = this->InstanceID;
			j["ParentID"] = this->ParentID;
			j["OwnerID"] = this->OwnerID;
			
			// Свойства экземпляра в JSON
			for (auto const& [key, data] : PropertiesData) {
				std::string_view NameStr = magic_enum::enum_name(key);

				//if (!NameStr) continue;
				try {
					j["Properties"][NameStr] = property_data_to_json(this, key, data);
				} catch(const std::exception& ex) {
					j["Properties"][NameStr] = std::string("[ Exception: ")
							 + ex.what() + 
							 std::string(" !!! ]");
				}
			}
			
			// Дети
			j["Children"] = nlohmann::json::array();
			for (Instance* i : children) {
				if (!i->local || f) j["Children"].push_back(i->toJSON());
			}
			
			return j;
		}

		void destroy() {
			if (destroying) return;
			
			destroying = true;
 
			this->onDestroy.fire();

			if (Parent) {
				Parent->removeChild(this);
			}

			auto childrenCopy = children;
	        for (Instance* child : childrenCopy) {
    	        child->destroy();
        	}

			//if (d) delete this;
			getGarbage().push_back(this);
		}

		virtual void update(float dt) {
			#define INTERPOLATED(Type, RealType) \
				case StrictPropertyType::Type: { \
					bool tooClose = false; \
					\
					RealType* d = getProperty<RealType>(data); \
					RealType* end = getProperty<RealType>(data, true); \
					\
					RealType interpolated = d->lerp(*end, alpha); \
					\
					tooClose = (interpolated - *end).length() <= 0.01; \
					\
					*d = interpolated; \
					\
					if (tooClose) { \
						*d = *end; \
						data.lerping = false; \
					} \
					\
					onPropertyLerping.fire(name);\
					break; \
				} 

			// lerp > Result = Start + (End - Start) * t
			#define INTERPOLATED_PRIMITIVE(Type, RealType) \
				case StrictPropertyType::Type: { \
					bool tooClose = false; \
					\
					RealType* d = getProperty<RealType>(data); \
					RealType* end = getProperty<RealType>(data, true); \
					\
					RealType interpolated = std::lerp(*d, *end, alpha); \
					\
					tooClose = std::abs(interpolated - *end) <= 0.01; \
					\
					*d = interpolated; \
					\
					if (tooClose) { \
						*d = *end; \
						data.lerping = false; \
					} \
					\
					onPropertyLerping.fire(name);\
					break; \
				}

#if defined(CLIENT)	
    		for (auto& [name, data] : PropertiesData) {
        		if (data.canLerp && data.lerping) {
					float alpha = 1.0f - exp(-5.0f * dt);

					switch (data.type) {
						INTERPOLATED(Vector3, Vec3)
						INTERPOLATED(CFrame, CFrame)
						INTERPOLATED_PRIMITIVE(Float, float)
					}
    		    }
    		}
#endif
			
			#undef INTERPOLATED
			#undef INTERPOLATED_PRIMITIVE
			
    		// Рекурсия по детям
    		for (auto child : children) child->update(dt);
		}

		virtual ~Instance() {
			// Окончательное удаление
			InstancesByID.erase(this->InstanceID);

			for (auto child : children) {
        		child->Parent = nullptr; 
        		delete child; 
    		}
    		children.clear();


			// АССЕТЫ САМИ СЕБЯ НЕ ОСВОБОДЯТ
			for (auto& pd : PropertiesData) {
				auto& data = pd.second;
				if (data.bindedWithAssetManager && data.haveActiveAsset) {
					MipuWorldAssetManager::unuse(data.assetIdx);
				}
			}
		};
};






// InstancePointer.hpp
inline Instance* InstancePointer::resolve() const {
    return Instance::findInstanceByID(InstanceID);
}
/*inline void InstancePointer::whenNoOnePointAnymore(uint64_t InstanceID) {
	Instance* i = Instance::findInstanceByID(InstanceID);
	if (!i) return; // Объект был удалён или больше не существует

	// Проверяем на сироту
	if (i->Parent == nullptr && i->core == false) {
		// Сирота. Не являтеся корневым элементом
		i->destroy(true); // Окончательное удаление
	}
}*/