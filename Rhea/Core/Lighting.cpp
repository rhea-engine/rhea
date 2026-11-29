/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Rhea/Core/Lighting.h"

namespace rhea
{
	void Lighting::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values)
	{
		Unit::setup(app, attributes, values);

		Variant ambient_r = getValue("ambient");
		if (ambient_r.size() == 4) {
			m_ambient = math::Color(ambient_r[0], ambient_r[1], ambient_r[2], ambient_r[3]);
		}
	}

	void Lighting::initializeType(simpleparser::Type* type)
	{
		registerResourceProperty(type, "environment", &Lighting::m_environment_ref, "//meworla/texture", ResourceUsage::Load);
	}
}