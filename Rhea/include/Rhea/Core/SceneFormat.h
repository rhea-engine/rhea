#ifndef RHEA_SCENEFORMAT_H
#define RHEA_SCENEFORMAT_H

#include <cstdint>

namespace rhea::sceneformat
{
    inline constexpr uint32_t UnspecifiedVersion = 0;

    inline constexpr uint32_t CurrentVersion = 2;
    inline constexpr uint32_t MinSupportedVersion = 2;

    constexpr bool isSupported(uint32_t version)
    {
        return version >= MinSupportedVersion && version <= CurrentVersion;
    }
}

#endif // !RHEA_SCENEFORMAT_H