#pragma once
#include "Processor.h"

namespace kit {
template<class P>
void presetTests(P& p, const juce::File& fixture)
{
    auto& bank = p.getPresets();
    for (int i = 0; i < bank.numEmbedded(); ++i)
    {
        for (auto item : bank.original(i))
            if (item.hasType("PARAM"))
                check(p.getAPVTS().getParameter(item["id"].toString()) != nullptr, "Stale factory ID");
        check(bank.apply(i), "Invalid factory program");
    }
    const auto xml = juce::parseXML(fixture);
    check(xml != nullptr, "Missing preset fixture");
    auto partial = juce::ValueTree::fromXml(*xml);
    auto* first = p.getAPVTS().getParameter(partial.getChild(0)["id"].toString());
    check(first != nullptr, "Stale fixture ID");
    for (auto* a : p.getParameters()) a->setValueNotifyingHost(0.75f);
    const auto full = bank.capture();
    check(bank.applyTree(full) && bank.applyTree(partial), "Full to partial preset");
    check(std::abs(first->convertFrom0to1(first->getValue()) - 0.25f) < 1e-4f, "Partial field");
    for (auto* a : p.getParameters())
        if (a != first)
            check(std::abs(a->getValue() - a->getDefaultValue()) < 1e-4f, "Preset bleed " + a->getName(64));
    const auto before = bank.capture();
    for (auto key : {"plugin", "presetVersion"})
    {
        auto wrong = partial.createCopy();
        wrong.setProperty(key, "wrong", nullptr);
        check(!bank.applyTree(wrong) && before.isEquivalentTo(bank.capture()), "Invalid preset changed state");
    }
    const auto testDir = fixture.getSiblingFile("test-presets");
    check(bank.presetDir() == testDir, "CTest must supply an isolated preset directory");
    const auto unique = "Roundtrip_" + juce::Uuid().toString();
    check(bank.save(unique), "Failed to write preset");
    bank.resetToDefaults();
    bool loaded = false;
    for (int i = bank.numEmbedded(); i < bank.numPresets(); ++i)
        if (bank.getName(i) == unique.replaceCharacter('_', ' ')) loaded = bank.apply(i);
    check(loaded && std::abs(first->convertFrom0to1(first->getValue()) - 0.25f) < 1e-4f,
          "Saved preset did not reload");
    for (auto file : testDir.findChildFiles(juce::File::findFiles, false, "*-" + unique + ".xml"))
        check(file.deleteFile(), "Could not remove test file");
    partial.getChild(0).setProperty("value", "NaN", nullptr);
    check(!bank.applyTree(partial) && before.isEquivalentTo(bank.capture()), "Corrupt preset changed state");
    bank.resetToDefaults();
}
}
