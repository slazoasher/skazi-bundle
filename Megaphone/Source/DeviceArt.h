#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "DeviceDSP.h"

// The ten machines: names and colours. Their pictures are in Resources/skins (1120 x 420 stage).
namespace art
{
    inline constexpr int stageW = 1120, stageH = 420;

    struct Look
    {
        const char* name;
        const char* year;
        const char* special;            // what the SPECIAL knob is called on this device
        juce::uint32 accent, panelTop, panelBottom, knob, wall;
        bool darkPointer;               // light knobs need a dark pointer
    };
    const Look& look (int device);
}
