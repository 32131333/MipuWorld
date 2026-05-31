#include "engine/instance/Instance.hpp"
#include "engine/instance/TheAnotherInstance.hpp"
#include "engine/instance/part/BasePart.hpp"
#include <iostream>
#include <string>
#include <vector>

#include "engine/structures/coords.hpp"
#include "engine/structures/color.hpp"

int main() {
	auto onChange = [](std::string any) {
		std::cout << "Event fired for something: " << any << std::endl;
	};
	auto onInCoreChange = [](Instance* child, std::string any) {
		std::cout << "Event fired from in Core instance in " << std::get<std::string>((*child)["Name"]) << ": " << any << std::endl;
	};
	
	Instance core = Instance();
	core.onPropertyChanged.connect(onChange);
	core._onPropertyChanged.connect(onInCoreChange);
	//core["Name"] = std::string("Core");
	core.setProperty("Name", std::string("Core"));
	
	std::cout << "Created instance: " << std::get<std::string>(core["Name"]) << "(" << core.InstanceID << ")" << std::endl;
	
	BasePart inst1 = BasePart();
	inst1.onPropertyChanged.connect(onChange);
	inst1.setProperty("Color", Color4::fromHEXString("#E0B0FF"));
	//inst1["Name"] == std::string("Instance"); проверка значения по-умолчанию
	Instance inst2 = Instance();
	inst2.onPropertyChanged.connect(onChange);
	//inst2["Name"] = std::string("Instance1");
	inst2.setProperty("Name", std::string("Instance1"));
	Instance inst3 = Instance();
	inst3.onPropertyChanged.connect(onChange);
	inst3.setProperty("Name", std::string("Instance2"));
	//inst3["Name"] = std::string("Instance2");
	TheAnotherInstance inst4 = TheAnotherInstance();
	//auto& inst4 = Instances["TheAnotherInstance"]();
	inst4.onPropertyChanged.connect(onChange);
	inst4.setProperty("Name", std::string("Instance3"));
	//inst4["Name"] = std::string("Instance3");
	
	core.appendChild(inst1);
	inst1.appendChild(inst2);
	inst4.appendChild(inst3);
	core.appendChild(inst4);
	
	/*std::cout << std::get<std::string>(core["Name"]) << " is the child instance of " << std::get<std::string>((*core.Parent)["Name"]) << std::endl;
	std::cout << std::get<std::string>(inst1["Name"]) << " is the child instance of " << std::get<std::string>((*inst1.Parent)["Name"]) << std::endl;
	std::cout << std::get<std::string>(inst2["Name"]) << " is the child instance of " << std::get<std::string>((*inst2.Parent)["Name"]) << std::endl;
	std::cout << std::get<std::string>(inst3["Name"]) << " is the child instance of " << std::get<std::string>((*inst3.Parent)["Name"]) << std::endl;
	std::cout << std::get<std::string>(inst4["Name"]) << " is the child instance of " << std::get<std::string>((*inst4.Parent)["Name"]) << std::endl;*/
	
	std::cout << std::endl << std::endl << "Descendants:" << std::endl;
	
	for (Instance* inst1 : core.getDescendants()) {
		std::cout << std::get<std::string>((*inst1)["Name"]) << "(" << inst1->InstanceID << ")" << " is the child instance of " << std::get<std::string>((*inst1->Parent)["Name"]) << std::endl;
	}
	
	inst4.addTick(240424);
	inst4.addTick(10000);
	
	std::cout << std::endl << std::endl << std::endl << (std::get<Vec3>(inst4["dasdas"]).toString()) << std::endl << std::get<int>(inst4["Tick"]) << std::endl;
	
	std::cout << std::endl << std::endl << "JSON:" << std::endl << core.toJSON().dump(4) << std::endl << std::endl;
	
	return 0;
}