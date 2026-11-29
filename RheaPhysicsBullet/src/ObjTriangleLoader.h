/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_OBJTRIANGLELOADER_H
#define RHEA_OBJTRIANGLELOADER_H

#include <cstdint>
#include <vector>
#include <Math/Vector3.h>

namespace rhea {
	class Application;
	class Item;
}

struct TriangleSoup {
	std::vector<math::Vector3> positions;
	std::vector<std::uint32_t> indices;
};

bool ExtractTrianglesFromScene(rhea::Application* app, rhea::Item* item, TriangleSoup& out);

#endif //  RHEA_OBJTRIANGLELOADER_H
