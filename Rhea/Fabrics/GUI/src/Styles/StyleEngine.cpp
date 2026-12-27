/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/GUI/Styles/StyleEngine.h>
#include <Rhea/GUI/Styles/StyleSheet.h>
#include <Rhea/GUI/Widget.h>
#include <array>
#include <sstream>

namespace rhea
{
    namespace
    {
        // The cssclass attribute contains a whitespace-separated list.
        std::vector<std::string> classNames(Widget* widget)
        {
            std::istringstream stream(widget->getValueString("cssclass"));
            std::vector<std::string> names;
            for (std::string name; stream >> name; )
                names.push_back(std::move(name));
            return names;
        }

        // Weakest to strongest, independent of hash-map iteration or sheet order.
        constexpr std::array<const char*, 5> pseudoClassPriority{
            "focus", "hover", "selected", "active", "disabled"
        };
    }

    void StyleEngine::AppendStylesheet(StyleSheet* sheet)
    {
        m_stylesheets.push_back(sheet);
        
        // fill rules from this sheet

        for (const auto& rule : sheet->getRules()) {
            if (rule.selector.size() > 0 && rule.selector[0].sequence.size() > 0) {
                const auto& sequence = rule.selector[0].sequence;
                
                // Finde Base-Selektor und Pseudo-Klasse
                std::string base_name;
                std::string pseudo_class;
                simpleparser::CssParser::SimpleSelectorType base_type = 
                    simpleparser::CssParser::SimpleSelectorType::kType;
                
                for (const auto& simple_sel : sequence) {
                    if (simple_sel.type == simpleparser::CssParser::SimpleSelectorType::kPseudo) {
                        pseudo_class = simple_sel.name;
                    } else {
                        base_name = simple_sel.name;
                        base_type = simple_sel.type;
                    }
                }
                
                SelectorKey key{ base_name, pseudo_class };
                
                if (base_type == simpleparser::CssParser::SimpleSelectorType::kClass) {
                    m_class_rules[key] = rule.properties;
                }
                else if (base_type == simpleparser::CssParser::SimpleSelectorType::kId) {
                    m_name_rules[key] = rule.properties;
                }
                else if (base_type == simpleparser::CssParser::SimpleSelectorType::kType) {
                    m_type_rules[key] = rule.properties;
                }
            }
        }
    }

    bool StyleEngine::matchesPseudoClass(const std::string& pseudo, Widget* widget) const
    {
        if (pseudo.empty()) {
            return true;  // Keine Pseudo-Klasse = immer matchen
        }
        
        if (pseudo == "hover") {
            return widget->hasWidgetState(Widget::WidgetState::kHover);
        }
        else if (pseudo == "active") {
            return widget->hasWidgetState(Widget::WidgetState::kActive);
        }
        else if (pseudo == "focus") {
            return widget->hasWidgetState(Widget::WidgetState::kFocus);
        }
        else if (pseudo == "disabled") {
            return widget->hasWidgetState(Widget::WidgetState::kDisabled);
        }
        else if (pseudo == "selected") {
            return widget->hasWidgetState(Widget::WidgetState::kSelected);
        }
        
        return false;
    }

    CssRuleSet StyleEngine::GetStylesForWidget(Widget* widget)
    {
        CssRuleSet computed_styles;
        
        auto applyRule = [&](const std::string& selector_name, const std::string& pseudo, const auto& rule_map) {
            const auto it = rule_map.find(SelectorKey{ selector_name, pseudo });
            if (it != rule_map.end()) {
                for (const auto& prop : it->second)
                    computed_styles[prop.first] = prop.second;
            }
        };

        auto applyRules = [&](const auto& selector_names, const auto& rule_map) {
            // Apply all normal rules before any state rules. For equally
            // specific classes and states, the last class in cssclass wins.
            for (const auto& name : selector_names)
                applyRule(name, "", rule_map);

            for (const auto* pseudo : pseudoClassPriority) {
                if (!matchesPseudoClass(pseudo, widget))
                    continue;
                for (const auto& name : selector_names)
                    applyRule(name, pseudo, rule_map);
            }
        };

        // Apply in the order type < class < ID
        applyRules(std::array{ widget->getSelector() }, m_type_rules);
        applyRules(classNames(widget), m_class_rules);
        applyRules(std::array{ widget->getPathName() }, m_name_rules);

        return computed_styles;
    }

    bool StyleEngine::HasPseudoClassStyles(Widget* widget, const std::string& pseudo_class) const
    {
        auto checkRules = [&](const std::string& selector_name, 
                             const std::unordered_map<SelectorKey, CssRuleSet, SelectorKeyHash>& rule_map) -> bool {
            SelectorKey key{ selector_name, pseudo_class };
            return rule_map.find(key) != rule_map.end();
        };
        
        if (checkRules(widget->getSelector(), m_type_rules)) return true;
        for (const auto& name : classNames(widget)) {
            if (checkRules(name, m_class_rules)) return true;
        }
        if (checkRules(widget->getPathName(), m_name_rules)) return true;

        return false;
    }
}