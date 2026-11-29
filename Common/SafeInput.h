#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

namespace skazi
{
    // One NaN/inf sample from upstream (or a host glitch) gets stuck in filter and reverb state and leaves
    // the plugin silent or broken until it is reloaded. Call at the top of processBlock: it turns those samples into silence.
    inline void scrubNonFinite (juce::AudioBuffer<float>& buffer) noexcept
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (d[i]))
                    d[i] = 0.0f;
        }
    }
}
