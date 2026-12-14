/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_CONFIGFILE_H
#define RHEA_CONFIGFILE_H

#include <Rhea/Unit.h>

namespace rhea
{
	class ConfigFile : public Unit
	{
		RECLASS(ConfigFile, Unit, "//rhea/config_file")
	public:
		ConfigFile(std::string name, std::string type_name) :
			Unit(name, type_name)
		{}

		bool loadFromFile(std::string filename);

		// setup form command line arguments
		bool fromCommandLineArgs(int argc, char* argv[]);
	};
}

#endif // !RHEA_CONFIGFILE_H
