#include "CustomAudioEditor.h"

static juce::RangedAudioParameter&
findParameter(RNBO::JuceAudioProcessor* p, const juce::String& name)
{
    for (auto* param : p->getParameters())
    {
        if (param->getName(128) == name)
            return static_cast<juce::RangedAudioParameter&>(*param);
    }

    throw std::runtime_error("Parameter not found: " + name.toStdString());
}

// Crea un knob, lo collega al parametro e lo aggiunge alla finestra.
// Gli angoli sono in gradi, con 0 = tacca in alto (es. -135 e +135).
ImageKnob* CustomAudioEditor::addKnob (const void* imageData, size_t imageSize,
                                       const String& paramName, const String& labelText,
                                       float startDegrees, float endDegrees,
                                       const StringArray& choices)
{
    auto knob = std::make_unique<ImageKnob> (imageData, imageSize);
    auto* k = knob.get();

    auto& param = findParameter (_audioProcessor, paramName);
    k->attachment = std::make_unique<SliderParameterAttachment> (param, k->slider);

    k->slider.setLookAndFeel (&k->lookAndFeel);
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    k->slider.setRotaryParameters (degreesToRadians (360.0f + startDegrees),
                                   degreesToRadians (360.0f + endDegrees),
                                   true);

    // Doppio clic = torna al valore iniziale (solo per i knob continui).
    if (choices.isEmpty())
        k->slider.setDoubleClickReturnValue (true, param.convertFrom0to1 (param.getDefaultValue()));

    addAndMakeVisible (k->slider);

    k->name = labelText;
    k->choices = choices;
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (13.0f));
    addAndMakeVisible (k->label);

    k->slider.onValueChange = [k] { k->updateLabel(); };
    k->updateLabel();

    _knobs.push_back (std::move (knob));
    return k;
}

CustomAudioEditor::CustomAudioEditor (RNBO::JuceAudioProcessor* const p,
                                      RNBO::CoreObject& rnboObject)
    : AudioProcessorEditor (p)
    , _audioProcessor (p)
    , _rnboObject (rnboObject)
{
    const StringArray waves      { "Sine", "Saw", "Triangle", "Square" };  // cycle, saw, tri, rect
    const StringArray noiseTypes { "White", "Pink" };
    const StringArray offOn      { "Off", "On" };

    // ----- RIGA 1: oscillatori (forma d'onda a 4 scatti + volume continuo) -----
    _wave1 = addKnob (KnobBinaryData::knob_oscillator_1_png, KnobBinaryData::knob_oscillator_1_pngSize,
                      "waveform1", "Wave 1", -45.0f, 45.0f, waves);
    _vol1  = addKnob (KnobBinaryData::knob_volume_png, KnobBinaryData::knob_volume_pngSize,
                      "Volume1", "Volume 1", -135.0f, 135.0f);

    _wave2 = addKnob (KnobBinaryData::knob_oscillator_2_png, KnobBinaryData::knob_oscillator_2_pngSize,
                      "waveform2", "Wave 2", -45.0f, 45.0f, waves);
    _vol2  = addKnob (KnobBinaryData::knob_volume_png, KnobBinaryData::knob_volume_pngSize,
                      "Volume2", "Volume 2", -135.0f, 135.0f);

    _wave3 = addKnob (KnobBinaryData::knob_oscillator_3_png, KnobBinaryData::knob_oscillator_3_pngSize,
                      "waveform3", "Wave 3", -45.0f, 45.0f, waves);
    _vol3  = addKnob (KnobBinaryData::knob_volume_png, KnobBinaryData::knob_volume_pngSize,
                      "Volume3", "Volume 3", -135.0f, 135.0f);

    // ----- RIGA 2: noise -----
    _noiseType = addKnob (KnobBinaryData::knob_noise_png, KnobBinaryData::knob_noise_pngSize,
                          "noise", "Noise type", -22.5f, 22.5f, noiseTypes);
    _noiseOn   = addKnob (KnobBinaryData::knob_on_off_noise_png, KnobBinaryData::knob_on_off_noise_pngSize,
                          "active", "Noise", -22.5f, 22.5f, offOn);
    _noiseVol  = addKnob (KnobBinaryData::knob_volume_png, KnobBinaryData::knob_volume_pngSize,
                          "Volume_Noise", "Noise vol", -135.0f, 135.0f);

    // ----- RIGA 2: ADSR (continui) -----
    _attack  = addKnob (KnobBinaryData::knob_adsr_attack_png, KnobBinaryData::knob_adsr_attack_pngSize,
                        "attack", "Attack", -135.0f, 135.0f);
    _decay   = addKnob (KnobBinaryData::knob_adsr_decay_png, KnobBinaryData::knob_adsr_decay_pngSize,
                        "decay", "Decay", -135.0f, 135.0f);
    _sustain = addKnob (KnobBinaryData::knob_adsr_sustain_png, KnobBinaryData::knob_adsr_sustain_pngSize,
                        "sustain", "Sustain", -135.0f, 135.0f);
    _release = addKnob (KnobBinaryData::knob_adsr_release_png, KnobBinaryData::knob_adsr_release_pngSize,
                        "release", "Release", -135.0f, 135.0f);

    // ----- TITOLO -----
    _titleLabel.setText ("Vintage6", dontSendNotification);
    _titleLabel.setJustificationType (Justification::centred);
    _titleLabel.setFont (FontOptions (20.0f, Font::bold));
    addAndMakeVisible (_titleLabel);

    setSize (760, 380);
}

CustomAudioEditor::~CustomAudioEditor()
{
    _knobs.clear();
}

void CustomAudioEditor::paint (Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (ResizableWindow::backgroundColourId));
}

void CustomAudioEditor::resized()
{
    auto area = getLocalBounds().reduced (16);

    _titleLabel.setBounds (area.removeFromTop (32));
    area.removeFromTop (8);

    const int cellWidth = area.getWidth() / 7;   // la riga più lunga ha 7 knob
    const int rowHeight = area.getHeight() / 2;

    auto row1 = area.removeFromTop (rowHeight);
    auto row2 = area;

    // Dispone i knob di una riga uno accanto all'altro, centrati.
    auto layoutRow = [cellWidth] (Rectangle<int> row, std::initializer_list<ImageKnob*> items)
    {
        row = row.withSizeKeepingCentre (cellWidth * (int) items.size(), row.getHeight());

        for (auto* knob : items)
        {
            auto cell = row.removeFromLeft (cellWidth).reduced (6);
            knob->label.setBounds (cell.removeFromBottom (34));

            const int side = jmin (cell.getWidth(), cell.getHeight());
            knob->slider.setBounds (cell.withSizeKeepingCentre (side, side));
        }
    };

    layoutRow (row1, { _wave1, _vol1, _wave2, _vol2, _wave3, _vol3 });
    layoutRow (row2, { _noiseType, _noiseOn, _noiseVol, _attack, _decay, _sustain, _release });
}
