// Copyright (C) 2025 Robert Amstadt
// SPDX-License-Identifier: GPL-3.0-only

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <complex.h>
#include <stdbool.h>

// Include the LV2 header directly to get the needed symbols
#include "lv2/core/lv2.h"

// Define M_PI if not already defined
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// We need to declare the entry point from our filter plugin
extern const LV2_Descriptor* lv2_descriptor(uint32_t index);

#define SAMPLE_RATE 48000
#define BUFFER_SIZE 4096
#define NUM_TEST_FREQUENCIES 8
#define TEST_DURATION_SEC 1.0

// Test frequencies spanning from low to high
const float test_frequencies[NUM_TEST_FREQUENCIES] = {
    20.0f,     // Very low
    100.0f,    // Low
    500.0f,    // Mid-low
    1000.0f,   // Around common cutoff
    2000.0f,   // Just above common cutoff
    5000.0f,   // Higher
    10000.0f,  // High
    15000.0f   // Near Nyquist
};

// Expected relative amplitudes for a 2-pole filter with 1kHz cutoff
// This represents approximate expected attenuation at each test frequency
const float expected_amplitude_ratio[NUM_TEST_FREQUENCIES] = {
    0.9999f,   // 20Hz: Near full amplitude
    0.995f,    // 100Hz: Near full amplitude 
    0.9f,      // 500Hz: Slight attenuation
    0.707f,    // 1000Hz: -3dB point (cutoff)
    0.25f,     // 2000Hz: Significant attenuation (1 octave above: -12dB)
    0.04f,     // 5000Hz: Strong attenuation
    0.01f,     // 10000Hz: Severe attenuation
    0.004f     // 15000Hz: Near complete attenuation
};

// Test tolerance (amplitude ratio within +/- this value)
#define TOLERANCE 0.15f

// Function to generate a sine wave
void generate_sine_wave(float* buffer, int num_samples, float frequency, float sample_rate) {
    for (int i = 0; i < num_samples; i++) {
        buffer[i] = sinf(2.0f * M_PI * frequency * i / sample_rate);
    }
}

// Function to measure RMS amplitude of a signal
float measure_rms(float* buffer, int num_samples) {
    float sum = 0.0f;
    
    // Skip the first quarter of samples to avoid transients
    int start = num_samples / 4;
    
    for (int i = start; i < num_samples; i++) {
        sum += buffer[i] * buffer[i];
    }
    
    return sqrtf(sum / (num_samples - start));
}

int main() {
    printf("Testing LPF LV2 Plugin\n");
    printf("-----------------------\n");
    
    // Get the LV2 plugin descriptor
    const LV2_Descriptor* descriptor = lv2_descriptor(0);
    if (!descriptor) {
        fprintf(stderr, "Failed to get LV2 descriptor\n");
        return 1;
    }
    
    // Initialize the plugin instance
    LV2_Handle instance = descriptor->instantiate(descriptor, SAMPLE_RATE, 
                                                 NULL, NULL);
    if (!instance) {
        fprintf(stderr, "Failed to instantiate plugin\n");
        return 1;
    }
    
    // Set up test buffers
    float* input_buffer = (float*)calloc(BUFFER_SIZE, sizeof(float));
    float* output_buffer = (float*)calloc(BUFFER_SIZE, sizeof(float));
    float cutoff_freq = 1000.0f; // Set cutoff to 1kHz for testing
    
    // Connect plugin ports
    descriptor->connect_port(instance, 0, input_buffer);    // Input
    descriptor->connect_port(instance, 1, output_buffer);   // Output
    descriptor->connect_port(instance, 2, &cutoff_freq);    // Cutoff
    
    // Activate plugin
    descriptor->activate(instance);
    
    printf("Testing filter response with cutoff frequency: %.1f Hz\n", cutoff_freq);
    printf("Frequency\tExpected\tMeasured\tResult\n");
    
    bool all_tests_passed = true;
    
    // Test each frequency
    for (int i = 0; i < NUM_TEST_FREQUENCIES; i++) {
        float test_freq = test_frequencies[i];
        float expected_ratio = expected_amplitude_ratio[i];
        
        // Generate input sine wave
        generate_sine_wave(input_buffer, BUFFER_SIZE, test_freq, SAMPLE_RATE);
        
        // Measure input RMS (should be close to 0.707 for a sine wave)
        float input_rms = measure_rms(input_buffer, BUFFER_SIZE);
        
        // Reset output buffer
        memset(output_buffer, 0, BUFFER_SIZE * sizeof(float));
        
        // Process through filter
        descriptor->run(instance, BUFFER_SIZE);
        
        // Measure output RMS
        float output_rms = measure_rms(output_buffer, BUFFER_SIZE);
        
        // Calculate attenuation ratio
        float measured_ratio = output_rms / input_rms;
        
        // Check if result is within tolerance
        bool test_passed = fabsf(measured_ratio - expected_ratio) <= TOLERANCE;
        all_tests_passed &= test_passed;
        
        printf("%7.1f Hz\t%.4f\t\t%.4f\t\t%s\n", 
               test_freq, expected_ratio, measured_ratio,
               test_passed ? "PASS" : "FAIL");
    }
    
    // Final result
    printf("-----------------------\n");
    printf("Overall test result: %s\n", all_tests_passed ? "PASSED" : "FAILED");
    
    // Clean up
    descriptor->deactivate(instance);
    descriptor->cleanup(instance);
    free(input_buffer);
    free(output_buffer);
    
    return all_tests_passed ? 0 : 1;
}
