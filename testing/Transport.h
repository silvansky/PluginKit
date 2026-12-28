#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

namespace kit {
struct Transport final : juce::AudioPlayHead
{
    bool valid = true, playing = true;
    double ppq = 0, bpm = 120;
    TimeSignature meter {4, 4};
    juce::Optional<PositionInfo> getPosition() const override
    {
        if (!valid) return {};
        PositionInfo info;
        info.setIsPlaying(playing);
        info.setPpqPosition(ppq);
        info.setBpm(bpm);
        info.setTimeSignature(meter);
        return info;
    }
    void advance(int samples, double rate)
    {
        if (playing) ppq += samples * bpm / (60.0 * rate);
    }
};
}
