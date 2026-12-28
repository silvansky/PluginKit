#include "testing/AU.h"
#include <cmath>

static void check(OSStatus status, const char* operation)
{
    if (status == noErr) return;
    std::fprintf(stderr, "%s failed: %d\n", operation, static_cast<int>(status));
    std::exit(1);
}

static OSStatus input(void*, AudioUnitRenderActionFlags*, const AudioTimeStamp* t,
                      UInt32, UInt32 n, AudioBufferList* b)
{
    for (UInt32 c = 0; c < b->mNumberBuffers; ++c)
        if (auto* data = static_cast<float*>(b->mBuffers[c].mData))
            for (UInt32 i = 0; i < n; ++i)
                data[i] = static_cast<float>(0.25 * std::sin((t->mSampleTime + i) * 0.05));
    return noErr;
}

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    CFBundleRef bundle = nullptr;
    auto component = kit::loadAU(argv[1], bundle);
    AudioUnit unit = nullptr;
    check(AudioComponentInstanceNew(component, &unit), "Instantiate");
    AudioStreamBasicDescription fmt {48000, kAudioFormatLinearPCM,
        static_cast<UInt32>(kAudioFormatFlagsNativeFloatPacked) | static_cast<UInt32>(kAudioFormatFlagIsNonInterleaved),
        4, 1, 4, 2, 32, 0};
    check(AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt, sizeof(fmt)), "Input format");
    check(AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &fmt, sizeof(fmt)), "Output format");
    AURenderCallbackStruct cb {input, nullptr};
    check(AudioUnitSetProperty(unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof(cb)), "Input");
    check(AudioUnitInitialize(unit), "Initialize");
    double energy = 0;
    for (int i = 0; i < 32; ++i)
    {
        float samples[2][128] {};
        struct Buffers { UInt32 count; AudioBuffer buffers[2]; } b {2, {{1, 512, samples[0]}, {1, 512, samples[1]}}};
        AudioTimeStamp time {};
        time.mFlags = kAudioTimeStampSampleTimeValid;
        time.mSampleTime = i * 128;
        AudioUnitRenderActionFlags flags = 0;
        check(AudioUnitRender(unit, &flags, &time, 0, 128, reinterpret_cast<AudioBufferList*>(&b)), "Render");
        for (const auto& channel : samples)
            for (auto v : channel) energy += v * v;
    }
    check(AudioUnitUninitialize(unit), "Uninitialize");
    check(AudioComponentInstanceDispose(unit), "Dispose");
    CFRelease(bundle);
    if (!std::isfinite(energy) || energy <= 0)
    {
        std::fprintf(stderr, "Invalid AU output, energy %g\n", energy);
        return 1;
    }
}
