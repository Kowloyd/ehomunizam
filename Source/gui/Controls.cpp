// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/Controls.cpp
// =============================================================================
#include "Controls.h"
#include "Palette.h"

namespace eho::gui
{
    Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                const juce::String& captionText, KnobScale scale, Layout layoutToUse)
        : layout (layoutToUse), name (captionText.toUpperCase())
    {
        slider.setComponentID (paramID);
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setMouseDragSensitivity (220);
        slider.getProperties().set (props::scale, (int) scale);
        slider.onDragStart   = [this] { dragging = true;  refreshText(); };
        slider.onDragEnd     = [this] { dragging = false; refreshText(); };
        slider.onValueChange = [this] { refreshText(); };
        addAndMakeVisible (slider);

        for (auto* l : { &caption, &value })
        {
            l->setJustificationType (layout == Layout::vertical ? juce::Justification::centred
                                                                : juce::Justification::centredLeft);
            addAndMakeVisible (l);
        }
        value.setColour (juce::Label::textColourId, colours::amberLit);

        // Double-click the caption/value to type an exact value.
        juce::Label& editable = layout == Layout::vertical ? caption : value;
        editable.setEditable (false, true, false);
        editable.onEditorShow = [this, &editable]
        {
            if (auto* ed = editable.getCurrentTextEditor())
                ed->setText (slider.getTextFromValue (slider.getValue()), false);
        };
        editable.onTextChange = [this, &editable]
        {
            // A typed value is a complete edit: wrap it in a gesture so hosts
            // record it in touch/latch automation modes too.
            if (parameter != nullptr) parameter->beginChangeGesture();
            slider.setValue (slider.getValueFromText (editable.getText()), juce::sendNotificationSync);
            if (parameter != nullptr) parameter->endChangeGesture();
            refreshText();
        };
        editable.setTooltip ("Double-click to type a value");

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
        parameter  = state.getParameter (paramID);

        if (auto* p = parameter)
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));

        // receive hover events from the child slider as well
        addMouseListener (this, true);
        refreshText();
    }

    void Knob::mouseEnter (const juce::MouseEvent&) { hovering = true;  refreshText(); }
    void Knob::mouseExit  (const juce::MouseEvent&)
    {
        hovering = getLocalBounds().contains (getMouseXYRelative());
        refreshText();
    }

    void Knob::refreshText()
    {
        const auto valueText = slider.getTextFromValue (slider.getValue());

        if (layout == Layout::horizontal)
        {
            caption.setText (name, juce::dontSendNotification);
            value.setText (valueText, juce::dontSendNotification);
            return;
        }

        const bool showValue = hovering || dragging;
        if (! caption.isBeingEdited())
            caption.setText (showValue ? valueText : name, juce::dontSendNotification);
        caption.setColour (juce::Label::textColourId, showValue ? colours::amberLit : colours::engraving);
    }

    void Knob::resized()
    {
        auto area = getLocalBounds();

        if (layout == Layout::horizontal)
        {
            const int h = area.getHeight();
            slider.setBounds (area.removeFromLeft (h));
            area.removeFromLeft (juce::roundToInt ((float) h * 0.08f));
            const int lineH = juce::roundToInt ((float) h * 0.22f);
            auto text = area.withSizeKeepingCentre (area.getWidth(), lineH * 2);
            caption.setBounds (text.removeFromTop (lineH));
            value.setBounds (text);
            value.setVisible (true);
            caption.setFont (PanelLookAndFeel::font ((float) h * 0.18f, true));
            value.setFont   (PanelLookAndFeel::font ((float) h * 0.18f, true));
            return;
        }

        value.setVisible (false);
        caption.setFont (PanelLookAndFeel::font (juce::jmin ((float) area.getWidth() * 0.11f, (float) area.getHeight() * 0.12f), true));
        const int capH = juce::roundToInt ((float) area.getHeight() * 0.17f);
        caption.setBounds (area.removeFromBottom (capH));
        slider.setBounds (area);
    }

    // -------------------------------------------------------------------------
    ToggleSwitch::ToggleSwitch (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                                const juce::String& upLabel, const juce::String& downLabel)
        : up (upLabel.toUpperCase()), down (downLabel.toUpperCase())
    {
        setComponentID (paramID);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip ("Click to switch");

        auto* param = state.getParameter (paramID);
        jassert (param != nullptr);
        attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v)
        {
            selected = v >= 0.5f ? 1 : 0;
            repaint();
            if (onChange) onChange (selected);
        });
        attachment->sendInitialUpdate();
    }

    void ToggleSwitch::mouseDown (const juce::MouseEvent&)
    {
        attachment->setValueAsCompleteGesture (selected == 1 ? 0.0f : 1.0f);
    }

    void ToggleSwitch::paint (juce::Graphics& g)
    {
        const auto area = getLocalBounds().toFloat();
        const float h = area.getHeight(), w = area.getWidth();
        const float textH = juce::jmin (h * 0.115f, w * 0.10f);
        const auto c = area.getCentre();

        g.setFont (PanelLookAndFeel::font (textH, true));
        g.setColour (selected == 1 ? colours::amberLit : colours::engravingDim);
        g.drawText (up, area.withHeight (textH * 1.3f), juce::Justification::centred, false);
        g.setColour (selected == 0 ? colours::amberLit : colours::engravingDim);
        g.drawText (down, area.withTrimmedTop (h - textH * 1.3f), juce::Justification::centred, false);

        // hex nut
        const float nutR = juce::jmin (w, h) * 0.17f;
        juce::Path nut;
        nut.addPolygon (c, 6, nutR, 0.0f);
        g.setGradientFill (juce::ColourGradient (colours::chromeLight, c.x - nutR, c.y - nutR,
                                                 colours::chromeDark, c.x + nutR, c.y + nutR, false));
        g.fillPath (nut);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.strokePath (nut, juce::PathStrokeType (0.8f));
        g.setColour (colours::chromeDark);
        g.fillEllipse (juce::Rectangle<float> (nutR * 1.1f, nutR * 1.1f).withCentre (c));

        // bat lever
        const float dir = selected == 1 ? -1.0f : 1.0f;
        const float len = h * 0.30f;
        const juce::Point<float> tip (c.x, c.y + dir * len);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawLine ({ c.translated (1.5f, 2.0f), tip.translated (1.5f, 2.0f) }, nutR * 0.55f);
        juce::Path lever;
        lever.startNewSubPath (c);
        lever.lineTo (tip);
        g.setGradientFill (juce::ColourGradient (colours::chromeLight, c.x - nutR * 0.3f, c.y,
                                                 colours::chromeDark, c.x + nutR * 0.3f, c.y, false));
        g.strokePath (lever, juce::PathStrokeType (nutR * 0.42f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.fillEllipse (juce::Rectangle<float> (nutR * 0.75f, nutR * 0.75f).withCentre (tip));
    }
}
