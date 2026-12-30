#include "88emuplayer/ui/Emu88AudioEnhancerWindow.h"

#include "jucePluginLib/audioEnhancer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace emu88Player
{
	namespace
	{
		constexpr auto kBackground = 0xff101720;
		constexpr auto kCard = 0xff19232e;
		constexpr auto kCardEdge = 0xff293847;
		constexpr auto kAccent = 0xff56d6bf;
		constexpr auto kText = 0xffeff5f8;
		constexpr auto kMuted = 0xff8fa1ae;

		juce::String formatFrequency(const float frequency)
		{
			if(frequency >= 1000.0f)
				return juce::String(frequency / 1000.0f, frequency >= 10000.0f ? 0 : 1) + " kHz";
			return juce::String(frequency, frequency < 100.0f ? 1 : 0) + " Hz";
		}

		juce::String formatBandLabel(const float frequency)
		{
			if(frequency >= 1000.0f)
				return juce::String(frequency / 1000.0f, frequency >= 10000.0f ? 0 : 1) + "k";
			return juce::String(juce::roundToInt(frequency));
		}

		class EnhancerContent final : public juce::Component, private juce::Timer
		{
		public:
			explicit EnhancerContent(pluginLib::AudioEnhancer& _enhancer, std::function<void()> _stateChanged)
				: m_enhancer(_enhancer), m_stateChanged(std::move(_stateChanged))
			{
				setOpaque(true);

				m_title.setText("FxSound", juce::dontSendNotification);
				m_title.setFont(juce::Font(21.0f, juce::Font::bold));
				m_title.setColour(juce::Label::textColourId, juce::Colour(kText));
				addAndMakeVisible(m_title);

				m_subtitle.setText("OUTPUT ENHANCER     /     REAL-TIME AUDIO PROCESSING",
					juce::dontSendNotification);
				m_subtitle.setFont(juce::Font(9.5f, juce::Font::bold));
				m_subtitle.setColour(juce::Label::textColourId, juce::Colour(kMuted));
				addAndMakeVisible(m_subtitle);

				m_power.setButtonText("FX POWER");
				m_power.setClickingTogglesState(true);
				m_power.setToggleState(m_enhancer.isEnabled(), juce::dontSendNotification);
				styleToggle(m_power);
				m_power.onClick = [this]
				{
					m_enhancer.setEnabled(m_power.getToggleState());
					notifyStateChanged();
				};
				addAndMakeVisible(m_power);

				m_eqEnabled.setButtonText("GRAPHIC EQ");
				m_eqEnabled.setClickingTogglesState(true);
				m_eqEnabled.setToggleState(m_enhancer.isEqEnabled(), juce::dontSendNotification);
				styleToggle(m_eqEnabled);
				m_eqEnabled.onClick = [this]
				{
					m_enhancer.setEqEnabled(m_eqEnabled.getToggleState());
					notifyStateChanged();
				};
				addAndMakeVisible(m_eqEnabled);

				m_gainLabel.setText("OUTPUT GAIN", juce::dontSendNotification);
				m_gainLabel.setFont(juce::Font(9.5f, juce::Font::bold));
				m_gainLabel.setColour(juce::Label::textColourId, juce::Colour(kMuted));
				m_gainLabel.setJustificationType(juce::Justification::centredLeft);
				addAndMakeVisible(m_gainLabel);

				configureSlider(m_masterGain, -12.0, 12.0, m_enhancer.getMasterGainDb(), " dB");
				m_masterGain.setSliderStyle(juce::Slider::LinearHorizontal);
				m_masterGain.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 20);
				m_masterGain.onValueChange = [this]
				{
					m_enhancer.setMasterGainDb(static_cast<float>(m_masterGain.getValue()));
					notifyStateChanged();
				};
				addAndMakeVisible(m_masterGain);

				static constexpr std::array<const char*, pluginLib::AudioEnhancer::kEffectCount> effectNames{
					"Fidelity", "Ambience", "Surround", "Dynamic Boost", "Bass Boost"
				};
				for(size_t i = 0; i < m_effects.size(); ++i)
				{
					configureSlider(m_effects[i], 0.0, 10.0,
						m_enhancer.getEffectValue(static_cast<pluginLib::AudioEnhancer::Effect>(i)), "");
					m_effects[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
					m_effects[i].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 17);
					m_effects[i].onValueChange = [this, i]
					{
						m_enhancer.setEffectValue(static_cast<pluginLib::AudioEnhancer::Effect>(i),
							static_cast<float>(m_effects[i].getValue()));
						notifyStateChanged();
					};
					addAndMakeVisible(m_effects[i]);

					m_effectLabels[i].setText(effectNames[i], juce::dontSendNotification);
					m_effectLabels[i].setJustificationType(juce::Justification::centred);
					m_effectLabels[i].setColour(juce::Label::textColourId, juce::Colour(kText));
					m_effectLabels[i].setFont(juce::Font(11.0f, juce::Font::bold));
					addAndMakeVisible(m_effectLabels[i]);
				}

				m_eqHeading.setText("31-BAND EQUALIZER", juce::dontSendNotification);
				m_eqHeading.setFont(juce::Font(10.0f, juce::Font::bold));
				m_eqHeading.setColour(juce::Label::textColourId, juce::Colour(kText));
				addAndMakeVisible(m_eqHeading);

				m_eqHint.setText("The graphic equalizer becomes available when the audio engine is ready.",
					juce::dontSendNotification);
				m_eqHint.setFont(juce::Font(10.0f));
				m_eqHint.setColour(juce::Label::textColourId, juce::Colour(kMuted));
				m_eqHint.setJustificationType(juce::Justification::centred);
				addAndMakeVisible(m_eqHint);

				m_resetEq.setButtonText("RESET EQ");
				m_resetEq.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff263441));
				m_resetEq.setColour(juce::TextButton::textColourOffId, juce::Colour(kText));
				m_resetEq.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff314858));
				m_resetEq.onClick = [this]
				{
					for(size_t i = 0; i < m_eqCount; ++i)
						m_eqSliders[i].setValue(0.0, juce::sendNotificationSync);
				};
				addAndMakeVisible(m_resetEq);

				m_footer.setText("FxSound DfxDsp   /   Local processing   /   Changes saved automatically",
					juce::dontSendNotification);
				m_footer.setFont(juce::Font(9.0f));
				m_footer.setColour(juce::Label::textColourId, juce::Colour(kMuted));
				addAndMakeVisible(m_footer);

				refreshEqControls();
				startTimerHz(2);
			}

			void paint(juce::Graphics& g) override
			{
				g.fillAll(juce::Colour(kBackground));

				const auto drawCard = [&g](const juce::Rectangle<int>& bounds)
				{
					if(bounds.isEmpty())
						return;
					g.setColour(juce::Colour(kCard));
					g.fillRoundedRectangle(bounds.toFloat(), 10.0f);
					g.setColour(juce::Colour(kCardEdge));
					g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f), 10.0f, 1.0f);
				};
				drawCard(m_toolbarBounds);
				drawCard(m_effectBounds);
				drawCard(m_eqBounds);

				g.setColour(juce::Colour(kAccent));
				g.fillRoundedRectangle(juce::Rectangle<float>(
					static_cast<float>(m_toolbarBounds.getX() + 12),
					static_cast<float>(m_toolbarBounds.getY() + 9), 3.0f, 26.0f), 1.5f);

				if(!m_eqBounds.isEmpty())
				{
					const auto plot = m_eqBounds.toFloat().reduced(12.0f);
					g.setColour(juce::Colour(0xff334654));
					for(int i = 1; i < 4; ++i)
					{
						const auto y = plot.getY() + plot.getHeight() * static_cast<float>(i) / 4.0f;
						g.drawHorizontalLine(juce::roundToInt(y), plot.getX(), plot.getRight());
					}
					g.setColour(juce::Colour(0xff465c68));
					g.drawHorizontalLine(juce::roundToInt(plot.getCentreY()), plot.getX(), plot.getRight());
				}
			}

			void resized() override
			{
				auto bounds = getLocalBounds().reduced(16, 12);
				m_title.setBounds(bounds.removeFromTop(25));
				m_subtitle.setBounds(bounds.removeFromTop(15));
				bounds.removeFromTop(6);

				m_toolbarBounds = bounds.removeFromTop(48);
				auto toolbar = m_toolbarBounds.reduced(16, 6);
				m_power.setBounds(toolbar.removeFromLeft(126).reduced(2, 1));
				m_eqEnabled.setBounds(toolbar.removeFromLeft(112).reduced(2, 1));
				toolbar.removeFromLeft(12);
				m_gainLabel.setBounds(toolbar.removeFromLeft(88));
				m_masterGain.setBounds(toolbar.reduced(2, 2));

				bounds.removeFromTop(8);
				m_effectBounds = bounds.removeFromTop(132);
				auto effects = m_effectBounds.reduced(10, 8);
				const int effectWidth = effects.getWidth() / static_cast<int>(m_effects.size());
				for(size_t i = 0; i < m_effects.size(); ++i)
				{
					auto column = effects.removeFromLeft(effectWidth).reduced(5, 0);
					m_effectLabels[i].setBounds(column.removeFromTop(18));
					m_effects[i].setBounds(column);
				}

				bounds.removeFromTop(8);
				m_eqBounds = bounds;
				auto equalizer = m_eqBounds.reduced(10, 8);
				auto heading = equalizer.removeFromTop(22);
				m_eqHeading.setBounds(heading.removeFromLeft(190));
				m_resetEq.setBounds(heading.removeFromRight(88).reduced(1, 1));

				equalizer.removeFromTop(3);
				if(m_eqCount == 0)
				{
					m_eqHint.setBounds(equalizer);
				}
				else
				{
					m_eqHint.setBounds(juce::Rectangle<int>());
					const int bandWidth = std::max(1, equalizer.getWidth() / static_cast<int>(m_eqCount));
					for(size_t i = 0; i < m_eqCount; ++i)
					{
						auto column = equalizer.removeFromLeft(bandWidth).reduced(1, 0);
						m_eqLabels[i].setBounds(column.removeFromBottom(16));
						m_eqSliders[i].setBounds(column);
					}
				}

				m_footer.setBounds(getLocalBounds().reduced(18, 0).removeFromBottom(12));
			}

		private:
			void timerCallback() override
			{
				refreshEqControls();
			}

			void notifyStateChanged()
			{
				if(m_stateChanged)
					m_stateChanged();
			}

			void refreshEqControls()
			{
				const auto availableBands = std::min(m_enhancer.getEqBandCount(), m_eqSliders.size());
				if(availableBands <= m_eqCount)
					return;

				for(size_t i = m_eqCount; i < availableBands; ++i)
				{
					auto& slider = m_eqSliders[i];
					slider.setSliderStyle(juce::Slider::LinearVertical);
					slider.setRange(-12.0, 12.0, 0.1);
					slider.setValue(m_enhancer.getEqBandGain(i), juce::dontSendNotification);
					slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
					slider.setColour(juce::Slider::trackColourId, juce::Colour(kAccent));
					slider.setColour(juce::Slider::thumbColourId, juce::Colour(kText));
					slider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff263441));
					slider.setTooltip(formatFrequency(m_enhancer.getEqBandFrequency(i)));
					slider.onValueChange = [this, i]
					{
						m_enhancer.setEqBandGain(i, static_cast<float>(m_eqSliders[i].getValue()));
						notifyStateChanged();
					};
					addAndMakeVisible(slider);

					auto& label = m_eqLabels[i];
					label.setText(formatBandLabel(m_enhancer.getEqBandFrequency(i)), juce::dontSendNotification);
					label.setJustificationType(juce::Justification::centred);
					label.setColour(juce::Label::textColourId, juce::Colour(kMuted));
					label.setFont(juce::Font(8.5f));
					label.setTooltip(formatFrequency(m_enhancer.getEqBandFrequency(i)));
					addAndMakeVisible(label);
				}

				m_eqCount = availableBands;
				resized();
				repaint();
			}

			static void configureSlider(juce::Slider& _slider, const double _minimum,
				const double _maximum, const double _value, const juce::String& _suffix)
			{
				_slider.setRange(_minimum, _maximum, 0.1);
				_slider.setValue(_value, juce::dontSendNotification);
				_slider.setTextValueSuffix(_suffix);
				_slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(kAccent));
				_slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff354652));
				_slider.setColour(juce::Slider::trackColourId, juce::Colour(kAccent));
				_slider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff263441));
				_slider.setColour(juce::Slider::thumbColourId, juce::Colour(kText));
				_slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(kText));
				_slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff202d38));
				_slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff354652));
			}

			static void styleToggle(juce::TextButton& _button)
			{
				_button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff263441));
				_button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff246b63));
				_button.setColour(juce::TextButton::textColourOffId, juce::Colour(kMuted));
				_button.setColour(juce::TextButton::textColourOnId, juce::Colour(kText));
			}

			pluginLib::AudioEnhancer& m_enhancer;
			std::function<void()> m_stateChanged;
			juce::Label m_title;
			juce::Label m_subtitle;
			juce::TextButton m_power;
			juce::TextButton m_eqEnabled;
			juce::Label m_gainLabel;
			juce::Slider m_masterGain;
			std::array<juce::Slider, pluginLib::AudioEnhancer::kEffectCount> m_effects;
			std::array<juce::Label, pluginLib::AudioEnhancer::kEffectCount> m_effectLabels;
			std::array<juce::Slider, pluginLib::AudioEnhancer::kEqBandCount> m_eqSliders;
			std::array<juce::Label, pluginLib::AudioEnhancer::kEqBandCount> m_eqLabels;
			size_t m_eqCount = 0;
			juce::Label m_eqHeading;
			juce::Label m_eqHint;
			juce::TextButton m_resetEq;
			juce::Label m_footer;
			juce::Rectangle<int> m_toolbarBounds, m_effectBounds, m_eqBounds;
		};
	}

	Emu88AudioEnhancerWindow::Emu88AudioEnhancerWindow(
		pluginLib::AudioEnhancer& enhancer, std::function<void()> stateChanged)
		: juce::DocumentWindow("FxSound Output Enhancer", juce::Colour(kBackground),
			juce::DocumentWindow::allButtons, true)
	{
		setUsingNativeTitleBar(true);
		setResizable(true, true);
		setResizeLimits(820, 490, 1080, 640);
		setContentOwned(new EnhancerContent(enhancer, std::move(stateChanged)), true);
		centreWithSize(880, 530);
		setVisible(true);
		toFront(true);
	}

	Emu88AudioEnhancerWindow::~Emu88AudioEnhancerWindow() = default;

	void Emu88AudioEnhancerWindow::closeButtonPressed()
	{
		setVisible(false);
	}
}
