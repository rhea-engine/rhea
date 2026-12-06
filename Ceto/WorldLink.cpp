#include "WorldLink.h"
#include "Ceto.h"
#include <Psio/Log.h>

void WorldLink::setup(rhea::Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, simpleparser::Variant> values)
{
	rhea::Area::setup(app, attributes, values);

	m_target_world_rid = getValueString("link", "");
}

void WorldLink::onTargetEnter(rhea::Item* item)
{
	LOG(LOG_DEBUG) << "WorldLink: item entered world link area: " << item->getPathName() << ", target world rid: " << m_target_world_rid;
	if (auto* ceto = static_cast<Ceto*>(m_app))
		ceto->offerWorldLink(this, item, m_target_world_rid);
}

void WorldLink::onTargetExit(rhea::Item * item)
{
	LOG(LOG_DEBUG) << "WorldLink: item exited world link area: " << item->getPathName();
	if (auto* ceto = static_cast<Ceto*>(m_app))
		ceto->withdrawWorldLink(this, item);
}

void WorldLink::onDeactivate()
{
	rhea::Area::onDeactivate();

	if (auto* ceto = static_cast<Ceto*>(m_app))
		ceto->withdrawWorldLink(this, nullptr);
}
