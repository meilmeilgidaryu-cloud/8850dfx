#include "audioEnhancer.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include <juce_audio_basics/juce_audio_basics.h>

#if JUCE_WINDOWS
#include "DfxDsp.h"
#endif

namespace pluginLib
{
	struct AudioEnhancer::Impl
	{
#if JUCE_WINDOWS
		std::unique_ptr<DfxDsp> dsp;
		std::vector<float> interleavedInput;
		std::vector<float> interleavedOutput;
		std::array<std::atomic<float>, kEqBandCount> frequencies{};
		size_t bandCount = 0;

		bool appliedValid = false;
		bool appliedEnabled = false;
		bool appliedEqEnabled = true;
		float appliedMasterGain = 0.0f;
		std::array<float, kEffectCount> appliedEffects{};
		std::array<float, kEqBandCount> appliedBands{};
#endif
	};

	AudioEnhancer::AudioEnhancer()
		: m_impl(std::make_unique<Impl>())
	{
		for (auto& value : m_effects)
			value.store(0.0f, std::memory_order_relaxed);
		for (auto& value : m_eqBands)
			value.store(0.0f, std::memory_order_relaxed);
	}

	AudioEnhancer::~AudioEnhancer() = default;

	bool AudioEnhancer::isSupported() noexcept
	{
#if JUCE_WINDOWS
		return true;
#else
		return false;
#endif
	}

	void AudioEnhancer::prepare(const double sampleRate, const int maximumExpectedSamplesPerBlock)
	{
		m_ready.store(false, std::memory_order_release);
		m_bandCount.store(0, std::memory_order_release);

#if JUCE_WINDOWS
		if (sampleRate <= 0.0 || maximumExpectedSamplesPerBlock <= 0)
			return;

		if (!m_impl->dsp)
			m_impl->dsp = std::make_unique<DfxDsp>();

		if (!m_impl->dsp || !m_impl->dsp->isInitialized())
			return;

		m_impl->interleavedInput.resize(static_cast<size_t>(maximumExpectedSamplesPerBlock) * 2);
		m_impl->interleavedOutput.resize(static_cast<size_t>(maximumExpectedSamplesPerBlock) * 2);
		if (m_impl->dsp->setSignalFormat(32, 2, static_cast<int>(std::lround(sampleRate)), 32) != 0)
			return;

		m_impl->bandCount = std::min(static_cast<size_t>(std::max(0, m_impl->dsp->getNumEqBands())), kEqBandCount);
		for (size_t band = 0; band < m_impl->bandCount; ++band)
		{
			float frequency = 0.0f;
			if (!m_impl->dsp->getDefaultEqBandFrequency(static_cast<int>(band), &frequency) || frequency <= 0.0f)
				frequency = 31.5f * std::pow(2.0f, static_cast<float>(band));
			m_impl->frequencies[band].store(frequency, std::memory_order_relaxed);
		}

		m_impl->appliedValid = false;
		m_bandCount.store(m_impl->bandCount, std::memory_order_release);
		m_ready.store(true, std::memory_order_release);
#else
		(void)sampleRate;
		(void)maximumExpectedSamplesPerBlock;
#endif
	}

	void AudioEnhancer::process(juce::AudioBuffer<float>& buffer, const int outputChannels, const int numSamples) noexcept
	{
#if JUCE_WINDOWS
		if (!m_ready.load(std::memory_order_acquire) || !m_enabled.load(std::memory_order_relaxed))
			return;

		if (!m_impl->dsp || outputChannels < 2 || buffer.getNumChannels() < 2 ||
			numSamples <= 0 || static_cast<size_t>(numSamples) * 2 > m_impl->interleavedInput.size())
			return;

		const bool enabled = m_enabled.load(std::memory_order_relaxed);
		const bool eqEnabled = m_eqEnabled.load(std::memory_order_relaxed);
		const float masterGain = m_masterGainDb.load(std::memory_order_relaxed);
		std::array<float, kEffectCount> effects{};
		std::array<float, kEqBandCount> bands{};

		for (size_t i = 0; i < kEffectCount; ++i)
			effects[i] = m_effects[i].load(std::memory_order_relaxed);
		for (size_t i = 0; i < m_impl->bandCount; ++i)
			bands[i] = m_eqBands[i].load(std::memory_order_relaxed);

		if (!m_impl->appliedValid || enabled != m_impl->appliedEnabled)
			m_impl->dsp->powerOn(enabled);
		if (!m_impl->appliedValid || eqEnabled != m_impl->appliedEqEnabled)
			m_impl->dsp->eqOn(eqEnabled);
		if (!m_impl->appliedValid || masterGain != m_impl->appliedMasterGain)
			m_impl->dsp->setMasterGain(masterGain);

		for (size_t i = 0; i < kEffectCount; ++i)
		{
			if (!m_impl->appliedValid || effects[i] != m_impl->appliedEffects[i])
				m_impl->dsp->setEffectValue(static_cast<DfxDsp::Effect>(i), effects[i]);
		}

		for (size_t i = 0; i < m_impl->bandCount; ++i)
		{
			if (!m_impl->appliedValid || bands[i] != m_impl->appliedBands[i])
				m_impl->dsp->setEqBandBoostCut(static_cast<int>(i), bands[i]);
		}

		m_impl->appliedEnabled = enabled;
		m_impl->appliedEqEnabled = eqEnabled;
		m_impl->appliedMasterGain = masterGain;
		m_impl->appliedEffects = effects;
		m_impl->appliedBands = bands;
		m_impl->appliedValid = true;

		if (!enabled)
			return;

		auto* left = buffer.getReadPointer(0);
		auto* right = buffer.getReadPointer(1);
		for (int sample = 0; sample < numSamples; ++sample)
		{
			m_impl->interleavedInput[static_cast<size_t>(sample) * 2] = left[sample];
			m_impl->interleavedInput[static_cast<size_t>(sample) * 2 + 1] = right[sample];
		}

		// The FxSound API predates float* interfaces but documents 32-bit float stream format.
		// With setSignalFormat(32, 2, ...), it reads/writes this interleaved memory as float samples.
		if (m_impl->dsp->processAudio(reinterpret_cast<short int*>(m_impl->interleavedInput.data()),
			reinterpret_cast<short int*>(m_impl->interleavedOutput.data()), numSamples, 0) != 0)
			return;

		auto* outLeft = buffer.getWritePointer(0);
		auto* outRight = buffer.getWritePointer(1);
		for (int sample = 0; sample < numSamples; ++sample)
		{
			outLeft[sample] = m_impl->interleavedOutput[static_cast<size_t>(sample) * 2];
			outRight[sample] = m_impl->interleavedOutput[static_cast<size_t>(sample) * 2 + 1];
		}
#else
		(void)buffer;
		(void)outputChannels;
		(void)numSamples;
#endif
	}

	void AudioEnhancer::setMasterGainDb(const float gainDb) noexcept
	{
		m_masterGainDb.store(std::clamp(gainDb, -12.0f, 12.0f), std::memory_order_relaxed);
	}

	void AudioEnhancer::setEffectValue(const Effect effect, const float value) noexcept
	{
		const auto index = static_cast<size_t>(effect);
		if (index >= kEffectCount)
			return;
		m_effects[index].store(std::clamp(value, 0.0f, 10.0f), std::memory_order_relaxed);
	}

	float AudioEnhancer::getEffectValue(const Effect effect) const noexcept
	{
		const auto index = static_cast<size_t>(effect);
		return index < kEffectCount ? m_effects[index].load(std::memory_order_relaxed) : 0.0f;
	}

	void AudioEnhancer::setEqBandGain(const size_t band, const float gainDb) noexcept
	{
		if (band < kEqBandCount)
			m_eqBands[band].store(std::clamp(gainDb, -12.0f, 12.0f), std::memory_order_relaxed);
	}

	float AudioEnhancer::getEqBandGain(const size_t band) const noexcept
	{
		return band < kEqBandCount ? m_eqBands[band].load(std::memory_order_relaxed) : 0.0f;
	}

	float AudioEnhancer::getEqBandFrequency(const size_t band) const noexcept
	{
#if JUCE_WINDOWS
		const auto count = m_bandCount.load(std::memory_order_acquire);
		return band < count ? m_impl->frequencies[band].load(std::memory_order_relaxed) : 0.0f;
#else
		(void)band;
		return 0.0f;
#endif
	}

	size_t AudioEnhancer::getEqBandCount() const noexcept
	{
#if JUCE_WINDOWS
		return m_bandCount.load(std::memory_order_acquire);
#else
		return 0;
#endif
	}

	AudioEnhancer::State AudioEnhancer::getState() const noexcept
	{
		State state;
		state.enabled = isEnabled();
		state.eqEnabled = isEqEnabled();
		state.masterGainDb = getMasterGainDb();
		for (size_t i = 0; i < kEffectCount; ++i)
			state.effects[i] = m_effects[i].load(std::memory_order_relaxed);
		for (size_t i = 0; i < kEqBandCount; ++i)
			state.eqBands[i] = m_eqBands[i].load(std::memory_order_relaxed);
		return state;
	}

	void AudioEnhancer::setState(const State& state) noexcept
	{
		setEnabled(state.enabled);
		setEqEnabled(state.eqEnabled);
		setMasterGainDb(state.masterGainDb);
		for (size_t i = 0; i < kEffectCount; ++i)
			setEffectValue(static_cast<Effect>(i), state.effects[i]);
		for (size_t i = 0; i < kEqBandCount; ++i)
			setEqBandGain(i, state.eqBands[i]);
	}
}
