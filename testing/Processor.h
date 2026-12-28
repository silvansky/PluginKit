#pragma once
#include "Signals.h"
#include "Transport.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
#include <stdexcept>

namespace kit {
using juce::String;
void track(int* value);

inline void check(bool ok, const String& what)
{
    if (!ok) throw std::runtime_error(what.toStdString());
}

inline void set(juce::AudioProcessor& p, const String& id, float plain)
{
    for (auto* item : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(item); r && r->getParameterID() == id)
        {
            r->setValueNotifyingHost(r->convertTo0to1(plain));
            return;
        }
    check(false, "Missing parameter " + id);
}

inline void prepare(juce::AudioProcessor& p, double rate, int n)
{
    p.setRateAndBufferSizeDetails(rate, n);
    p.prepareToPlay(rate, n);
}

inline void restore(juce::AudioProcessor& p, const juce::MemoryBlock& state)
{
    p.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
}

inline void restore(juce::AudioProcessor& p, const juce::ValueTree& tree)
{
    juce::MemoryBlock state;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), state);
    restore(p, state);
}

inline String schema(juce::AudioProcessor& p)
{
    String result;
    for (auto* a : p.getParameters())
    {
        auto& r = dynamic_cast<juce::RangedAudioParameter&>(*a);
        const auto& range = r.getNormalisableRange();
        result << r.getParameterID() << " v" << r.getVersionHint() << " "
               << range.start << " " << range.end << " step " << range.interval
               << " default " << String(r.getDefaultValue(), 5);
        for (auto value : {0.25f, 0.5f, 0.75f})
            result << " " << String(r.convertFrom0to1(value), 3);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(&r))
            for (int i = 0; i < choice->choices.size(); ++i)
                result << " " << choice->choices[i] << "=" << String(r.convertTo0to1(static_cast<float>(i)), 5);
        result << "\n";
    }
    return result;
}

template<class P>
void roundTrip(P& p)
{
    auto q = std::make_unique<P>();
    for (auto* a : p.getParameters())
        a->setValueNotifyingHost(a->getDefaultValue() < 0.5f ? 1.0f : 0.0f);
    juce::MemoryBlock data;
    p.getStateInformation(data);
    restore(*q, data);
    auto verify = [&]() {
        for (int i = 0; i < p.getParameters().size(); ++i)
            check(std::abs(p.getParameters()[i]->getValue() - q->getParameters()[i]->getValue()) < 0.0001f,
                  "State mismatch " + p.getParameters()[i]->getName(64));
    };
    verify();
    q->setStateInformation("bad", 3);
    verify();
    juce::ValueTree foreign("UnrelatedPlugin");
    juce::ValueTree child("PARAM");
    auto* first = dynamic_cast<juce::RangedAudioParameter*>(p.getParameters()[0]);
    child.setProperty("id", first->getParameterID(), nullptr);
    child.setProperty("value", first->convertFrom0to1(first->getDefaultValue()), nullptr);
    foreign.appendChild(child, nullptr);
    restore(*q, foreign);
    verify();
    for (auto* a : p.getParameters()) a->setValueNotifyingHost(a->getDefaultValue());
}

inline void exercise(juce::AudioProcessor& p)
{
    int allocations = 0;
    track(&allocations);
    auto* one = ::operator new(8);
    auto* two = ::operator new[](8);
    auto* three = ::operator new(64, std::align_val_t{64});
    track(nullptr);
    ::operator delete(one);
    ::operator delete[](two);
    ::operator delete(three, std::align_val_t{64});
    check(allocations == 3, "new/new[]/aligned probe failed");

    Transport host;
    p.setPlayHead(&host);
    int scenarios = 0;
    for (int in : {1, 2})
    for (int out : {1, 2})
    for (int side = 0; side <= (p.getBusCount(true) == 2 ? 2 : 0); ++side)
    {
        auto buses = p.getBusesLayout();
        buses.inputBuses.set(0, juce::AudioChannelSet::canonicalChannelSet(in));
        buses.outputBuses.set(0, juce::AudioChannelSet::canonicalChannelSet(out));
        if (buses.inputBuses.size() == 2)
            buses.inputBuses.set(1, juce::AudioChannelSet::canonicalChannelSet(side));
        if (!p.setBusesLayout(buses)) continue;
        for (int rate : {44100, 48000, 96000})
        {
            ++scenarios;
            prepare(p, rate, 512);
            int latency = p.getLatencySamples();
            check(latency >= 0 && std::isfinite(p.getTailLengthSeconds()) && p.getTailLengthSeconds() >= 0, "Invalid metadata");
            host.valid = host.playing = true; host.ppq = 0; host.bpm = 120; host.meter = {4, 4};
            juce::MidiBuffer midi;
            Generator gen;
            constexpr int sizes[] {1, 64, 127, 512, 11, 127, 64, 1, 512, 83};
            for (int block = 0; block < 10; ++block)
            {
                if (block == 1) { host.bpm = 95; host.meter = {7, 8}; }
                if (block == 2) host.playing = false;
                if (block == 3) { host.playing = true; host.ppq = 0; }
                if (block == 4) host.valid = false;
                const int n = sizes[block];
                juce::AudioBuffer<float> buffer(juce::jmax(in + side, out), n);
                gen.sample = 0;
                for (int i = 0; i < n; ++i)
                {
                    auto x = gen.next(static_cast<Signal>(block % 5), rate);
                    for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.setSample(c, i, x);
                }
                const float automation = static_cast<float>(block % 3) * 0.5f;
                if (block > 0)
                    for (auto* a : p.getParameters())
                    {
                        const auto id = dynamic_cast<juce::RangedAudioParameter&>(*a).getParameterID();
                        if (!id.contains("_trig_") && !id.endsWith("_tape") && !id.startsWith("fb_"))
                            a->setValueNotifyingHost(automation);
                    }
                allocations = 0;
                track(&allocations);
                p.processBlock(buffer, midi);
                track(nullptr);
                const auto where = String(rate) + " Hz " + String(in) + ":" + String(out) + ":" + String(side)
                                + " block " + String(block) + " n=" + String(n) + " automation=" + String(automation);
                check(allocations == 0, where + " new calls=" + String(allocations));
                check(latency == p.getLatencySamples(), where + " latency changed");
                for (int c = 0; c < out; ++c)
                    for (int i = 0; i < n; ++i)
                        check(std::isfinite(buffer.getSample(c, i)), where);
                host.advance(n, rate);
            }
            p.releaseResources();
            for (auto* a : p.getParameters()) a->setValueNotifyingHost(a->getDefaultValue());
        }
    }
    p.setPlayHead(nullptr);
    check(scenarios > 0, "No supported layout");
    std::cout << scenarios << " layout/rate combinations checked\n";
}

template<class P, class Extra>
int tests(int argc, char** argv, Extra extra)
try
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<P>();
    if (argc == 1) { std::cout << schema(*p); return 0; }
    const auto expected = juce::File(argv[1]).loadFileAsString().replace("\r", "");
    check(schema(*p) == expected, "Parameter contract changed. Compare with output without arguments.");
    roundTrip(*p);
    extra(*p);
    p.reset();
    p = std::make_unique<P>();
    exercise(*p);
    return 0;
}
catch (const std::exception& e)
{
    track(nullptr);
    std::cerr << e.what() << '\n';
    return 1;
}
}
