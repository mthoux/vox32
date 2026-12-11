#pragma once

#include <cstdint>
#include <cstddef>

// IMA ADPCM: 16-bit samples <-> 4-bit codes, 4 times smaller.

/// @brief Encoder or decoder state. Keep it between calls: each block continues the previous one.
struct AdpcmState {
    int16_t valprev; // last predicted sample
    int8_t index;    // current index in the step size table
};

/// @brief Encodes `num_samples` samples into `num_samples / 2` bytes (2 samples per byte).
void adpcm_encode(const int16_t* pcm_in, uint8_t* adpcm_out, size_t num_samples, AdpcmState* state);
/// @brief Decodes `num_samples` samples from `num_samples / 2` bytes.
void adpcm_decode(const uint8_t* adpcm_in, int16_t* pcm_out, size_t num_samples, AdpcmState* state);
