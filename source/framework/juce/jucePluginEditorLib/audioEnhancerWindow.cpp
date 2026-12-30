#include "audioEnhancerWindow.h"

#include "jucePluginLib/audioEnhancer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace jucePluginEditorLib
{
	namespace
	{
		juce::String formatFrequency(const float frequency)
		{
			if (frequency >= 1000.0f)
				return juce::String(frequency / 1000.0f, frequency >= 10000.0f ? 0 : 1) + " kHz";
			return juce::String(frequency, frequency < 100.0f ? 1 : 0) + " Hz";
		}

		class EnhancerContent final : public juce::Component, private juce::Timer
		{
		public:
			explicit EnhancerContent(pluginLib::AudioEnhancer& _enhancer, std::function<void()> _stateChanged)
				: m_enhancer(_enhancer), m_stateChanged(std::move(_stateChanged))
			{
				setOpaque(true);
				m_title.setText("OUTPUT AUDIO ENHANCER", juce::dontSendNotification);
				m_title.setFont(juce::Font(22.0f, juce::Font::bold));
				m_title.setColour(juce::Label::textColourId, juce::Colour(0xfff4f6fa));
				addAndMakeVisible(m_title);

				m_subtitle.setText("FxSound DSP  •  Real-time output processing", juce::dontSendNotification);
				m_subtitle.setFont(juce::Font(12.0f));
				m_subtitle.setColour(juce::Label::textColourId, juce::Colour(0xff9da7b6));
				addAndMakeVisible(m_subtitle);

				m_power.setButtonText("Enable enhancer");
				m_power.setToggleState(m_enhancer.isEnabled(), juce::dontSendNotification);
				m_power.onClick = [this] { m_enhancer.setEnabled(m_power.getToggleState()); notifyStateChanged(); };
				addAndMakeVisible(m_power);

				m_eqEnabled.setButtonText("Graphic EQ");
				m_eqEnabled.setToggleState(m_enhancer.isEqEnabled(), juce::dontSendNotification);
				m_eqEnabled.onClick = [this] { m_enhancer.setEqEnabled(m_eqEnabled.getToggleState()); notifyStateChanged(); };
				addAndMakeVisible(m_eqEnabled);

				configureSlider(m_masterGain, "Master gain", -12.0, 12.0, m_enhancer.getMasterGainDb(), " dB");
				m_masterGain.setSliderStyle(juce::Slider::LinearHorizontal);
				m_masterGain.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 24);
				m_masterGain.onValueChange = [this] { m_enhancer.setMasterGainDb(static_cast<float>(m_masterGain.getValue())); notifyStateChanged(); };
				addAndMakeVisible(m_masterGain);

				static constexpr std::array<const char*, pluginLib::AudioEnhancer::kEffectCount> effectNames{
					"Fidelity", "Ambience", "Surround", "Dynamic Boost", "Bass Boost"
				};
				for (size_t i = 0; i < m_effects.size(); ++i)
				{
					configureSlider(m_effects[i], effectNames[i], 0.0, 10.0,
						m_enhancer.getEffectValue(static_cast<pluginLib::AudioEnhancer::Effect>(i)), "");
					m_effects[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
					m_effects[i].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 22);
					m_effects[i].onValueChange = [this, i]
					{
						m_enhancer.setEffectValue(static_cast<pluginLib::AudioEnhancer::Effect>(i),
							static_cast<float>(m_effects[i].getValue()));
						notifyStateChanged();
					};
					addAndMakeVisible(m_effects[i]);
					m_effectLabels[i].setText(effectNames[i], juce::dontSendNotification);
					m_effectLabels[i].setJustificationType(juce::Justification::centred);
					m_effectLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffd5dbe5));
					m_effectLabels[i].setFont(juce::Font(12.0f));
					addAndMakeVisible(m_effectLabels[i]);
				}

				m_eqCount = 0;

				m_eqHeading.setText("31-BAND GRAPHIC EQUALIZER", juce::dontSendNotification);
				m_eqHeading.setFont(juce::Font(14.0f, juce::Font::bold));
				m_eqHeading.setColour(juce::Label::textColourId, juce::Colour(0xffe5eaf1));
				addAndMakeVisible(m_eqHeading);

				m_resetEq.setButtonText("Reset EQ");
				m_resetEq.onClick = [this]
				{
					for (size_t i = 0; i < m_eqCount; ++i)
					{
						m_eqSliders[i].setValue(0.0, juce::sendNotificationSync);
					}
				};
				addAndMakeVisible(m_resetEq);

				m_footer.setText(m_eqCount == 0
					? "The DSP engine will initialise when the host starts audio."
					: "FxSound DfxDsp  •  All processing is local to this audio instance  •  AGPL-3.0",
					juce::dontSendNotification);
				m_footer.setFont(juce::Font(10.5f));
				m_footer.setColour(juce::Label::textColourId, juce::Colour(0xff8793a4));
				addAndMakeVisible(m_footer);

				refreshEqControls();
				startTimerHz(2);
			}

			void paint(juce::Graphics& g) override
			{
				g.fillAll(juce::Colour(0xff141a23));
				g.setColour(juce::Colour(0xff252f3d));
				g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(12.0f), 12.0f, 1.0f);
				g.setColour(juce::Colour(0xff202a36));
				g.drawRoundedRectangle(juce::Rectangle<float>(18.0f, 116.0f, static_cast<float>(getWidth() - 36), 178.0f), 9.0f, 1.0f);
				g.drawRoundedRectangle(juce::Rectangle<float>(18.0f, 315.0f, static_cast<float>(getWidth() - 36), static_cast<float>(getHeight() - 365)), 9.0f, 1.0f);
			}

			void resized() override
			{
				auto bounds = getLocalBounds().reduced(28);
				m_title.setBounds(bounds.removeFromTop(30));
				m_subtitle.setBounds(bounds.removeFromTop(24));
				bounds.removeFromTop(8);

				auto topRow = bounds.removeFromTop(54);
				m_power.setBounds(topRow.removeFromLeft(190).reduced(4, 8));
				m_eqEnabled.setBounds(topRow.removeFromLeft(140).reduced(4, 8));
				m_masterGain.setBounds(topRow.reduced(12, 0));

				bounds.removeFromTop(18);
				auto effectArea = bounds.removeFromTop(172);
				const int effectWidth = effectArea.getWidth() / static_cast<int>(m_effects.size());
				for (size_t i = 0; i < m_effects.size(); ++i)
				{
					auto column = effectArea.removeFromLeft(effectWidth).reduced(8, 0);
					m_effectLabels[i].setBounds(column.removeFromTop(24));
					m_effects[i].setBounds(column);
				}

				bounds.removeFromTop(22);
				auto eqArea = bounds;
				m_eqHeading.setBounds(eqArea.removeFromTop(24));
				m_resetEq.setBounds(eqArea.removeFromRight(100).removeFromTop(24).reduced(4, 0));
				eqArea.removeFromTop(8);

				if (m_eqCount > 0)
				{
					const int bandWidth = std::max(28, eqArea.getWidth() / static_cast<int>(m_eqCount));
					for (size_t i = 0; i < m_eqCount; ++i)
					{
						auto column = eqArea.removeFromLeft(bandWidth).reduced(2, 0);
						m_eqLabels[i].setBounds(column.removeFromBottom(22));
						m_eqSliders[i].setBounds(column);
					}
				}

				m_footer.setBounds(getLocalBounds().reduced(28).removeFromBottom(20));
			}

		private:
			void timerCallback() override
			{
				refreshEqControls();
			}

			void notifyStateChanged()
			{
				if (m_stateChanged)
					m_stateChanged();
			}

			void refreshEqControls()
			{
				const auto availableBands = std::min(m_enhancer.getEqBandCount(), m_eqSliders.size());
				if (availableBands <= m_eqCount)
					return;

				for (size_t i = m_eqCount; i < availableBands; ++i)
				{
					auto& slider = m_eqSliders[i];
					slider.setSliderStyle(juce::Slider::LinearVertical);
					slider.setRange(-12.0, 12.0, 0.1);
					slider.setValue(m_enhancer.getEqBandGain(i), juce::dontSendNotification);
					slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 18);
					slider.setColour(juce::Slider::trackColourId, juce::Colour(0xff55b7a6));
					slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe6edf6));
					slider.onValueChange = [this, i] { m_enhancer.setEqBandGain(i, static_cast<float>(m_eqSliders[i].getValue())); notifyStateChanged(); };
					addAndMakeVisible(slider);

					m_eqLabels[i].setText(formatFrequency(m_enhancer.getEqBandFrequency(i)), juce::dontSendNotification);
					m_eqLabels[i].setJustificationType(juce::Justification::centred);
					m_eqLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffc0cad8));
					m_eqLabels[i].setFont(juce::Font(10.5f));
					addAndMakeVisible(m_eqLabels[i]);
				}

				m_eqCount = availableBands;
				m_footer.setText("FxSound DfxDsp  •  All processing is local to this audio instance  •  AGPL-3.0",
					juce::dontSendNotification);
				resized();
				repaint();
			}

			static void configureSlider(juce::Slider& slider, const juce::String& name,
				const double minimum, const double maximum, const double value, const juce::String& suffix)
			{
				slider.setName(name);
				slider.setRange(minimum, maximum, 0.1);
				slider.setValue(value, juce::dontSendNotification);
				slider.setTextValueSuffix(suffix);
				slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff55b7a6));
				slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe6edf6));
				slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffedf1f7));
				slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff202a36));
				slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff394555));
			}

			pluginLib::AudioEnhancer& m_enhancer;
			std::function<void()> m_stateChanged;
			juce::Label m_title;
			juce::Label m_subtitle;
			juce::ToggleButton m_power;
			juce::ToggleButton m_eqEnabled;
			juce::Slider m_masterGain;
			std::array<juce::Slider, pluginLib::AudioEnhancer::kEffectCount> m_effects;
			std::array<juce::Label, pluginLib::AudioEnhancer::kEffectCount> m_effectLabels;
			std::array<juce::Slider, pluginLib::AudioEnhancer::kEqBandCount> m_eqSliders;
			std::array<juce::Label, pluginLib::AudioEnhancer::kEqBandCount> m_eqLabels;
			size_t m_eqCount = 0;
			juce::Label m_eqHeading;
			juce::TextButton m_resetEq;
			juce::Label m_footer;
		};
	}

	AudioEnhancerWindow::AudioEnhancerWindow(pluginLib::AudioEnhancer& enhancer, std::function<void()> stateChanged)
		: juce::DocumentWindow("Output Audio Enhancer", juce::Colour(0xff141a23),
			juce::DocumentWindow::allButtons, true)
	{
		setUsingNativeTitleBar(true);
		setResizable(true, true);
		setContentOwned(new EnhancerContent(enhancer, std::move(stateChanged)), true);
		centreWithSize(1120, 690);
		setVisible(true);
		toFront(true);
	}

	AudioEnhancerWindow::~AudioEnhancerWindow() = default;

	void AudioEnhancerWindow::closeButtonPressed()
	{
		setVisible(false);
	}
}
