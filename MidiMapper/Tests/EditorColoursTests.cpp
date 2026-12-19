#include "MidiTestSupport.h"
#include "../Source/PluginEditor.h"

void runEditorColoursTests(TestContext& check)
{
    MidiMapperProcessor processor;
    juce::AudioBuffer<float> audio(0, 128);
    juce::MidiBuffer midi;
    const auto process = [&](const juce::MidiMessage& message)
    {
        processPassthrough(check, processor, audio, midi, message);
    };

    processor.prepareToPlay(44100.0, 128);
    processor.setEditing(true);
    processor.processBlock(audio, midi);
    midi.clear();
    MidiMapperEditor editor(processor);
    juce::MidiKeyboardComponent* keyboard = nullptr;
    juce::MidiKeyboardComponent* outputKeyboard = nullptr;
    for (auto* child : editor.getChildren())
        if (auto* candidate = dynamic_cast<juce::MidiKeyboardComponent*>(child))
        {
            if (candidate->getName() == "Input keyboard")
                keyboard = candidate;
            else if (candidate->getName() == "Output keyboard")
                outputKeyboard = candidate;
        }
    check(keyboard != nullptr && outputKeyboard != nullptr, "Both keyboards must be available for colour tests");
    if (keyboard != nullptr && outputKeyboard != nullptr)
    {
        process(juce::MidiMessage::noteOn(1, 60, 0.8f));
        process(juce::MidiMessage::noteOn(1, 61, 0.8f));
        juce::Thread::sleep(50);
        juce::Timer::callPendingTimersSynchronously();
        const auto image = keyboard->createComponentSnapshot(keyboard->getLocalBounds());
        for (const int note : { 60, 61 })
        {
            const auto key = keyboard->getRectangleForKey(note);
            const auto colour = image.getPixelAt(juce::roundToInt(key.getCentreX()),
                                                 juce::roundToInt(key.getY() + key.getHeight() * 0.8f));
            check(colour.getRed() > 100 && colour.getGreen() > 200 && colour.getBlue() > 140
                      && colour.getGreen() > colour.getRed() && colour.getGreen() > colour.getBlue(),
                  "Active white and black input keys must appear light green");
        }
        process(juce::MidiMessage::noteOff(1, 60));
        process(juce::MidiMessage::noteOff(1, 61));
        check(keyboard->findColour(juce::MidiKeyboardComponent::keyDownOverlayColourId)
                  != outputKeyboard->findColour(juce::MidiKeyboardComponent::keyDownOverlayColourId),
              "Changing input key colour must not change the output keyboard");
        juce::Image hoverImage(juce::Image::RGB, 40, 80, true);
        {
            juce::Graphics hoverGraphics(hoverImage);
            hoverGraphics.fillAll(juce::Colours::white);
            keyboard->drawWhiteNote(60, hoverGraphics, hoverImage.getBounds().toFloat(), false, true,
                                    juce::Colours::transparentBlack, juce::Colours::transparentBlack);
        }
        const auto hoverColour = hoverImage.getPixelAt(20, 40);
        check(hoverColour.getRed() > 200 && hoverColour.getGreen() > 230 && hoverColour.getBlue() > 200
                  && hoverColour.getGreen() > hoverColour.getRed()
                  && hoverColour.getGreen() > hoverColour.getBlue(),
              "Hovering over an input key must produce a very light green");
        check(keyboard->findColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId)
                  != outputKeyboard->findColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId),
              "Changing input hover colour must not change the output keyboard");
        juce::MidiKeyboardState defaultKeyboardState;
        juce::MidiKeyboardComponent defaultKeyboard(defaultKeyboardState, juce::MidiKeyboardComponent::horizontalKeyboard);
        check(outputKeyboard->findColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId)
                  != defaultKeyboard.findColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId),
              "The output keyboard must use a custom hover colour");
        {
            juce::Graphics hoverGraphics(hoverImage);
            hoverGraphics.fillAll(juce::Colours::white);
            outputKeyboard->drawWhiteNote(60, hoverGraphics, hoverImage.getBounds().toFloat(), false, true,
                                          juce::Colours::transparentBlack, juce::Colours::transparentBlack);
        }
        const auto outputHoverColour = hoverImage.getPixelAt(20, 40);
        check(outputHoverColour.getRed() > outputHoverColour.getGreen()
                  && outputHoverColour.getGreen() > 230 && outputHoverColour.getBlue() > 200
                  && outputHoverColour.getGreen() > outputHoverColour.getBlue(),
              "Hovering over an output key must produce a light warm yellow");
    }
}
