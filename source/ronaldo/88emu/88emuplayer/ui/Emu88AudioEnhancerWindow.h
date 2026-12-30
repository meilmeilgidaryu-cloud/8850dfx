#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace pluginLib
{
	class AudioEnhancer;
}

namespace emu88Player
{
	class Emu88AudioEnhancerWindow final : public juce::DocumentWindow
	{
	public:
		explicit Emu88AudioEnhancerWindow(pluginLib::AudioEnhancer& enhancer, std::function<void()> stateChanged = {});
		~Emu88AudioEnhancerWindow() override;

		void closeButtonPressed() override;

	private:
		JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Emu88AudioEnhancerWindow)
	};
}
