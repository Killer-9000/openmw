#ifndef OPENMW_COMPONENTS_SETTINGS_HRTFMODE_H
#define OPENMW_COMPONENTS_SETTINGS_HRTFMODE_H

namespace Settings
{
    enum class HrtfMode
    {
        Disable,
        Enable,
        Auto,
    };

    enum class StereoMix
    {
        Direct,
        PanningVirtualization,
        SuperStereo,
    };
}

#endif
