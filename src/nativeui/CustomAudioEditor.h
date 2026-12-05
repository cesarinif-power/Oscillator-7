#pragma once

#include "JuceHeader.h"
#include "RNBO.h"
#include "RNBO_JuceAudioProcessor.h"
#include "KnobBinaryData.h"

// ---------------------------------------------------------------------
// Disegna un PNG e lo gira in base al valore dello slider.
// Gli angoli (start/end) arrivano da setRotaryParameters.
// ---------------------------------------------------------------------
class ImageKnobLookAndFeel : public LookAndFeel_V4
{
public:
    ImageKnobLookAndFeel (const void* imageData, size_t imageSize)
    {
        image = ImageCache::getFromMemory (imageData, (int) imageSize);

        // Rimpicciolisce a passi (1000 -> 500 -> 250) per avere bordi lisci.
        while (image.isValid() && image.getWidth() > 400)
            image = image.rescaled (image.getWidth() / 2, image.getHeight() / 2,
                                    Graphics::highResamplingQuality);
    }

    void drawRotarySlider (Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle,
                           Slider&) override
    {
        if (image.isNull())
            return;

        const float angle = rotaryStartAngle
                          + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        auto bounds = Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        const float side = jmin (bounds.getWidth(), bounds.getHeight());
        auto target = bounds.withSizeKeepingCentre (side, side);

        auto transform = AffineTransform::scale (side / (float) image.getWidth(),
                                                 side / (float) image.getHeight())
                             .translated (target.getX(), target.getY())
                             .rotated (angle, target.getCentreX(), target.getCentreY());

        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImageTransformed (image, transform);
    }

private:
    Image image;
};

// ---------------------------------------------------------------------
// Un knob completo: look, slider, scritta e collegamento al parametro.
// L'ordine dei membri conta: vengono distrutti al contrario.
// ---------------------------------------------------------------------
class ImageKnob
{
public:
    ImageKnob (const void* imageData, size_t imageSize)
        : lookAndFeel (imageData, imageSize) {}

    ~ImageKnob() { slider.setLookAndFeel (nullptr); }

    // Aggiorna la scritta: nome del knob + scelta attuale (se è a scatti).
    void updateLabel()
    {
        if (choices.isEmpty())
        {
            label.setText (name, dontSendNotification);
            return;
        }

        const double proportion = slider.valueToProportionOfLength (slider.getValue());
        const int index = jlimit (0, choices.size() - 1,
                                  roundToInt (proportion * (choices.size() - 1)));

        label.setText (name + "\n" + choices[index], dontSendNotification);
    }

    ImageKnobLookAndFeel lookAndFeel;
    Slider slider;
    Label label;
    std::unique_ptr<SliderParameterAttachment> attachment;
    StringArray choices;
    String name;
};

class CustomAudioEditor : public AudioProcessorEditor
{
public:
    CustomAudioEditor (RNBO::JuceAudioProcessor* const p, RNBO::CoreObject& rnboObject);
    ~CustomAudioEditor() override;
    void paint (Graphics& g) override;
    void resized() override;

private:
    ImageKnob* addKnob (const void* imageData, size_t imageSize,
                        const String& paramName, const String& labelText,
                        float startDegrees, float endDegrees,
                        const StringArray& choices = {});

    RNBO::JuceAudioProcessor* _audioProcessor;
    RNBO::CoreObject&         _rnboObject;

    Label _titleLabel;

    std::vector<std::unique_ptr<ImageKnob>> _knobs;

    // Riga 1: oscillatori
    ImageKnob *_wave1 = nullptr, *_vol1 = nullptr,
              *_wave2 = nullptr, *_vol2 = nullptr,
              *_wave3 = nullptr, *_vol3 = nullptr;

    // Riga 2: noise e ADSR
    ImageKnob *_noiseType = nullptr, *_noiseOn = nullptr, *_noiseVol = nullptr,
              *_attack = nullptr, *_decay = nullptr, *_sustain = nullptr, *_release = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CustomAudioEditor)
};
