// ============================================================================
// MORFEY v3 - FFTW3 Integration Test (Step 05a)
// ============================================================================
// Purpose: Verify FFTW3 library works correctly
// Status: Standalone test - no changes to main plugin
// ============================================================================

#include <iostream>
#include <cmath>
#include <vector>
#include <fftw3.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Helper function for phase wrapping
float princarg(float phase) {
    while (phase > M_PI) phase -= 2.0f * M_PI;
    while (phase < -M_PI) phase += 2.0f * M_PI;
    return phase;
}

int main() {
    std::cout << "=== MORFEY v3 - FFTW3 Integration Test ===\n\n";
    
    const int N = 128;
    int errors = 0;
    
    // Allocate input/output arrays
    fftwf_complex* in = fftwf_alloc_complex(N);
    fftwf_complex* out = fftwf_alloc_complex(N);
    
    if (!in || !out) {
        std::cerr << "❌ Failed to allocate FFTW arrays\n";
        return 1;
    }
    
    // Create FFT plan
    fftwf_plan plan = fftwf_plan_dft_1d(N, in, out, FFTW_FORWARD, FFTW_ESTIMATE);
    
    if (!plan) {
        std::cerr << "❌ Failed to create FFTW plan\n";
        fftwf_free(in);
        fftwf_free(out);
        return 1;
    }
    
    // ========================================================================
    // Test 1: DC component (constant signal)
    // ========================================================================
    std::cout << "Test 1: DC Component (Constant Signal)\n";
    std::cout << "---------------------------------------\n";
    
    for (int i = 0; i < N; i++) {
        in[i][0] = 1.0f;  // real
        in[i][1] = 0.0f;  // imaginary
    }
    
    fftwf_execute(plan);
    
    // DC should be at bin 0 with magnitude = N
    float dc_magnitude = std::sqrt(out[0][0] * out[0][0] + out[0][1] * out[0][1]);
    std::cout << "  Expected DC magnitude: " << N << "\n";
    std::cout << "  Actual DC magnitude:   " << dc_magnitude << "\n";
    
    if (dc_magnitude > N * 0.9f && dc_magnitude < N * 1.1f) {
        std::cout << "  ✅ DC test PASSED (within 10% tolerance)\n";
    } else {
        std::cout << "  ❌ DC test FAILED\n";
        errors++;
    }
    
    // Check that other bins have near-zero energy
    float other_bins_energy = 0.0f;
    for (int i = 1; i < N; i++) {
        float mag = std::sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1]);
        other_bins_energy += mag;
    }
    std::cout << "  Other bins total energy: " << other_bins_energy << " (should be ~0)\n";
    
    if (other_bins_energy < 0.1f) {
        std::cout << "  ✅ Frequency isolation PASSED\n";
    } else {
        std::cout << "  ❌ Frequency isolation FAILED\n";
        errors++;
    }
    
    // ========================================================================
    // Test 2: Sine wave at 440Hz
    // ========================================================================
    std::cout << "\nTest 2: 440Hz Sine Wave\n";
    std::cout << "------------------------\n";
    
    const float sampleRate = 44100.0f;
    const float frequency = 440.0f;
    
    // Calculate expected bin using DSP Book formula: bin = freq * fft_size / sample_rate
    const float expectedBinFloat = frequency * N / sampleRate;
    const int expectedBin = static_cast<int>(expectedBinFloat + 0.5f);
    
    std::cout << "  Sample rate: " << sampleRate << " Hz\n";
    std::cout << "  FFT size: " << N << "\n";
    std::cout << "  Test frequency: " << frequency << " Hz\n";
    std::cout << "  Expected bin (calculated): " << expectedBinFloat << " → " << expectedBin << "\n";
    
    // Generate 440Hz sine wave
    for (int i = 0; i < N; i++) {
        float t = i / sampleRate;
        in[i][0] = std::sin(2.0f * M_PI * frequency * t);
        in[i][1] = 0.0f;
    }
    
    fftwf_execute(plan);
    
    // Find peak bin
    int peakBin = 0;
    float peakMagnitude = 0.0f;
    for (int i = 0; i < N/2; i++) {
        float mag = std::sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1]);
        if (mag > peakMagnitude) {
            peakMagnitude = mag;
            peakBin = i;
        }
    }
    
    std::cout << "  Peak found at bin: " << peakBin << "\n";
    std::cout << "  Peak magnitude: " << peakMagnitude << "\n";
    
    // Allow ±2 bins tolerance due to spectral leakage
    if (std::abs(peakBin - expectedBin) <= 2) {
        std::cout << "  ✅ Sine wave test PASSED (within ±2 bins)\n";
    } else {
        std::cout << "  ❌ Sine wave test FAILED (peak bin too far from expected)\n";
        errors++;
    }
    
    // ========================================================================
    // Test 3: Verify frequency resolution
    // ========================================================================
    std::cout << "\nTest 3: Frequency Resolution\n";
    std::cout << "----------------------------\n";
    
    // Frequency resolution = sample_rate / fft_size (DSP Book)
    float freq_resolution = sampleRate / N;
    std::cout << "  Frequency resolution: " << freq_resolution << " Hz/bin\n";
    
    if (freq_resolution > 300.0f && freq_resolution < 400.0f) {
        std::cout << "  ✅ Frequency resolution is reasonable for FFT size " << N << "\n";
    } else {
        std::cout << "  ⚠️  Unusual frequency resolution\n";
    }
    
    // ========================================================================
    // Test 4: Memory alignment (FFTW requirement)
    // ========================================================================
    std::cout << "\nTest 4: Memory Alignment\n";
    std::cout << "------------------------\n";
    
    // FFTW requires 16-byte alignment for SIMD optimization
    bool aligned_in = (reinterpret_cast<uintptr_t>(in) % 16 == 0);
    bool aligned_out = (reinterpret_cast<uintptr_t>(out) % 16 == 0);
    
    std::cout << "  Input array alignment: " << (aligned_in ? "✅ 16-byte aligned" : "⚠️  not aligned") << "\n";
    std::cout << "  Output array alignment: " << (aligned_out ? "✅ 16-byte aligned" : "⚠️  not aligned") << "\n";
    
    if (!aligned_in || !aligned_out) {
        std::cout << "  ⚠️  Arrays not aligned - SIMD optimizations may not work\n";
    }
    
    // ========================================================================
    // Cleanup
    // ========================================================================
    fftwf_destroy_plan(plan);
    fftwf_free(in);
    fftwf_free(out);
    
    // ========================================================================
    // Final results
    // ========================================================================
    std::cout << "\n========================================\n";
    if (errors == 0) {
        std::cout << "✅ All FFTW3 tests PASSED!\n";
        std::cout << "========================================\n";
        std::cout << "\nFFTW3 library is working correctly.\n";
        std::cout << "Ready to proceed with FFTAnalyzer class (step 05b).\n";
        return 0;
    } else {
        std::cout << "❌ " << errors << " test(s) FAILED!\n";
        std::cout << "========================================\n";
        std::cout << "\nPlease check FFTW3 installation.\n";
        return 1;
    }
}
