// Adapted from VarispeedDelay, copyright (c) 2026 Valentine Silvansky, MIT.
#include "Presets.h"

#if defined(KIT_HAS_PRESETS)
 #include <BinaryData.h>
#endif

namespace kit {
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    loadEmbedded();
    if (authoring()) rescan();
}

juce::File PresetManager::presetDir()
{
    if (auto env = juce::SystemStats::getEnvironmentVariable (KIT_PRESET_ENV, {}); env.isNotEmpty())
        return juce::File (env);

    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
             .getChildFile (JucePlugin_Name)
             .getChildFile ("Presets");
}

juce::String PresetManager::displayName (const juce::String& fileName)
{
    auto n = fileName.upToLastOccurrenceOf (".xml", false, true);
    auto prefix = n.upToFirstOccurrenceOf("-", false, false);
    if (prefix.length() >= 2 && prefix.containsOnly("0123456789") && n.containsChar('-'))
        n = n.substring(prefix.length() + 1);
    return n.replaceCharacter ('_', ' ');
}

void PresetManager::loadEmbedded()
{

#if defined(KIT_HAS_PRESETS)
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const auto* originalName = BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[i]);
        if (originalName == nullptr) continue;

        const juce::String file (originalName);
        if (! file.endsWithIgnoreCase (".xml")) continue;

        int size = 0;
        if (const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
            if (auto xml = juce::parseXML (juce::String::createStringFromData (data, size)))
                embedded.add ({ displayName (file), juce::ValueTree::fromXml (*xml) });
    }

    std::sort (embedded.begin(), embedded.end(),
               [] (const Entry& a, const Entry& b) { return a.name < b.name; });
#endif

}

void PresetManager::rescan()
{
    userFiles.clearQuick();
    auto dir = presetDir();
    if (dir.isDirectory())
        for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.xml"))
            userFiles.add (f);

    std::sort (userFiles.begin(), userFiles.end(),
               [] (const juce::File& a, const juce::File& b) { return a.getFileName() < b.getFileName(); });
}

juce::String PresetManager::getName (int index) const
{
    if (index < 0) return {};
    if (index < embedded.size()) return embedded.getReference (index).name;

    const int u = index - embedded.size();
    if (u < userFiles.size()) return displayName (userFiles.getReference (u).getFileName());
    return {};
}

void PresetManager::resetToDefaults()
{
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

bool PresetManager::applyTree (const juce::ValueTree& tree)
{
    if (!tree.hasType(apvts.state.getType())) return false;
    const auto product = tree.getProperty("plugin").toString();
    const auto version = tree.getProperty("presetVersion").toString();
    const bool legacy = product.isEmpty() && version.isEmpty() && KIT_ALLOW_LEGACY;
    if (!legacy && (product != JucePlugin_Name || version != "1")) return false;

    bool recognized = false;
    for (auto item : tree)
    {
        if (!item.hasType("PARAM")) continue;
        auto* p = apvts.getParameter(item.getProperty("id").toString());
        if (!p) continue;
        const auto text = item.getProperty("value").toString();
        char* end = nullptr;
        const auto value = std::strtof(text.toRawUTF8(), &end);
        if (text.isEmpty() || *end != 0 || !std::isfinite(value)) return false;
        const auto& range = p->getNormalisableRange();
        if (value < range.start || value > range.end || (p->isDiscrete() && std::floor(value) < value)) return false;
        recognized = true;
    }
    const auto childData = defaultChild.isValid() ? tree.getChildWithName(defaultChild.getType()) : juce::ValueTree();
    if (!recognized && !childData.isValid()) return false;

    // Reset first: replaceState would leave parameters absent from the tree at their
    // current value, which is the classic preset-bleed bug.
    resetToDefaults();

    for (int i = 0; i < tree.getNumChildren(); ++i)
    {
        const auto child = tree.getChild (i);
        if (!child.hasType("PARAM") || ! child.hasProperty ("id") || ! child.hasProperty ("value")) continue;

        if (auto* p = apvts.getParameter (child.getProperty ("id").toString()))
        {
            const float v = (float) (double) child.getProperty ("value");
            p->setValueNotifyingHost (p->convertTo0to1 (v));
        }
    }
    if (defaultChild.isValid())
    {
        auto old = apvts.state.getChildWithName(defaultChild.getType());
        if (old.isValid()) apvts.state.removeChild(old, nullptr);
        apvts.state.appendChild((childData.isValid() ? childData : defaultChild).createCopy(), nullptr);
        onChange();
    }
    return true;
}

bool PresetManager::apply (int index)
{
    if (index < 0) return false;
    if (index < embedded.size()) return applyTree (embedded.getReference (index).tree);

    const int u = index - embedded.size();
    if (u >= userFiles.size()) return false;

    if (auto xml = juce::parseXML (userFiles.getReference (u)))
        return applyTree (juce::ValueTree::fromXml (*xml));
    return false;
}

juce::ValueTree PresetManager::capture() const
{
    auto tree = apvts.copyState();
    tree.setProperty("plugin", JucePlugin_Name, nullptr);
    tree.setProperty("presetVersion", 1, nullptr);
    return tree;
}

bool PresetManager::save (const juce::String& name)
{
    auto dir = presetDir();
    if (! dir.isDirectory() && ! dir.createDirectory()) return false;

    const auto clean = juce::File::createLegalFileName (name.trim()).replaceCharacter (' ', '_');
    if (clean.isEmpty()) return false;

    int next = 1;
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.xml"))
        next = juce::jmax (next, f.getFileName().upToFirstOccurrenceOf("-", false, false).getIntValue() + 1);

    const auto file = dir.getChildFile (juce::String (next).paddedLeft ('0', 2) + "-" + clean + ".xml");

    if (auto xml = capture().createXml())
    {
        if (file.exists() || ! file.replaceWithText (xml->toString())) return false;
        rescan();
        return true;
    }
    return false;
}

bool PresetManager::authoring()
{
   #if JUCE_DEBUG || defined(KIT_PRESET_AUTHORING)
    return true;
   #else
    return juce::JUCEApplicationBase::isStandaloneApp();
   #endif
}

void PresetManager::bindChild(const juce::Identifier& type, std::function<void()> changed)
{
    defaultChild = apvts.state.getChildWithName(type).createCopy();
    onChange = std::move(changed);
}

void PresetManager::selectProgram(int index)
{
    if (index >= 0 && index < numEmbedded() && applyTree(original(index))) program = index;
}
}
