/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#ifndef RHEA_GUI_DOCKING_H
#define RHEA_GUI_DOCKING_H

#include <vector>
#include <string>

namespace rhea
{

	struct SplitSizing {
		enum class Mode {
			FirstFixed,
			SecondFixed,
			Ratio
		};

		Mode mode = Mode::Ratio;

		int fixedPixels = 0;
		float ratio = 0.0f;

		int minFirst = 0;
		int minSecond = 0;
	};

	enum class SplitMode {
		None,
		Gap
		// Handle - not implemented yet
	};

	struct DockNode {
		enum class Kind { Split, Tabs, Panel };
		enum class Orientation { Horizontal, Vertical };

		Kind kind = Kind::Split;

		// Split
		Orientation orientation = Orientation::Horizontal;
		SplitSizing sizing;
		std::vector<DockNode> children;

		// Tabs / Panel
		// Tab list
		std::vector<std::string> panel_ids;
		// Current tab / Panel
		std::string active_panel_id;

		static void _registerDocking();
	};
}
#endif // RHEA_GUI_DOCKING_H