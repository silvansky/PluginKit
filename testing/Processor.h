#pragma once
#include "Allocation.h"
#include "diagnostics/Trace.h"
#include <type_traits>
#include "ParameterContract.h"
#include "Signals.h"
#include "Transport.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace kit {
using juce::String;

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

inline String schema(juce::AudioProcessor& p, std::istream* reference = nullptr)
{
    String result;
    std::string row;
    for (auto* a : p.getParameters())
    {
        auto& r = dynamic_cast<juce::RangedAudioParameter&>(*a);
        const auto& range = r.getNormalisableRange();
        String metadata, choices;
        metadata << r.getParameterID() << " v" << r.getVersionHint() << " "
                 << range.start << " " << range.end << " step " << range.interval
                 << " default " << String(r.getDefaultValue(), 5);
        const std::array probes {r.convertFrom0to1(0.25f), r.convertFrom0to1(0.5f), r.convertFrom0to1(0.75f)};
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(&r))
            for (int i = 0; i < choice->choices.size(); ++i)
                choices << " " << choice->choices[i] << "=" << String(r.convertTo0to1(static_cast<float>(i)), 5);

        String actual = metadata;
        for (auto probe : probes) actual << " " << String(probe, 3);
        actual << choices;
        if (reference != nullptr)
        {
            check(static_cast<bool>(std::getline(*reference, row)), "Unexpected parameter: " + actual);
            if (row != actual.toStdString())
            {
                const auto diff = "\nExpected: " + String(row) + "\nActual:   " + actual;
                check(matchesParameter(row, metadata.toStdString(), probes, range.interval == 0.0f,
                                       choices.toStdString()), "Parameter contract changed" + diff);
                std::cout << "Probe rounding" << diff << '\n';
            }
        }
        result << actual << "\n";
    }
    if (reference != nullptr && std::getline(*reference, row))
        check(false, "Missing parameter: " + String(row));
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
    q->setStateInformation(data.getData(), static_cast<int>(data.getSize() / 2));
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

    // Remove one APVTS field from a valid session. A new instance must
    // retain its default for that field and restore every present value.
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), static_cast<int>(data.getSize()));
    check(xml != nullptr, "Expected XML session");
    auto partial = juce::ValueTree::fromXml(*xml);
    const auto missing = partial.getChildWithProperty("id", first->getParameterID());
    check(missing.isValid(), "Missing saved parameter " + first->getParameterID());
    partial.removeChild(missing, nullptr);
    q = std::make_unique<P>();
    restore(*q, partial);
    first->setValueNotifyingHost(first->getDefaultValue());
    verify();
    for (auto* a : p.getParameters()) a->setValueNotifyingHost(a->getDefaultValue());
}

inline void checkHeap(const HeapActivity& h, const String& where)
{
    if (!h.empty())
        check(false, where + " new=" + String(h.news) + " delete=" + String(h.deletes)
              + " malloc=" + String(h.mallocs) + " calloc=" + String(h.callocs)
              + " realloc=" + String(h.reallocs) + " free=" + String(h.frees));
}

inline void exercise(juce::AudioProcessor& p)
{
   #if !JUCE_DEBUG || defined(KIT_DISABLE_TRACE)
    struct DisabledTrace { KIT_TRACE_MEMBER("test") };
    static_assert(std::is_empty_v<DisabledTrace>);
    int evaluated = 0;
    KIT_TRACE_BLOCK(++evaluated, 0.0f);
    check(evaluated == 0, "Disabled trace evaluated its arguments");
   #endif
    check(heapProbeWorks(), "Heap instrumentation failed its positive control");
    Transport host;
    p.setPlayHead(&host);
    const juce::ScopeGuard detach([&] { p.setPlayHead(nullptr); });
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
            constexpr Signal signals[] { Signal::silence, Signal::impulse, Signal::constant, Signal::sine, Signal::noise };
            constexpr int blockCount = static_cast<int>(std::size(sizes));
            constexpr int signalCount = static_cast<int>(std::size(signals));
            for (int block = 0; block < blockCount * signalCount; ++block)
            {
                if (block == 1) { host.bpm = 95; host.meter = {7, 8}; }
                if (block == 2) host.playing = false;
                if (block == 3) { host.playing = true; host.ppq = 0; }
                if (block == 4) host.valid = false;
                const int n = sizes[block % blockCount];
                const int signal = (block + block / blockCount) % signalCount;
                juce::AudioBuffer<float> buffer(juce::jmax(in + side, out), n);
                gen.sample = 0;
                for (int i = 0; i < n; ++i)
                {
                    auto x = gen.next(signals[signal], rate);
                    for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.setSample(c, i, x);
                }
                const float automation = static_cast<float>(block % 3) * 0.5f;
                if (block > 0)
                    for (auto* a : p.getParameters())
                    {
                        const auto id = dynamic_cast<juce::RangedAudioParameter&>(*a).getParameterID();
                        if (!id.contains("_trig_") && !id.startsWith("fb_"))
                            a->setValueNotifyingHost(automation);
                    }
                const auto heap = measureHeap([&] { p.processBlock(buffer, midi); });
                const auto where = String(rate) + " Hz " + String(in) + ":" + String(out) + ":" + String(side)
                                + " block " + String(block) + " n=" + String(n)
                                + " signal=" + String(signal) + " automation=" + String(automation);
                checkHeap(heap, where);
                check(std::isfinite(p.getTailLengthSeconds()) && p.getTailLengthSeconds() >= 0, where + " invalid tail");
                check(latency == p.getLatencySamples(), where + " latency changed");
                for (int c = 0; c < out; ++c)
                    for (int i = 0; i < n; ++i)
                        if (!std::isfinite(buffer.getSample(c, i)))
                            check(false, where + " non-finite channel=" + String(c) + " sample=" + String(i));
                host.advance(n, rate);
            }
            p.releaseResources();
            for (auto* a : p.getParameters()) a->setValueNotifyingHost(a->getDefaultValue());
        }
    }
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
    std::istringstream reference(expected.toStdString());
    schema(*p, &reference);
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
