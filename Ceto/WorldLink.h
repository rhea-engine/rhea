#pragma once

#include <Rhea/Core/Area.h>
#include <string>

class WorldLink : public rhea::Area
{
	RECLASS(WorldLink, rhea::Area, "//ceto/worldlink");

public:
	WorldLink(std::string name, std::string type_name) :
		rhea::Area(name, type_name)
	{}

	void setup(rhea::Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, simpleparser::Variant> values) override;	

	void onTargetEnter(rhea::Item* item) override;
	void onTargetExit(rhea::Item* item) override;

	void onDeactivate() override;

private:
	std::string m_target_world_rid;
	bool m_transition_pending = false;
	bool m_link_offered = false;
};