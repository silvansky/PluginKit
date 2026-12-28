#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace sui {
inline void setCanvasSize(juce::AudioProcessorEditor& editor, int width, int height)
{
    editor.setResizable(true, true);
    editor.setResizeLimits(width / 2, height / 2, width * 2, height * 2);
    if (auto* c = editor.getConstrainer()) c->setFixedAspectRatio(static_cast<double>(width) / height);
    editor.setSize(width, height);
}

inline void scaleCanvas(juce::Component& content, int width, int height, int editorWidth)
{
    content.setBounds(0, 0, width, height);
    content.setTransform(juce::AffineTransform::scale(static_cast<float>(editorWidth) / static_cast<float>(width)));
}
}
