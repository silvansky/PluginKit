// Bundle loading adapted from DistInterleave (Valentine Silvansky, MIT).
#pragma once
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace kit {
inline AudioComponent loadAU(const char* path, CFBundleRef& bundle)
{
    auto url = CFURLCreateFromFileSystemRepresentation(nullptr, reinterpret_cast<const UInt8*>(path),
                                                        static_cast<CFIndex>(std::strlen(path)), true);
    bundle = url ? CFBundleCreate(nullptr, url) : nullptr;
    if (url) CFRelease(url);
    auto fail = [](const char* reason) { std::fprintf(stderr, "%s\n", reason); std::exit(3); };
    if (!bundle || !CFBundleLoadExecutable(bundle)) fail("Could not load AU bundle");
    auto list = static_cast<CFArrayRef>(CFBundleGetValueForInfoDictionaryKey(bundle, CFSTR("AudioComponents")));
    if (!list || CFGetTypeID(list) != CFArrayGetTypeID() || CFArrayGetCount(list) != 1)
        fail("Expected one AudioComponents entry");
    auto entry = static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(list, 0));
    if (CFGetTypeID(entry) != CFDictionaryGetTypeID()) fail("Invalid AU description");
    auto field = [&](CFStringRef key) {
        auto value = static_cast<CFStringRef>(CFDictionaryGetValue(entry, key));
        if (!value || CFGetTypeID(value) != CFStringGetTypeID()) fail("Missing AU field");
        return value;
    };
    auto code = [&](CFStringRef key) {
        char bytes[5] {};
        if (!CFStringGetCString(field(key), bytes, 5, kCFStringEncodingASCII) || std::strlen(bytes) != 4)
            fail("Invalid AU four-character code");
        UInt32 result = 0;
        for (int i = 0; i < 4; ++i) result = (result << 8) | static_cast<UInt8>(bytes[i]);
        return result;
    };
    auto factory = reinterpret_cast<AudioComponentFactoryFunction>(
        CFBundleGetFunctionPointerForName(bundle, field(CFSTR("factoryFunction"))));
    if (!factory) fail("Missing AU factory");
    AudioComponentDescription desc {code(CFSTR("type")), code(CFSTR("subtype")), code(CFSTR("manufacturer")), 0, 0};
    if (auto c = AudioComponentRegister(&desc, field(CFSTR("name")), 0x100, factory)) return c;
    AudioComponentDescription system {kAudioUnitType_Effect, 0, kAudioUnitManufacturer_Apple, 0, 0};
    if (!AudioComponentFindNext(nullptr, &system))
    {
        std::fputs("Audio component services unavailable\n", stderr);
        std::exit(77);
    }
    std::fputs("AudioComponentRegister failed\n", stderr);
    std::exit(5);
}
}
