// Adapted from VarispeedDelay, copyright (c) 2026 Valentine Silvansky, MIT.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace kit {
class PresetManager
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState&);
    static juce::File presetDir();
    static bool authoring();
    void rescan();
    int numEmbedded() const { return embedded.size(); }
    int numPresets() const { return embedded.size() + userFiles.size(); }
    juce::String getName(int index) const;
    bool apply(int index);
    bool applyTree(const juce::ValueTree&);
    juce::ValueTree capture() const;
    bool save(const juce::String& name);
    void resetToDefaults();

    void bindChild(const juce::Identifier& type, std::function<void()> changed);
    int currentProgram() const { return program; }
    void selectProgram(int index);
    const juce::ValueTree& original(int index) const { return embedded.getReference(index).tree; }

private:
    void loadEmbedded();
    struct Entry { juce::String name; juce::ValueTree tree; };
    juce::AudioProcessorValueTreeState& apvts;
    juce::Array<Entry> embedded;
    juce::Array<juce::File> userFiles;
    juce::ValueTree defaultChild;
    std::function<void()> onChange;
    int program = 0;
    static juce::String displayName(const juce::String&);
};
}
