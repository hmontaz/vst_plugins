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
        for (auto* piano : { keyboard, outputKeyboard })
        {
            int arrowCount = 0;
            for (auto* child : piano->getChildren())
                if (auto* arrow = dynamic_cast<juce::Button*>(child))
                {
                    ++arrowCount;
                    check(arrow->getMouseCursor() == juce::MouseCursor::PointingHandCursor,
                          "Keyboard scroll buttons must use the pointing-hand cursor");
                }
            check(arrowCount == 2, "Each keyboard must have two scroll buttons");
            juce::Image normal(juce::Image::ARGB, 20, 80, true);
            juce::Image hover(juce::Image::ARGB, 20, 80, true);
            {
                juce::Graphics normalGraphics(normal), hoverGraphics(hover);
                piano->drawUpDownButton(normalGraphics, 20, 80, false, false, true);
                piano->drawUpDownButton(hoverGraphics, 20, 80, true, false, true);
            }
            check(normal.getPixelAt(1, 1) != hover.getPixelAt(1, 1),
                  "Keyboard scroll buttons must change background on hover");
        }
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

    juce::Button* add = nullptr;
    juce::Button* cancel = nullptr;
    juce::Button* save = nullptr;
    juce::ListBox* list = nullptr;
    juce::DrawableButton* latch = nullptr;
    juce::ToggleButton* ignoreOctave = nullptr;
    for (auto* child : editor.getChildren())
    {
        if (auto* button = dynamic_cast<juce::Button*>(child))
        {
            check(button->getMouseCursor() == juce::MouseCursor::PointingHandCursor,
                  "Editor buttons must use the pointing-hand cursor");
            if (button->getButtonText() == "Add") add = button;
            if (button->getButtonText() == "Cancel") cancel = button;
            if (button->getButtonText() == "Save") save = button;
            if (button->getButtonText() == "Latch") latch = dynamic_cast<juce::DrawableButton*>(button);
            if (button->getButtonText() == "Ignore octave") ignoreOctave = dynamic_cast<juce::ToggleButton*>(button);
        }
        if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
            list = candidate;
    }
    const auto checkHover = [&check](juce::Button& button)
    {
        juce::Image normal(juce::Image::ARGB, button.getWidth(), button.getHeight(), true);
        juce::Image hover(juce::Image::ARGB, button.getWidth(), button.getHeight(), true);
        auto draw = [&button](juce::Graphics& graphics, bool highlighted)
        {
            auto& look = button.getLookAndFeel();
            if (auto* drawable = dynamic_cast<juce::DrawableButton*>(&button))
                look.drawDrawableButton(graphics, *drawable, highlighted, false);
            else if (auto* toggle = dynamic_cast<juce::ToggleButton*>(&button))
                look.drawToggleButton(graphics, *toggle, highlighted, false);
            else
                look.drawButtonBackground(graphics, button,
                                          button.findColour(juce::TextButton::buttonColourId), highlighted, false);
        };
        {
            juce::Graphics normalGraphics(normal), hoverGraphics(hover);
            draw(normalGraphics, false);
            draw(hoverGraphics, true);
        }
        bool different = false;
        for (int y = 0; y < button.getHeight() && ! different; ++y)
            for (int x = 0; x < button.getWidth() && ! different; ++x)
                different = normal.getPixelAt(x, y) != hover.getPixelAt(x, y);
        check(different, "Enabled buttons must visibly change colour on hover");
    };
    check(latch != nullptr && ignoreOctave != nullptr, "Hover tests require the latch and octave controls");
    if (latch != nullptr && ignoreOctave != nullptr && add != nullptr)
    {
        checkHover(*latch);
        const auto normal = latch->createComponentSnapshot(latch->getLocalBounds());
        const juce::Point<float> position(2.0f, 2.0f);
        const auto time = juce::Time::getCurrentTime();
        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                     {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, latch, latch,
                                     time, position, time, 1, false);
        static_cast<juce::Component*>(latch)->mouseEnter(event);
        const auto hovered = latch->createComponentSnapshot(latch->getLocalBounds());
        check(normal.getPixelAt(2, 2) != hovered.getPixelAt(2, 2),
              "Moving the mouse over an icon button must show its hover colour");
        static_cast<juce::Component*>(latch)->mouseExit(event);
        latch->setToggleState(true, juce::dontSendNotification);
        checkHover(*latch);
        latch->setToggleState(false, juce::dontSendNotification);
        checkHover(*add);
        checkHover(*ignoreOctave);
    }
    check(add != nullptr && cancel != nullptr && save != nullptr && list != nullptr,
          "Edit border tests require the mapping controls");
    if (add != nullptr && cancel != nullptr && save != nullptr && list != nullptr)
    {
        const auto snapshot = [&editor] { return editor.createComponentSnapshot(editor.getLocalBounds()); };
        const auto topEdge = [&editor](const juce::Image& image)
        {
            return image.getPixelAt(editor.getWidth() / 2, 1);
        };
        const auto idleColour = topEdge(snapshot());
        add->onClick();
        const auto editingImage = snapshot();
        const auto borderColour = topEdge(editingImage);
        check(borderColour != idleColour
              && editingImage.getPixelAt(1, editor.getHeight() / 2) == borderColour
              && editingImage.getPixelAt(editor.getWidth() - 2, editor.getHeight() / 2) == borderColour
              && editingImage.getPixelAt(editor.getWidth() / 2, editor.getHeight() - 2) == borderColour,
              "Edit mode must show a distinct border around all four edges");
        editor.setBoundsConstrained({ 0, 0, 900, 600 });
        const auto resizedImage = snapshot();
        check(topEdge(resizedImage) == borderColour
              && resizedImage.getPixelAt(editor.getWidth() - 2, editor.getHeight() / 2) == borderColour
              && resizedImage.getPixelAt(editor.getWidth() / 2, editor.getHeight() - 2) == borderColour,
              "The edit border must follow the resized editor");
        cancel->onClick();
        check(topEdge(snapshot()) == idleColour, "Cancelling must remove the edit border");
        add->onClick();
        save->onClick();
        check(topEdge(snapshot()) == idleColour, "Saving must remove the edit border");
        auto* row = list->getComponentForRowNumber(0);
        juce::Button* edit = nullptr;
        if (row != nullptr)
            for (auto* child : row->getChildren())
                if (auto* button = dynamic_cast<juce::Button*>(child))
                if (button->getButtonText() == "Edit") edit = button;
        check(edit != nullptr, "The saved mapping must have an Edit button");
        if (edit != nullptr)
        {
            check(edit->getMouseCursor() == juce::MouseCursor::PointingHandCursor,
                  "Mapping-row edit buttons must use the pointing-hand cursor");
            checkHover(*edit);
            edit->onClick();
            check(topEdge(snapshot()) == borderColour, "Editing an existing mapping must show the border");
            auto replacement = processor.getMappings();
            replacement[0].title = "Restored";
            processor.setMappings(replacement);
            save->onClick();
            check(topEdge(snapshot()) == idleColour, "Discarding a stale draft must remove the border");
        }
    }
}
