/**
 * Simple FFT Analyzer Test
 * Tests FFTAnalyzer with a 440Hz sine wave
 */

#include "morfey/analysis/fft_analyzer.h"
#include <iostream>
#include <cmath>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main() {
    std::cout << "=== FFTAnalyzer Test ===" << std::endl;
    std::cout << std::endl;

    // Test parameters
    const int fftSize = 2048;
    const float sampleRate = 44100.0f;
    const float testFrequency = 440.0f;  // A4 note

    std::cout << "Configuration:" << std::endl;
    std::cout << "  FFT Size: " << fftSize << std::endl;
    std::cout << "  Sample Rate: " << sampleRate << " Hz" << std::endl;
    std::cout << "  Test Frequency: " << testFrequency << " Hz" << std::endl;
    std::cout << "  Frequency Resolution: " << (sampleRate / fftSize) << " Hz/bin" << std::endl;
    std::cout << std::endl;

    // Create analyzer
    morfey::analysis::FFTAnalyzer analyzer(fftSize, sampleRate);
    analyzer.setSmoothing(0.0f);  // Disable smoothing for accurate test
    analyzer.setDbRange(-90.0f, 0.0f);

    std::cout << "Expected peak bin: " << (testFrequency * fftSize / sampleRate) << std::endl;
    std::cout << std::endl;

    // Generate 440Hz sine wave
    std::vector<float> samples(fftSize);
    for (int n = 0; n < fftSize; ++n) {
        samples[n] = std::sin(2.0f * static_cast<float>(M_PI) * testFrequency * n / sampleRate);
    }

    std::cout << "Generated " << fftSize << " samples of " << testFrequency << " Hz sine wave" << std::endl;
    std::cout << "Sample[0] = " << samples[0] << std::endl;
    std::cout << "Sample[100] = " << samples[100] << std::endl;
    std::cout << std::endl;

    // Process FFT
    analyzer.process(samples.data(), fftSize);

    // Find peak bin
    const float* magnitudes = analyzer.getMagnitudes();
    int peakBin = 0;
    float peakMagnitude = -1000.0f;

    std::cout << "Processing FFT..." << std::endl;
    std::cout << std::endl;

    for (int k = 1; k < analyzer.getNumBins(); ++k) {  // Skip DC (k=0)
        if (magnitudes[k] > peakMagnitude) {
            peakMagnitude = magnitudes[k];
            peakBin = k;
        }
    }

    // Display results
    std::cout << "=== RESULTS ===" << std::endl;
    std::cout << "Peak Bin: " << peakBin << std::endl;
    std::cout << "Peak Frequency: " << analyzer.getBinFrequency(peakBin) << " Hz" << std::endl;
    std::cout << "Peak Magnitude: " << peakMagnitude << " dB" << std::endl;
    std::cout << std::endl;

    // Show neighboring bins
    std::cout << "Neighboring bins:" << std::endl;
    for (int k = std::max(0, peakBin - 3); k <= std::min(analyzer.getNumBins() - 1, peakBin + 3); ++k) {
        std::cout << "  Bin " << k << " (" << analyzer.getBinFrequency(k) << " Hz): "
                  << magnitudes[k] << " dB";
        if (k == peakBin) {
            std::cout << " <-- PEAK";
        }
        std::cout << std::endl;
    }
    std::cout << std::endl;

    // Validation
    float expectedBin = testFrequency * fftSize / sampleRate;
    float error = std::abs(peakBin - expectedBin);

    std::cout << "=== VALIDATION ===" << std::endl;
    std::cout << "Expected bin (float): " << expectedBin << std::endl;
    std::cout << "Actual bin: " << peakBin << std::endl;
    std::cout << "Error: " << error << " bins" << std::endl;

    if (error < 1.0f && peakMagnitude > -10.0f) {
        std::cout << "✓ TEST PASSED" << std::endl;
        return 0;
    } else {
        std::cout << "✗ TEST FAILED" << std::endl;
        if (error >= 1.0f) {
            std::cout << "  - Peak bin error too large (expected < 1.0 bin)" << std::endl;
        }
        if (peakMagnitude <= -10.0f) {
            std::cout << "  - Peak magnitude too low (expected > -10 dB)" << std::endl;
        }
        return 1;
    }
}
