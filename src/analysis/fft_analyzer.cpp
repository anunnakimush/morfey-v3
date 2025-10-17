#include "morfey/analysis/fft_analyzer.h"
#include "morfey/utils/logger.h"
#include <fftw3.h>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace morfey {
namespace analysis {

FFTAnalyzer::FFTAnalyzer(int fftSize, float sampleRate)
    : fftSize_(fftSize)
    , numBins_(fftSize / 2 + 1)
    , sampleRate_(sampleRate)
    , plan_(nullptr)
    , fftInput_(nullptr)
    , fftOutput_(nullptr)
{
    MORFEY_LOG_INFO("FFTAnalyzer() - Initializing: fftSize={}, sampleRate={}", fftSize_, sampleRate_);

    // Allocate FFTW buffers (aligned for SIMD)
    fftInput_ = fftwf_alloc_real(fftSize_);
    fftOutput_ = fftwf_alloc_real(2 * numBins_); // Complex output (real, imag pairs)

    if (!fftInput_ || !fftOutput_) {
        MORFEY_LOG_ERROR("FFTAnalyzer() - Failed to allocate FFTW buffers");
        return;
    }

    // Create FFTW plan (Real-to-Complex transform)
    // FFTW_MEASURE finds optimal algorithm but takes time at init
    // FFTW_ESTIMATE is faster at init but less optimized
    plan_ = fftwf_plan_dft_r2c_1d(
        fftSize_,
        fftInput_,
        reinterpret_cast<fftwf_complex*>(fftOutput_),
        FFTW_ESTIMATE  // Use ESTIMATE for real-time plugins
    );

    if (!plan_) {
        MORFEY_LOG_ERROR("FFTAnalyzer() - Failed to create FFTW plan");
        return;
    }

    // Allocate processing buffers
    window_.resize(fftSize_);
    magnitudes_.resize(numBins_, minDb_);
    smoothed_.resize(numBins_, minDb_);

    // Generate Hann window
    generateHannWindow();

    MORFEY_LOG_INFO("FFTAnalyzer() - Initialization complete: {} bins, freq resolution = {:.2f} Hz",
                   numBins_, sampleRate_ / fftSize_);
}

FFTAnalyzer::~FFTAnalyzer() {
    if (plan_) {
        fftwf_destroy_plan(plan_);
    }
    if (fftInput_) {
        fftwf_free(fftInput_);
    }
    if (fftOutput_) {
        fftwf_free(fftOutput_);
    }

    MORFEY_LOG_INFO("FFTAnalyzer() - Destroyed");
}

void FFTAnalyzer::generateHannWindow() {
    // Hann window: w[n] = 0.5 * (1 - cos(2πn / (N-1)))
    for (int n = 0; n < fftSize_; ++n) {
        window_[n] = 0.5f * (1.0f - std::cos(2.0f * M_PI * n / (fftSize_ - 1)));
    }
}

void FFTAnalyzer::process(const float* samples, int numSamples) {
    if (!plan_ || !samples) {
        return;
    }

    // Use minimum of provided samples and FFT size
    int samplesToProcess = std::min(numSamples, fftSize_);

    // Apply Hann window to input samples
    for (int i = 0; i < samplesToProcess; ++i) {
        fftInput_[i] = samples[i] * window_[i];
    }

    // Zero-pad if necessary
    if (samplesToProcess < fftSize_) {
        std::fill(fftInput_ + samplesToProcess, fftInput_ + fftSize_, 0.0f);
    }

    // Execute FFT
    fftwf_execute(plan_);

    // Compute magnitude spectrum and convert to dB
    // FFTW real-to-complex output: fftwf_complex array [numBins]
    // fftwf_complex[k][0] = real, fftwf_complex[k][1] = imaginary
    fftwf_complex* complexOutput = reinterpret_cast<fftwf_complex*>(fftOutput_);
    
    for (int k = 0; k < numBins_; ++k) {
        // Get complex value (DC and Nyquist have imag=0 automatically)
        float real = complexOutput[k][0];
        float imag = complexOutput[k][1];

        // Magnitude
        float magnitude = std::sqrt(real * real + imag * imag);

        // Normalize for single-sided spectrum with Hann window
        // Hann window coherent gain = 0.5
        // DC (k=0) and Nyquist (k=numBins-1) exist only once in spectrum
        // Other bins (k=1..numBins-2) appear twice (positive and negative frequencies)
        if (k == 0 || k == numBins_ - 1) {
            // DC and Nyquist: divide by (N * coherent_gain) = N * 0.5
            magnitude *= 2.0f / fftSize_;
        } else {
            // Regular bins: multiply by 2 for single-sided, divide by (N * coherent_gain)
            // Result: 2 / (N * 0.5) = 4 / N
            magnitude *= 4.0f / fftSize_;
        }

        // Convert to dB
        float magnitudeDb = magnitudeToDb(magnitude);

        // Apply exponential moving average (smoothing)
        smoothed_[k] = smoothing_ * smoothed_[k] + (1.0f - smoothing_) * magnitudeDb;
        magnitudes_[k] = smoothed_[k];
    }
}

float FFTAnalyzer::magnitudeToDb(float magnitude) const {
    // Avoid log(0) - use a small epsilon
    constexpr float epsilon = 1e-10f;
    magnitude = std::max(magnitude, epsilon);

    // Convert to dB: 20 * log10(magnitude)
    float db = 20.0f * std::log10(magnitude);

    // Clamp to [minDb, maxDb] range
    return std::clamp(db, minDb_, maxDb_);
}

} // namespace analysis
} // namespace morfey
