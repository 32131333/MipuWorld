#include "engine/instance/InstanceClasses.hpp"
#include "engine/instance/InstanceDeserialize.hpp"
#include "engine/instance/Instance.hpp"

#include <iostream>
#include <string>
//#include <nlohmann/json.hpp>


int main() {
	loadInstanceClasses();
	
	std::string j = R"( {"Children":[{"Children":[{"Children":[],"ClassName":"Instance","InstanceID":"22347bcd-5c62-4de7-a77d-4c618091945c","ParentID":"d2df782b-cf53-47fd-946e-220391c39e6f","Properties":{"Name":"Instance1"}}],"ClassName":"BasePart","InstanceID":"d2df782b-cf53-47fd-946e-220391c39e6f","ParentID":"35ed4250-3952-4fbf-8196-a08bb3233d88","Properties":{"Anchored":false,"CFrame":"cf:0.000000,0.000000,0.000000;0.000000,0.000000,0.000000","Color":"#E0B0FF","Name":"Instance","Size":"v:0.000000,0.000000,0.000000"}},{"Children":[{"Children":[],"ClassName":"Instance","InstanceID":"27058cb0-d1d5-4950-9e09-756d732d0add","ParentID":"55a0e858-d730-4e9f-953b-dab237d39ce1","Properties":{"Name":"Instance2"}}],"ClassName":"TheAnotherInstance","InstanceID":"55a0e858-d730-4e9f-953b-dab237d39ce1","ParentID":"35ed4250-3952-4fbf-8196-a08bb3233d88","Properties":{"Name":"Instance3","Tick":250424,"dasdas":"v:125.000000,260.000000,1.666650"}}],"ClassName":"Instance","InstanceID":"35ed4250-3952-4fbf-8196-a08bb3233d88","ParentID":"","Properties":{"Name":"Core"}} )";
	Instance* i = InstanceFromString(j);
	
	std::cout << "Instance name: " << std::get<std::string>((*i)["Name"]) << std::endl;
	
	std::cout << "JSON:" << "\n" << i->toJSON().dump(4) << std::endl;
	
	delete i;
	
	return 0;
}