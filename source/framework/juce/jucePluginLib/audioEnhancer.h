#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace juce
{
	template<typename FloatType> class AudioBuffer;
}

namespace pluginLib
{
	class AudioEnhancer
	{
	public:
		static constexpr size_t kEffectCount = 5;
		static constexpr size_t kEqBandCount = 31;

		enum class Effect : uint8_t
		{
			Fidelity = 0,
			Ambience,
			Surround,
			DynamicBoost,
			Bass
		};

		struct State
		{
			bool enabled = false;
			bool eqEnabled = true;
			float masterGainDb = 0.0f;
			std::array<float, kEffectCount> effects{};
			std::array<float, kEqBandCount> eqBands{};
		};

		AudioEnhancer();
		~AudioEnhancer();

		AudioEnhancer(const AudioEnhancer&) = delete;
		AudioEnhancer& operator=(const AudioEnhancer&) = delete;

		static bool isSupported() noexcept;
		void prepare(double sampleRate, int maximumExpectedSamplesPerBlock);
		void process(juce::AudioBuffer<float>& buffer, int outputChannels, int numSamples) noexcept;

		void setEnabled(bool enabled) noexcept { m_enabled.store(enabled, std::memory_order_relaxed); }
		bool isEnabled() const noexcept { return m_enabled.load(std::memory_order_relaxed); }

		void setEqEnabled(bool enabled) noexcept { m_eqEnabled.store(enabled, std::memory_order_relaxed); }
		bool isEqEnabled() const noexcept { return m_eqEnabled.load(std::memory_order_relaxed); }

		void setMasterGainDb(float gainDb) noexcept;
		float getMasterGainDb() const noexcept { return m_masterGainDb.load(std::memory_order_relaxed); }

		void setEffectValue(Effect effect, float value) noexcept;
		float getEffectValue(Effect effect) const noexcept;

		void setEqBandGain(size_t band, float gainDb) noexcept;
		float getEqBandGain(size_t band) const noexcept;
		float getEqBandFrequency(size_t band) const noexcept;
		size_t getEqBandCount() const noexcept;

		State getState() const noexcept;
		void setState(const State& state) noexcept;

		bool isReady() const noexcept { return m_ready.load(std::memory_order_acquire); }

	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;

		std::atomic<bool> m_enabled{false};
		std::atomic<bool> m_eqEnabled{true};
		std::atomic<float> m_masterGainDb{0.0f};
		std::array<std::atomic<float>, kEffectCount> m_effects{};
		std::array<std::atomic<float>, kEqBandCount> m_eqBands{};
		std::atomic<bool> m_ready{false};
		std::atomic<size_t> m_bandCount{0};
	};
}
