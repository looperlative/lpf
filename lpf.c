// Copyright (C) 2025 Robert Amstadt
// SPDX-License-Identifier: GPL-3.0-only

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "lv2/core/lv2.h"

// Define M_PI if not already defined
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define LPF_URI "http://looperlative.com/plugins/lpf"

// Port indices
typedef enum {
    LPF_INPUT = 0,
    LPF_OUTPUT = 1,
    LPF_CUTOFF = 2
} PortIndex;

// Plugin state
typedef struct {
    // Port buffers
    const float* input;
    float* output;
    const float* cutoff;
    
    // Filter state
    float z1;          // first delay element
    float z2;          // second delay element
    float fs;          // sample rate
    float coef_a1;     // filter coefficient a1
    float coef_a2;     // filter coefficient a2
    float coef_b0;     // filter coefficient b0
    float coef_b1;     // filter coefficient b1
    float coef_b2;     // filter coefficient b2
} LPF;

// Instantiate the plugin
static LV2_Handle
instantiate(const LV2_Descriptor*     descriptor,
            double                    rate,
            const char*               bundle_path,
            const LV2_Feature* const* features)
{
    LPF* lpf = (LPF*)calloc(1, sizeof(LPF));
    if (!lpf) return NULL;
    
    lpf->z1 = 0.0f;
    lpf->z2 = 0.0f;
    lpf->fs = (float)rate;
    
    return (LV2_Handle)lpf;
}

// Connect port symbols to port variables
static void
connect_port(LV2_Handle instance,
             uint32_t   port,
             void*      data)
{
    LPF* lpf = (LPF*)instance;
    
    switch ((PortIndex)port) {
    case LPF_INPUT:
        lpf->input = (const float*)data;
        break;
    case LPF_OUTPUT:
        lpf->output = (float*)data;
        break;
    case LPF_CUTOFF:
        lpf->cutoff = (const float*)data;
        break;
    }
}

// Initialize the plugin instance
static void
activate(LV2_Handle instance)
{
    LPF* lpf = (LPF*)instance;
    lpf->z1 = 0.0f;
    lpf->z2 = 0.0f;
}

// Process audio
static void
run(LV2_Handle instance, uint32_t n_samples)
{
    LPF* lpf = (LPF*)instance;
    
    const float* const input = lpf->input;
    float* const output = lpf->output;
    
    // Get cutoff frequency (clamped between 20Hz and Nyquist)
    const float cutoff = fminf(fmaxf(*lpf->cutoff, 20.0f), lpf->fs * 0.49f);
    
    // Compute filter coefficients for a 2-pole (second-order) low-pass filter
    // using the "Biquad" (two-pole, two-zero) filter structure
    // We'll use a quality factor Q = 0.707 (Butterworth response)
    const float Q = 0.707f;
    
    // Precompute values for coefficient calculations
    const float omega = 2.0f * M_PI * cutoff / lpf->fs;
    const float alpha = sinf(omega) / (2.0f * Q);
    const float cosw = cosf(omega);
    
    // Calculate coefficients for a biquad low-pass filter
    const float b0 = (1.0f - cosw) / 2.0f;
    const float b1 = 1.0f - cosw;
    const float b2 = (1.0f - cosw) / 2.0f;
    const float a0 = 1.0f + alpha;
    const float a1 = -2.0f * cosw;
    const float a2 = 1.0f - alpha;
    
    // Normalize coefficients by a0
    const float norm_b0 = b0 / a0;
    const float norm_b1 = b1 / a0;
    const float norm_b2 = b2 / a0;
    const float norm_a1 = a1 / a0;
    const float norm_a2 = a2 / a0;
    
    // Only update coefficients if they changed significantly
    if (fabsf(norm_a1 - lpf->coef_a1) > 0.0001f || 
        fabsf(norm_a2 - lpf->coef_a2) > 0.0001f) {
        lpf->coef_b0 = norm_b0;
        lpf->coef_b1 = norm_b1;
        lpf->coef_b2 = norm_b2;
        lpf->coef_a1 = norm_a1;
        lpf->coef_a2 = norm_a2;
    }

    float z1 = lpf->z1;
    float z2 = lpf->z2;
    
    for (uint32_t i = 0; i < n_samples; ++i) {
        // Calculate new input minus feedback terms
        const float x = input[i];
        const float w = x - lpf->coef_a1 * z1 - lpf->coef_a2 * z2;
        
        // Calculate output
        const float y = lpf->coef_b0 * w + lpf->coef_b1 * z1 + lpf->coef_b2 * z2;
        output[i] = y;
        
        // Update state variables (Direct Form II)
        z2 = z1;
        z1 = w;
    }
    
    lpf->z1 = z1;
    lpf->z2 = z2;
}

// No special action required when suspending
static void
deactivate(LV2_Handle instance)
{
}

// Free allocated memory
static void
cleanup(LV2_Handle instance)
{
    free(instance);
}

// No extension data
static const void*
extension_data(const char* uri)
{
    return NULL;
}

// Define the plugin descriptor
static const LV2_Descriptor descriptor = {
    LPF_URI,
    instantiate,
    connect_port,
    activate,
    run,
    deactivate,
    cleanup,
    extension_data
};

// Export plugin entry point
LV2_SYMBOL_EXPORT
const LV2_Descriptor*
lv2_descriptor(uint32_t index)
{
    return index == 0 ? &descriptor : NULL;
}
