// ADPCM codec tests, on the computer.
// Run with: pio test -e native

#include <unity.h>

#include <adpcm.hpp>
#include <cmath>
#include <cstdlib>

static constexpr size_t N = 256;           // one audio block: 16 ms at 16 kHz
static constexpr double PI = 3.14159265358979;

static int16_t pcm[N];
static uint8_t encoded[N / 2];
static int16_t decoded[N];

/// A 440 Hz tone at 16 kHz, like a voice at normal level.
static void makeTone(int16_t* out, size_t count, double amplitude) {
    for (size_t i = 0; i < count; i++) out[i] = (int16_t)(amplitude * std::sin(2 * PI * 440 * i / 16000.0));
}

static void roundTrip(const int16_t* in, int16_t* out, size_t count) {
    AdpcmState enc = {0, 0}, dec = {0, 0};
    adpcm_encode(in, encoded, count, &enc);
    adpcm_decode(encoded, out, count, &dec);
}

void setUp() {}
void tearDown() {}

void test_silence_stays_silent() {
    for (size_t i = 0; i < N; i++) pcm[i] = 0;
    roundTrip(pcm, decoded, N);
    for (size_t i = 0; i < N; i++) TEST_ASSERT_INT16_WITHIN(8, 0, decoded[i]);
}

void test_tone_is_rebuilt_closely() {
    makeTone(pcm, N, 8000);
    roundTrip(pcm, decoded, N);

    // The codec needs a few samples to adapt its step size, then it follows the signal
    double error = 0, signal = 0;
    for (size_t i = 32; i < N; i++) {
        error += std::pow(pcm[i] - decoded[i], 2);
        signal += std::pow(pcm[i], 2);
    }
    double snrDb = 10 * std::log10(signal / error);
    TEST_ASSERT_GREATER_THAN(20, (int)snrDb); // ADPCM is lossy, but the tone stays clean
}

void test_full_scale_does_not_wrap_around() {
    for (size_t i = 0; i < N; i++) pcm[i] = (i / 32) % 2 ? 32767 : -32768; // square wave, full scale
    roundTrip(pcm, decoded, N);
    // ADPCM needs a few samples to follow each jump: check the second half of each step.
    // An overflow would flip the sign of a loud sample.
    for (size_t i = 64; i < N; i++) {
        if (i % 32 >= 16) TEST_ASSERT_EQUAL(pcm[i] > 0, decoded[i] > 0);
    }
}

void test_encoding_in_two_parts_equals_encoding_at_once() {
    // The state carries over from one radio packet to the next
    makeTone(pcm, N, 8000);

    uint8_t whole[N / 2], parts[N / 2];
    AdpcmState a = {0, 0}, b = {0, 0};
    adpcm_encode(pcm, whole, N, &a);
    adpcm_encode(pcm, parts, N / 2, &b);
    adpcm_encode(pcm + N / 2, parts + N / 4, N / 2, &b);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(whole, parts, N / 2);
    TEST_ASSERT_EQUAL_INT16(a.valprev, b.valprev);
    TEST_ASSERT_EQUAL_INT8(a.index, b.index);
}

void test_two_samples_per_byte() {
    // 4 times smaller than 16-bit PCM: 256 samples fit in 128 bytes
    for (size_t i = 0; i < N; i++) pcm[i] = 1000;
    uint8_t buffer[N / 2 + 1];
    buffer[N / 2] = 0xAA; // guard byte, must not be touched
    AdpcmState s = {0, 0};
    adpcm_encode(pcm, buffer, N, &s);
    TEST_ASSERT_EQUAL_HEX8(0xAA, buffer[N / 2]);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_silence_stays_silent);
    RUN_TEST(test_tone_is_rebuilt_closely);
    RUN_TEST(test_full_scale_does_not_wrap_around);
    RUN_TEST(test_encoding_in_two_parts_equals_encoding_at_once);
    RUN_TEST(test_two_samples_per_byte);
    return UNITY_END();
}
