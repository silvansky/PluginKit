// Offscreen editor harness. Hover handling adapted from DistMirror (Valentine Silvansky, MIT).
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "testing/Signals.h"
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <stdexcept>
#if JUCE_MAC
 #include <CoreFoundation/CoreFoundation.h>
#elif JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

namespace kit {
using juce::String;
using juce::File;

inline void require(bool ok, const String& message)
{
    if (!ok) throw std::runtime_error(message.toStdString());
}

inline double number(const String& text)
{
    auto* start = text.toRawUTF8();
    char* end = nullptr;
    errno = 0;
    const auto value = std::strtod(start, &end);
    require(start != end && *end == 0 && errno == 0 && std::isfinite(value), "Invalid number: " + text);
    return value;
}

inline int integer(const String& text, int limit)
{
    const auto n = number(text);
    require(n >= 0 && n <= limit && n == std::floor(n), "Invalid integer: " + text);
    return static_cast<int>(n);
}

struct Options
{
    String out = "screenshot.png", layout, preset, input, scene;
    std::vector<std::pair<String, String>> params;
    std::optional<juce::Point<int>> hover;
    float scale = 2;
    int audio = 250, settle = 400;
    bool list = false, checkTimers = false;
};

inline Options parse(int argc, char** argv, bool dist, bool repeat)
{
    Options o;
    int i = 1;
    auto next = [&]() {
        require(i < argc && *argv[i] && !String(argv[i]).startsWith("--"),
                "Missing value after " + String(argv[i-1]));
        return String(argv[i++]);
    };
    if (dist && i < argc && !String(argv[i]).startsWith("-"))
    {
        o.out = next();
        if (i < argc && !String(argv[i]).startsWith("-"))
        {
            auto mode = next();
            if (mode == "repeat" && repeat) o.params.emplace_back("mode", "1");
            else
            {
                require(mode == "mono" || mode == "stereo", "Unsupported mode: " + mode);
                o.layout = mode == "mono" && !repeat ? "1:2:2" : mode;
            }
            if (i < argc && !String(argv[i]).startsWith("-"))
            {
                const auto x = integer(next(), 65535);
                o.hover.emplace(x, integer(next(), 65535));
            }
        }
    }
    while (i < argc)
    {
        const String key(argv[i++]);
        if (key == "--list") o.list = true;
        else if (key == "--check-timers") o.checkTimers = true;
        else if (key == "--out") o.out = next();
        else if (key == "--layout") o.layout = next();
        else if (key == "--preset") o.preset = next();
        else if (key == "--input") o.input = next();
        else if (key == "--scene") o.scene = next();
        else if (key == "--scale")
        {
            o.scale = static_cast<float>(number(next()));
            require(o.scale >= 0.1f && o.scale <= 6, "Scale must be 0.1 to 6");
        }
        else if (key == "--audio") o.audio = integer(next(), 60000);
        else if (key == "--settle") o.settle = integer(next(), 10000);
        else if (key == "--param" || key == "--hover")
        {
            auto arg = next();
            auto split = arg.indexOfChar(key == "--param" ? '=' : ',');
            require(split > 0, "Invalid " + key + ": " + arg);
            auto first = arg.substring(0, split), last = arg.substring(split + 1);
            if (key == "--param") o.params.emplace_back(first, last);
            else o.hover.emplace(integer(first, 65535), integer(last, 65535));
        }
        else require(false, "Unknown option: " + key);
    }
    return o;
}

inline void layout(juce::AudioProcessor& p, String name)
{
    if (name.isEmpty()) return;
    if (name == "mono") name = "1:1";
    if (name == "stereo") name = "2:2";
    auto fields = juce::StringArray::fromTokens(name, ":", "");
    auto buses = p.getBusesLayout();
    require(fields.size() == 2 || (fields.size() == 3 && buses.inputBuses.size() == 2),
            "Use mono, stereo or input:output[:sidechain]");
    auto channels = [&](int i) {
        const int n = integer(fields[i], 2);
        return juce::AudioChannelSet::canonicalChannelSet(n);
    };
    buses.inputBuses.set(0, channels(0));
    buses.outputBuses.set(0, channels(1));
    if (fields.size() == 3) buses.inputBuses.set(1, channels(2));
    require(p.setBusesLayout(buses), "Unsupported layout: " + name);
}

inline void dispatchNative(int ms)
{
   #if JUCE_MAC
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, ms * 0.001, false);
   #elif JUCE_WINDOWS
    const auto until = GetTickCount64() + static_cast<ULONGLONG>(ms);
    do
    {
        MSG msg {};
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 1, QS_ALLINPUT);
    } while (GetTickCount64() < until);
   #else
    juce::Thread::sleep(ms);
   #endif
}

inline void pump(int ms)
{
    dispatchNative(ms);
    juce::Timer::callPendingTimersSynchronously();
}

inline void checkTimerDispatch()
{
    struct Probe final : juce::Timer, juce::AsyncUpdater
    {
        void timerCallback() override
        {
            if (++ticks == 1) triggerAsyncUpdate();
        }
        void handleAsyncUpdate() override { delivered = true; }
        int ticks = 0;
        bool delivered = false;
    } probe;
    probe.startTimer(10);
    // No synchronous timer fallback here. Require a posted message as well.
    for (int i = 0; i < 100 && (probe.ticks < 2 || !probe.delivered); ++i)
        dispatchNative(20);
    probe.stopTimer();
    require(probe.ticks >= 2 && probe.delivered, "Native JUCE timer/message dispatch stalled");
    std::cout << "Native message loop delivered " << probe.ticks << " timer ticks and an async update\n";
}

inline void hover(juce::Component& editor, juce::Point<int> point)
{
    auto* target = editor.getComponentAt(point);
    require(target != nullptr, "Hover point outside editor");
    const auto pos = target->getLocalPoint(&editor, point).toFloat();
    auto now = juce::Time::getCurrentTime();
    juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), pos, {},
                           0, 0, 0, 0, 0, target, target, now, pos, now, 0, false);
    for (auto* c = target; c != nullptr; c = c->getParentComponent())
        c->mouseEnter(event);
}

inline void render(juce::AudioProcessor& p, int duration, bool noise, juce::AudioFormatReader* wav)
{
    const int frames = juce::roundToInt(p.getSampleRate() * duration / 1000);
    Generator signal;
    juce::MidiBuffer midi;
    for (int offset = 0; offset < frames; offset += 512)
    {
        const int n = juce::jmin(512, frames - offset);
        juce::AudioBuffer<float> b(juce::jmax(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), n);
        b.clear();
        if (wav)
            require(wav->read(&b, 0, n, offset, true, true), "Cannot decode WAV");
        if (noise)
            for (int i = 0; i < n; ++i)
            {
                const float v = signal.next(Signal::noise, p.getSampleRate());
                for (int c = 0; c < p.getTotalNumInputChannels(); ++c) b.setSample(c, i, v);
            }
        midi.clear();
        p.processBlock(b, midi);
    }
}

struct Config
{
    bool dist = false, repeat = false;
    bool (*scene)(juce::AudioProcessor&, juce::AudioProcessorEditor&, const String&) = nullptr;
};

template<class Processor>
int shot(int argc, char** argv, Config config = {})
try
{
    auto o = parse(argc, argv, config.dist, config.repeat);
    juce::ScopedJuceInitialiser_GUI gui;
    if (o.checkTimers)
    {
        require(argc == 2, "--check-timers must be used alone");
        checkTimerDispatch();
        return 0;
    }
    auto processor = std::make_unique<Processor>();
    auto& p = *processor;
    layout(p, o.layout);
    auto cwd = File::getCurrentWorkingDirectory();
    std::unique_ptr<juce::AudioFormatReader> wav;
    if (o.input.isNotEmpty() && o.input != "noise")
    {
        auto stream = cwd.getChildFile(o.input).createInputStream();
        require(stream && stream->openedOk(), "Cannot open WAV: " + o.input);
        wav.reset(juce::WavAudioFormat().createReaderFor(stream.release(), true));
        require(wav && wav->lengthInSamples > 0 && wav->numChannels <= 2 &&
                wav->sampleRate >= 8000 && wav->sampleRate <= 192000, "Invalid mono/stereo WAV: " + o.input);
    }
    const double rate = wav ? wav->sampleRate : 48000;
    p.setRateAndBufferSizeDetails(rate, 512);
    p.prepareToPlay(rate, 512);
    if constexpr (requires { p.getPresets(); })
    {
        auto& presets = p.getPresets();
        presets.rescan();
        bool found = o.preset.isEmpty();
        for (int i = 0; i < presets.numPresets(); ++i)
        {
            if (o.list) std::cout << "preset  " << presets.getName(i) << '\n';
            if (!found && presets.getName(i).equalsIgnoreCase(o.preset)) found = presets.apply(i);
        }
        require(found, "Unknown or invalid preset: " + o.preset);
    }
    else require(o.preset.isEmpty(), "This processor has no presets");

    for (const auto& [id, text] : o.params)
    {
        juce::RangedAudioParameter* parameter = nullptr;
        for (auto* item : p.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(item); r && r->getParameterID() == id)
                parameter = r;
        require(parameter, "Unknown parameter: " + id);
        auto& range = parameter->getNormalisableRange();
        const float value = static_cast<float>(number(text));
        require(value >= range.start && value <= range.end &&
                (!parameter->isDiscrete() || std::floor(value) >= value), "Invalid value for " + id + ": " + text);
        parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    }
    require(o.scene.isEmpty() || !o.list, "--scene requires rendering");
    if (o.list)
    {
        for (auto* item : p.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(item))
                std::printf("param   %-10s %7.2f .. %-7.2f now %.2f\n", r->getParameterID().toRawUTF8(),
                            r->getNormalisableRange().start, r->getNormalisableRange().end, r->convertFrom0to1(r->getValue()));
        p.releaseResources();
        return 0;
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    require(editor != nullptr, "No editor");
    editor->setVisible(true);
    if (o.scene.isNotEmpty())
        require(config.scene && config.scene(p, *editor, o.scene), "Unknown scene: " + o.scene);
    render(p, o.audio, o.input == "noise", wav.get());
    if (o.hover) hover(*editor, *o.hover);
    pump(o.settle);
    const auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, o.scale);
    auto file = cwd.getChildFile(o.out);
    juce::MemoryOutputStream png;
    require(image.isValid() && juce::PNGImageFormat().writeImageToStream(image, png)
            && !file.isDirectory() && file.replaceWithData(png.getData(), png.getDataSize()),
            "Cannot write PNG: " + o.out);
    std::cout << file.getFullPathName() << " " << image.getWidth() << "x" << image.getHeight() << '\n';
    editor.reset();
    p.releaseResources();
    return 0;
}
catch (const std::exception& e)
{
    std::cerr << "Shot: " << e.what() << '\n';
    return 2;
}
}
