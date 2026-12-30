#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace pluginLib
{
	class AudioEnhancer;
}

namespace jucePluginEditorLib
{
	class AudioEnhancerWindow : public juce::DocumentWindow
	{
	public:
		explicit AudioEnhancerWindow(pluginLib::AudioEnhancer& enhancer, std::function<void()> stateChanged = {});
		~AudioEnhancerWindow() override;

		void closeButtonPressed() override;

	private:
		JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEnhancerWindow)
	};
}
