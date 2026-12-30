/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/GUI/Styles/StyleSheet.h>
#include <Rhea/Application.h>
#include <Rhea/Resources/ResourceList.h>
#include <Rhea/Resources/ImageResource.h>

#include <algorithm>
#include <Rhea/GUI/Styles/CssShorthand.h>

namespace rhea
{
	void StyleSheet::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values)
	{
		Unit::setup(app, attributes, values);
		refs = Unit::getReferences();
	}

	std::vector<Unit::ResourceReference> StyleSheet::getReferences()
	{
		auto references = refs;
		if (m_values.find("path") != m_values.end())
			references.push_back({ "path", m_values["path"] });
		return references;
	}

	void StyleSheet::setStyle(std::vector<simpleparser::CssParser::Entry>& entries)
	{
		int i = 0;
		for (auto it = entries.begin(); it != entries.end(); ++it) {
			StyleRule rule;
			rule.selector = (*it).selector;
			for (auto p_it = (*it).properties.begin(); p_it != (*it).properties.end(); ++p_it)
			{
				const CssProperty* prop = CssProperty::FindCssProperty(p_it->first);
				if (prop) {
					// parse the values
					std::vector<CssValue> values;
					ParseValues(prop->id, p_it->second, values);

					if (prop->shorthand) {
						const CssShorthand* s = static_cast<const CssShorthand*>(prop);
						if (s->Parse(values, [&rule](StylePropertyId id, std::vector<CssValue>& value)->void {
							rule.properties[id] = value;
							})) 
						{}
					}
					else {
						rule.properties[prop->id] = values;						

						if (prop->id == StylePropertyId::kBackgroundImage) {
							if (!values.empty() && values[0].value != "none")
								refs.push_back({ "image_" + std::to_string(i++), values[0].value });
						}
					}
				}
			}
			if (rule.properties.size())
				m_entries.push_back(rule);
		}
	}
	bool StyleSheet::ParseValues(StylePropertyId id, std::vector<simpleparser::CssParser::Property>& content, std::vector<CssValue>& values)
	{
		int state = 0;
		for (int i = 0; i < content.size(); i++)
		{
			switch (state) {
			case 0:
				// get value as string
				std::string value_s = content[i].value.toString();
				switch (content[i].id) {
				case simpleparser::CssParser::PropertyId::kString:
					values.push_back({ CssValueId::kString, content[i].value });
					break;
				case simpleparser::CssParser::PropertyId::kNumeric:
					values.push_back({ CssValueId::kNumeric, content[i].value });
					break;
				case simpleparser::CssParser::PropertyId::kFunction:
					if (!value_s.compare("url")) {
						int anchestor = i;
						while (i + 1 < content.size() && content[i+1].anchestor == anchestor) {
							i++;
							if (content[i].id == simpleparser::CssParser::PropertyId::kString) {
								values.push_back({ CssValueId::kURI, content[i].value });
							}							
						}
					}
					break;
				case simpleparser::CssParser::PropertyId::kIdentifier:
					values.push_back({ CssValueId::kKeyword, content[i].value });
					break;
				case simpleparser::CssParser::PropertyId::kDimension:
					if (content[i].extra=="px")
						values.push_back({ CssValueId::kNumeric, content[i].value });
					else if (content[i].extra=="%")
						values.push_back({ CssValueId::kPercentage, content[i].value });
					else if (content[i].extra == "em")
						values.push_back({ CssValueId::kDimensionEm, content[i].value });
					break;
				}
				break;
			}
		}
		return true;
	}

	ErrorReport StyleSheet::bindLoadedImages(ResourceList* resources)
	{
		ErrorReport errors;
		std::unordered_map<std::string, std::string> resolved_paths;

		for (const auto& ref : refs) {
			if (ref.name.compare(0, 6, "image_") != 0)
				continue;

			auto* image = doCast<ImageResource>(resources->get(ref.name));

			if (!image) {
				errors.addError(Error(Error::Code::INVALID_DATA, "CSS background-image is not a valid image", ref.value.toString()));
				continue;
			}

			resolved_paths[ref.value.toString()] = image->getPath();
		}

		if (errors.isError())
			return errors;

		for (auto& rule : m_entries) {
			auto it = rule.properties.find(StylePropertyId::kBackgroundImage);

			if (it == rule.properties.end() || it->second.empty())
				continue;

			auto& value = it->second.front().value;

			auto resolved = resolved_paths.find(value.toString());

			if (resolved != resolved_paths.end())
				value = resolved->second;
		}

		return errors;
	}
}

