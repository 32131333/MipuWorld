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
#include "../structures/BinaryOrText.hpp"

#include "../utils/trash.hpp"

#include "InstancePointer.hpp"
#include "Signal.hpp"

using FunctionRawType = void(*)(); // Если когда-нибудь это станет возможным
using AnyTypeFunction = std::function<std::any(const std::vector<std::any>&)>;

using PropertyValue = std::variant<
	int, float, std::string, bool, std::nullptr_t,
	Vec3, Rotation, CFrame, Color4, InstancePointer,
	BinaryOrText
>;
		
// Функция для конвертации PropertyValue в JSON
nlohmann::json property_to_json(const PropertyValue& prop) {
	return std::visit([](auto&& arg) -> nlohmann::json {
		using T = std::decay_t<decltype(arg)>;
		if constexpr (std::is_same_v<T, std::string>) {
			auto j = nlohmann::json::parse("\"" + arg + "\"", nullptr, false, true);
    
    		if (j.is_discarded()) {
        		return nlohmann::json::binary(std::vector<uint8_t>(arg.begin(), arg.end()));
    		}
    
    		return j;
		}
		else if constexpr (std::is_same_v<T, int>) return arg;
		else if constexpr (std::is_same_v<T, float>) return arg;
		else if constexpr (std::is_same_v<T, bool>) return arg;
		else if constexpr (std::is_same_v<T, InstancePointer>) {
			return arg.toString();
		}
		else if constexpr (std::is_same_v<T, BinaryOrText>) {
			// Бинарные данные преобразуются в текст
			// по похожему на base64 алгоритму 

			// А если это текст...
			// будет текст
			return arg.toString();
		}
		else if constexpr (std::is_same_v<T, Color4>) {
			if (arg.fromBytes) return arg.toHEXString();
			else return arg.toFloatTypeString();
		}
		else if constexpr (std::is_same_v<T, Vec3>) {
			//return {{"x", arg.x}, {"y", arg.y}, {"z", arg.z}};
			return arg.toString();
		}
		else if constexpr (std::is_same_v<T, Rotation>) {
			//return {{"pitch", arg.pitch}, {"yaw", arg.yaw}, {"roll", arg.roll}};
			return arg.toString();
		}
		else if constexpr (std::is_same_v<T, CFrame>) {
			//return {
			//	{"x", arg.position.x}, {"y", arg.position.y}, {"z", arg.position.z},
			//	{"pitch", arg.rotation.pitch}, {"yaw", arg.rotation.yaw}, {"roll", arg.rotation.roll}
			//};
			return arg.toString();
		}
		/*else if constexpr (std::is_same_v<T, Instance>) {
			return "i:"+arg.InstanceID;
		}*/
		return nullptr;
	}, prop);
};

PropertyValue string_to_property(const nlohmann::json& val) {
    if (val.is_string()) {
        std::string s = val.get<std::string>();
        if (s.starts_with("v:")) return Vec3::fromString(s);
        if (s.starts_with("r:")) return Rotation::fromString(s);
        if (s.starts_with("cf:")) return CFrame::fromString(s);
        if (s.starts_with("#")) return Color4::fromHEXString(s);
        if (s.starts_with("colfloat:")) return Color4::fromFloatTypeString(s);
		if (s.starts_with("inst:")) return InstancePointer::fromString(s); // Я не знаю, как это прочитывать
        if (s.starts_with("binaryortext:")) return BinaryOrText::fromString(s);
		return s;
    }
    if (val.is_number_integer()) return val.get<int>();
    if (val.is_number_float()) return val.get<float>();
    if (val.is_boolean()) return val.get<bool>();
    
    return nullptr;
}

struct PropertyData {
	bool canLerp = false;
	bool ownableByPlayer = false;
	bool cannotBeDirty = false;
	//bool isReplicateable = true;
	StrictPropertyType type = StrictPropertyType::Null;
	long long lastChanged = 0;
	bool isStreaming = false;
	bool isStramingEarlyWent = false;
	PropertyValue lerpEnd = nullptr;
	bool lerping = false;
};

struct SideInfo {
	uint8_t Side = 0;
	uint64_t PlayerID = 0;
};

class Instance {
	protected:
		std::unordered_map<PropertyID, PropertyValue> RegisteredProperties;
		std::unordered_map<std::string, SoRawSignal*> SignalRegistry;
		std::unordered_map<std::string, AnyTypeFunction> anyRegisteredMethods;


		void registerProperty(PropertyID Name, PropertyValue defaultValue, PropertyData data = PropertyData{}) {
			this->RegisteredProperties[Name] = defaultValue;

    		StrictPropertyType determinedType = StrictPropertyType::Null;
    		if (std::holds_alternative<std::string>(defaultValue)) determinedType = StrictPropertyType::String;
    		else if (std::holds_alternative<float>(defaultValue)) determinedType = StrictPropertyType::Float;
    		else if (std::holds_alternative<int>(defaultValue)) determinedType = StrictPropertyType::Integer;
		    else if (std::holds_alternative<bool>(defaultValue)) determinedType = StrictPropertyType::Bool;
		    else if (std::holds_alternative<Vec3>(defaultValue)) determinedType = StrictPropertyType::Vector3;
		    else if (std::holds_alternative<Rotation>(defaultValue)) determinedType = StrictPropertyType::Rotation;
		    else if (std::holds_alternative<CFrame>(defaultValue)) determinedType = StrictPropertyType::CFrame;
		    else if (std::holds_alternative<Color4>(defaultValue)) determinedType = StrictPropertyType::Color;
		    else if (std::holds_alternative<InstancePointer>(defaultValue)) determinedType = StrictPropertyType::InstancePointer;
		    else if (std::holds_alternative<BinaryOrText>(defaultValue)) determinedType = StrictPropertyType::BinaryOrText;

		    this->PropertiesData[Name] = std::move(data);
			this->PropertiesData[Name].type = determinedType;
		}

		// фаллбэк
		void registerProperty(const std::string& Name, PropertyValue defaultValue, PropertyData data = PropertyData{}) {
			auto result = magic_enum::enum_cast<PropertyID>(Name);
			if (result.has_value()) {
				return registerProperty(result.value(), std::move(defaultValue), std::move(data));
			} else {
				throw std::out_of_range("Property ID doesnt exists");
			}
		}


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



		template<typename ClassType, typename T>
		registerProperty(const PropertyID& Name, T ClassType::* memberOffset, PropertyData data = PropertyData{}) {
			StrictPropertyType determinedType = StrictPropertyType::Null;
			
			if constexpr (std::is_same_v<T, std::string>) determinedType = StrictPropertyType::String;
			else if constexpr (std::is_same_v<T, float>) determinedType = StrictPropertyType::Float;
			else if constexpr (std::is_same_v<T, int>) determinedType = StrictPropertyType::Int;
			else if constexpr (std::is_same_v<T, bool>) determinedType = StrictPropertyType::Bool;
			else if constexpr (std::is_same_v<T, Vec3>) determinedType = StrictPropertyType::Vec3;
			else if constexpr (std::is_same_v<T, CFrame>) determinedType = StrictPropertyType::CFrame;
			else if constexpr (std::is_same_v<T, Color4>) determinedType = StrictPropertyType::Color;
			else if constexpr (std::is_same_v<T, InstancePointer>) determinedType = StrictPropertyType::InstancePointer;
			else throw std::runtime_error("Instance in initialization: Unsupported property type");

		    data = std::move(data);

			data.type = determinedType; // Важен для сетевой репликации и проверок некоторых вещей
			data.realType = typeid(T);// Сохраняет реальный тип, т.к. в структуру запишется сырой адрес void*
			data.realPointer = static_cast<void*>(addr);

			auto it = std::lower_bound(PropertiesData.begin(), PropertiesData.end(), Name,
    			[](const auto& element, const PropertyID& value) {
			        return element.first < value;
			    }
			);

			getOffsetPtr = [this]() -> void* {
		        ClassType* castedObj = static_cast<ClassType*>(this);
		        return static_cast<void*>(&(castedObj->*memberOffset));
		    };

			PropertiesData.insert(it, {Name, std::move(data)});
		}

		template<typename T>
		T* getProperty(const PropertyID& Name, bool dontlerping = false) {
			auto it = std::lower_bound(PropertiesData.begin(), PropertiesData.end(), Name,
    			[](const auto& element, const PropertyID& value) {
			        return element.first < value;
			    }
			);

			if (it != PropertiesData.end() && it->first == id) {
				if (typeid(T) != data.realType) throw std::runtime_error("Instance: Incorrect property type");

				const auto& data = it->second;
				if (data.lerping && data.canLerp && dontlerping) {
					// Без интерполяции. Если интерполируется, возвращается конечное значение из структуры
					return &std::get<T>(data.lerpEnd);
				}

				void* rawPtr = data.getVariablePtr(obj);
				return static_cast<T*>(rawPtr);
			}
			throw std::out_of_range("Property doesnt exists");
		}
		// Нужен и с std::variant со своим PropertyValue для других задач, но я это потом достану остатки из кода
		*/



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




		std::unordered_map<PropertyID, PropertyData> PropertiesData;
		std::vector<Instance*> children;
		std::vector<std::string> classNames;

		SideInfo* si = nullptr;

		// Даем Instance айди, которое важно для репликации
		uint64_t InstanceID;
		uint64_t ParentID;
		uint64_t OwnerID;

		uint16_t InstanceClassID = 0;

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
		Signal<Instance*, std::string> _onChildMoved;
		Signal<Instance*, std::string> _onChildMovedInRoot; // Вызывается только из Game
		Signal<Instance*> onMoved;
		Signal<Instance*, std::optional<Instance*>> _onOwnerChanged;
		Signal<PropertyID> onPropertyLerping;
		Signal<std::optional<Instance*>> onOwnerChanged;
		Signal<> onDestroy;
		Signal<Instance*, std::string> _onAny;

		/*std::string hllo() {
			return "Hewwo world :3!!";
		}*/
		Instance() {
			classNames.push_back("Instance");
			
			registerProperty("Name", std::string("Instance"));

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
			

			//registerMethod("___hllo", &Instance::hllo);
		}
		void born() {
			// Регистрирует самого себя
			// Функция вызывается в фабрике InstanceFactory.hpp
			// Это сделано т.к. класс ещё не успевает приобретать своё айди
			Instance::InstancesByID[this->InstanceID] = this;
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
					Instance& maybeOwner = root->getInstanceByID(this->OwnerID);
					setNewOwner(&maybeOwner, true);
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

		bool isA(std::string className) const {
			//return this->classNames.count(className) > 0;
		    auto it = std::find(this->classNames.begin(), this->classNames.end(), className);

    		return it != this->classNames.end();
		}

		bool isAncestorOf(Instance* other) {
			Instance* current = other;
			while (current != nullptr) {
				if (current == this) return true;
				current = current->Parent;
			}
			return false;
		}
		
		bool isDescendantOf(Instance* other) {
			return this->isAncestorOf(other);
		}

		Instance* findFisrtChild(std::string Name) {
			for (Instance* a : children) {
				if (std::get<std::string>(a->getCorrectlyProperty(PropertyID::Name)) == Name) return a;
			}
			return nullptr;
		}
		Instance* findFirstChildWhichIsA(std::string Name) {
			for (Instance* a : children) {
				if (a->isA(Name)) return a;
			}
			return nullptr;
		}

		Instance* getParentUntilIsA(std::string className) {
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

		void appendChild(Instance* i, bool e = true) {
			if (i->isAncestorOf(this)) { return; }
			
			bool hadChildEarly = false;

			i->ParentID = this->InstanceID;
			if (i->Parent != nullptr) {
				Instance* p = i->Parent;

				p->removeChild(i, false);
				if (e) {
					p->_onChildMoved.fire(i, "moved");
				}

				hadChildEarly = true;
			};
			i->Parent = this;
			children.push_back(i);

			if (e) {
				i->onMoved.fire(this);
				Instance* current = this;
				while (current != nullptr) {
					current->_onChildMoved.fire(i, hadChildEarly ? "moved" : "created");
					current = current->Parent;
				}
			}
		}
		void appendChild(Instance& i, bool e = true) {
			// Фолбэк
			return appendChild(&i, e);
		}
		
		void removeChild(Instance* i, bool e = true) {
			if (i->ParentID == this->InstanceID) {
				i->ParentID = 0;
				i->Parent = nullptr;
				children.erase(std::remove(children.begin(), children.end(), i), children.end());

				if (e) {
					i->onMoved.fire(nullptr);
					Instance* current = this;
					while (current != nullptr) {
						current->_onChildMoved.fire(i, "removed");
						current = current->Parent;
					}
				}
			}
		}
		void removeChild(Instance& i, bool e = true) {
			// Фолбэк
			return removeChild(&i, e);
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
        Instance& getInstanceByID(uint64_t id) {
			// Фаллбэк
			Instance* i = findInstanceByID(id);
			if (i) {
				return *i;
			}
			throw std::out_of_range("Instance not found :<");
        }

		bool propertyExists(PropertyID key) const {
			return this->RegisteredProperties.count(key) > 0;
		}
		// фаллбэк
		bool propertyExists(const std::string& key) const {
			auto result = magic_enum::enum_cast<PropertyID>(key);
			if (result.has_value()) {
				return propertyExists(result.value());
			} else {
				throw std::out_of_range("Property ID doesnt exists");
			}
		}

		const std::unordered_map<PropertyID, PropertyValue>& getPropertiesName() { return this->RegisteredProperties; };
		bool setProperty(PropertyID key, PropertyValue value, bool f = true, bool l = false, const std::string& whoami = "idk") {
			if (!propertyExists(key)) return false;

			if (f) {
				onBeforePropertyChanged.fire(key, whoami);

				Instance* current = this;
				while (current != nullptr) {
					current->_onBeforePropertyChanged.fire(this, key, whoami);
					current = current->Parent;
				}
			}
			
			if (l && PropertiesData[key].canLerp) {
				PropertiesData[key].lerping = true;
				PropertiesData[key].lerpEnd = value;
			} else {
				if (PropertiesData[key].lerping) {
					PropertiesData[key].lerping = false;
					PropertiesData[key].lerpEnd = nullptr;
				};
				this->RegisteredProperties[key] = value;
			}
			
			if (f) {
				onPropertyChanged.fire(key, whoami);
				onPropertyLerping.fire(key);
			
				Instance* current = this;
				while (current != nullptr) {
					current->_onPropertyChanged.fire(this, key, whoami);
					current = current->Parent;
				}
			}


			this->PropertiesData[key].lastChanged = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
			
			return true;
		}
		// фаллбэк
		bool setProperty(const std::string& key, PropertyValue value, bool f = true, bool l = false, const std::string& whoami = "idk") {
			auto result = magic_enum::enum_cast<PropertyID>(key);
			if (result.has_value()) {
				return setProperty(result.value(), value, f, l, whoami);
			} else {
				throw std::out_of_range("Property ID doesnt exists");
			}
		}

		PropertyValue& getCorrectlyProperty(PropertyID key) {
			if (!propertyExists(key)) throw std::out_of_range("Propetry not found :<");
			return this->RegisteredProperties[key];
		}
		
		// фаллбэк
		PropertyValue& getCorrectlyProperty(const std::string& key) {
			auto result = magic_enum::enum_cast<PropertyID>(key);
			if (result.has_value()) {
				return getCorrectlyProperty(result.value());
			} else {
				throw std::out_of_range("Property ID doesnt exists");
			}
		}
		
		PropertyValue& operator[](PropertyID key) {
			if (!propertyExists(key)) throw std::out_of_range("Propetry not found :<");
			if (PropertiesData[key].lerping) return PropertiesData[key].lerpEnd;
			return this->RegisteredProperties[key];
		}
		// фаллбэк
		PropertyValue& operator[](const std::string& key) {
			auto result = magic_enum::enum_cast<PropertyID>(key);
			if (result.has_value()) {
				return (*this)[result.value()];
			} else {
				throw std::out_of_range("Property ID doesnt exists");
			}
		}


		// Другая версия получения свойства
		PropertyValue* getVariantProperty(PropertyID key, bool getIfLerping = true, bool failIfNotExists = true) {
			if (!propertyExists(key)) {
				if (failIfNotExists) {
					throw std::out_of_range("Propetry not found :<");
				}
				return nullptr;
			}

			PropertyValue* v = &this->RegisteredProperties[key];
			// Крч, если значения нету или отсутствует, лучше заранее объявлять, как nullptr
			// иначе тут может быть ваще случайный мусор, приводящий к Segmentation Fault

			// Хотя тут лучше сократить и заранее написать адрес

			if (getIfLerping && PropertiesData[key].lerping) {
				v = &PropertiesData[key].lerpEnd;
			}

			return v;
		}

		
		// C++ онли апи
		template<typename A>
		A& getProperty(PropertyID key, bool getIfLerping = true) {
			auto* v = getVariantProperty(key, getIfLerping, true);

			if (auto* val = std::get_if<A>(*v)) {
				return *val;
    		} else {
        		// Если там не строка или пустота — программа не упадет
				std::string_view a = magic_enum::enum_name(key);
				std::cerr << "[System] Wait... The " << a << " property of " << classNames.back() << " isn't a correct type..." << std::endl;
				throw std::runtime_error("Instance Properties: Incorrect type");
    		}
		}
		
		// Сериализация(JSON)
		nlohmann::json toJSON() {
			nlohmann::json j;
			j["ClassName"] = this->classNames.back();
			j["InstanceID"] = this->InstanceID;
			j["ParentID"] = this->ParentID;
			j["OwnerID"] = this->OwnerID;
			
			// Свойства экземпляра в JSON
			for (auto const& [name, value] : RegisteredProperties) {
				std::string_view NameStr = magic_enum::enum_name(name);
				//if (!NameStr) continue;
				try {
					if (PropertiesData[name].lerping) {
						j["Properties"][NameStr] = property_to_json(PropertiesData[name].lerpEnd);
					} else {
						j["Properties"][NameStr] = property_to_json(value);
					}
				} catch(const std::exception& ex) {
					j["Properties"][NameStr] = std::string("[ Exception: ")
							 + ex.what() + 
							 std::string(" !!! ]");
				}
			}
			
			// Дети
			j["Children"] = nlohmann::json::array();
			for (Instance* i : children) {
				if (!i->local) j["Children"].push_back(i->toJSON());
			}
			
			return j;
		}





		/*void _trash() {
			if (trashed) return;
			trashed = true;
			getGarbage().push(this);
		}*/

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
		void destroy(bool d) {
			// Фолбэк
			// функция больше не содержит аргументов
			return destroy();
		}

		virtual void update(float dt) {
    		for (auto& [name, data] : PropertiesData) {
        		if (data.canLerp && data.lerping) {
					//std::cout << "[System] Lerping something :b" << std::endl;
        		    // Берем текущее значение и цель
        		    auto& current = RegisteredProperties[name];
    	    	    auto& target = data.lerpEnd;

					bool tooClose = false;

					float alpha = 1.0f - exp(-5.0f * dt);
					if (std::holds_alternative<Vec3>(target)) {
						this->RegisteredProperties[name] = 
							std::get<Vec3>(current)
								.lerp(std::get<Vec3>(target), alpha);
						tooClose = (
							std::get<Vec3>(this->RegisteredProperties[name])
							-
							std::get<Vec3>(target)
						).length() <= 0.01;
					}
					if (std::holds_alternative<CFrame>(target)) {
						this->RegisteredProperties[name] = 
							std::get<CFrame>(current)
								.lerp(std::get<CFrame>(target), alpha);
						tooClose = (
							std::get<CFrame>(this->RegisteredProperties[name]).position
							-
							std::get<CFrame>(target).position
						).length() <= 0.01;
					}

					if (tooClose) {
						this->RegisteredProperties[name] = data.lerpEnd;
						data.lerping = false;
						data.lerpEnd = nullptr;
					}


					onPropertyLerping.fire(name);
    		    }
    		}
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