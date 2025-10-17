#pragma once

#include <vector>
#include <memory>
#include <cstddef>

// Forward declare FFTW types to avoid including fftw3.h in header
typedef struct fftwf_plan_s *fftwf_plan;

namespace morfey {
namespace analysis {

/**
 * @brief FFT Analyzer for real-time audio spectrum visualization
 * 
 * Uses FFTW3 library for fast Fourier transform.
 * Thread-safe: designed to be called from audio thread.
 * 
 * Features:
 * - Real-to-complex FFT (optimized for real audio signals)
 * - Hann window for reducing spectral leakage
 * - Exponential moving average for smooth visualization
 * - Magnitude spectrum in dB scale
 */
class FFTAnalyzer {
public:
    /**
     * @brief Constructor
     * @param fftSize FFT size (must be power of 2, typically 2048)
     * @param sampleRate Audio sample rate (Hz)
     */
    FFTAnalyzer(int fftSize = 2048, float sampleRate = 48000.0f);
    ~FFTAnalyzer();

    // Non-copyable (FFTW plans can't be copied)
    FFTAnalyzer(const FFTAnalyzer&) = delete;
    FFTAnalyzer& operator=(const FFTAnalyzer&) = delete;

    /**
     * @brief Process audio samples and compute FFT
     * @param samples Input audio samples (mono)
     * @param numSamples Number of samples (should equal fftSize)
     */
    void process(const float* samples, int numSamples);

    /**
     * @brief Get magnitude spectrum in dB
     * @return Pointer to magnitude array [0..fftSize/2]
     *         Values in range [minDb, maxDb]
     */
    const float* getMagnitudes() const { return magnitudes_.data(); }

    /**
     * @brief Get number of frequency bins (fftSize/2 + 1)
     */
    int getNumBins() const { return numBins_; }

    /**
     * @brief Get frequency for a given bin
     * @param bin Bin index [0..numBins-1]
     * @return Frequency in Hz
     */
    float getBinFrequency(int bin) const {
        return (bin * sampleRate_) / fftSize_;
    }

    /**
     * @brief Set smoothing factor for exponential moving average
     * @param smoothing Smoothing coefficient [0..1]
     *                  0 = no smoothing (instant)
     *                  0.9 = heavy smoothing (slow response)
     */
    void setSmoothing(float smoothing) { smoothing_ = smoothing; }

    /**
     * @brief Set dB range for magnitude scaling
     * @param minDb Minimum dB value (noise floor, e.g., -90)
     * @param maxDb Maximum dB value (peak level, e.g., 0)
     */
    void setDbRange(float minDb, float maxDb) {
        minDb_ = minDb;
        maxDb_ = maxDb;
    }

private:
    /**
     * @brief Generate Hann window coefficients
     */
    void generateHannWindow();

    /**
     * @brief Convert linear magnitude to dB scale
     * @param magnitude Linear magnitude value
     * @return Magnitude in dB, clamped to [minDb, maxDb]
     */
    float magnitudeToDb(float magnitude) const;

    int fftSize_;
    int numBins_;  // fftSize/2 + 1
    float sampleRate_;

    // FFTW3 components
    fftwf_plan plan_;
    float* fftInput_;   // Real input (fftSize)
    float* fftOutput_;  // Complex output (2 * numBins) - interleaved real/imag

    // Window and processing
    std::vector<float> window_;       // Hann window coefficients
    std::vector<float> magnitudes_;   // Output magnitude spectrum (dB)
    std::vector<float> smoothed_;     // Smoothed magnitudes (EMA)

    // Parameters
    float smoothing_ = 0.7f;  // EMA smoothing coefficient
    float minDb_ = -90.0f;    // Noise floor
    float maxDb_ = 0.0f;      // Peak level
};

} // namespace analysis
} // namespace morfey
