#pragma once
#include "../presets/Presets.h"

namespace kit {
class PresetRow final : public juce::Component
{
public:
    explicit PresetRow(PresetManager& manager) : presets(manager)
    {
        if (!PresetManager::authoring()) return;
        addAndMakeVisible(box);
        addAndMakeVisible(save);
        box.onChange = [this] {
            if (box.getSelectedId() != 0 && !presets.apply(box.getSelectedItemIndex()))
                box.setText("Invalid preset", juce::dontSendNotification);
        };
        save.onClick = [this] { prompt(); };
        refresh();
        setVisible(true);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        save.setBounds(area.removeFromRight(54));
        area.removeFromRight(6);
        box.setBounds(area);
    }

private:
    void refresh()
    {
        box.clear(juce::dontSendNotification);
        box.setTextWhenNothingSelected("Presets");
        for (int i = 0; i < presets.numPresets(); ++i)
            box.addItem(presets.getName(i), i + 1);
    }
    void prompt()
    {
        dialog = std::make_unique<juce::AlertWindow>("Save preset", PresetManager::presetDir().getFullPathName(),
                                                     juce::MessageBoxIconType::NoIcon, this);
        dialog->addTextEditor("name", "New Preset");
        dialog->addButton("Save", 1);
        dialog->addButton("Cancel", 0);
        dialog->enterModalState(true, juce::ModalCallbackFunction::create([self = SafePointer<PresetRow>(this)](int result) {
            if (!self || !self->dialog) return;
            if (result == 1)
            {
                if (self->presets.save(self->dialog->getTextEditorContents("name"))) self->refresh();
                else self->box.setText("Save failed", juce::dontSendNotification);
            }
            self->dialog.reset();
        }), false);
    }
    PresetManager& presets;
    juce::ComboBox box;
    juce::TextButton save {"SAVE"};
    std::unique_ptr<juce::AlertWindow> dialog;
};
}
