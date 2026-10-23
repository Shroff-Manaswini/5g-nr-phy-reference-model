#include "../src/fft.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>

using namespace nr;

constexpr double EPSILON = 1e-10;

bool approx_equal(Complex a, Complex b, double tol = EPSILON) {
    return std::abs(a - b) < tol;
}

void test_impulse_response() {
    FFT fft(8);
    std::vector<Complex> input(8, Complex(0, 0));
    input[0] = Complex(1, 0);

    auto result = fft.forward(input);
    // DFT of impulse should be all 1s
    for (const auto& v : result)
        assert(approx_equal(v, Complex(1, 0)));
    std::cout << "PASS: impulse response" << std::endl;
}

void test_round_trip() {
    FFT fft(256);
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);

    std::vector<Complex> input(256);
    for (auto& v : input) v = Complex(dist(rng), dist(rng));

    auto freq = fft.forward(input);
    auto recovered = fft.inverse(freq);

    for (size_t i = 0; i < input.size(); ++i)
        assert(approx_equal(input[i], recovered[i], 1e-8));
    std::cout << "PASS: IFFT(FFT(x)) == x round-trip" << std::endl;
}

void test_known_sinusoid() {
    const uint32_t N = 64;
    FFT fft(N);
    std::vector<Complex> input(N);

    // Single tone at bin k=4
    for (uint32_t n = 0; n < N; ++n) {
        double angle = 2.0 * M_PI * 4.0 * n / N;
        input[n] = Complex(std::cos(angle), 0);
    }

    auto result = fft.forward(input);
    // Energy should be at bins 4 and N-4
    for (uint32_t k = 0; k < N; ++k) {
        if (k == 4 || k == N - 4)
            assert(std::abs(result[k]) > N / 2 - 1);
        else
            assert(std::abs(result[k]) < 1e-8);
    }
    std::cout << "PASS: known sinusoid detection" << std::endl;
}

void test_parseval_theorem() {
    FFT fft(512);
    std::mt19937 rng(123);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);

    std::vector<Complex> input(512);
    for (auto& v : input) v = Complex(dist(rng), dist(rng));

    auto freq = fft.forward(input);

    double time_energy = 0, freq_energy = 0;
    for (const auto& v : input)  time_energy += std::norm(v);
    for (const auto& v : freq)   freq_energy += std::norm(v);
    freq_energy /= 512.0; // Parseval's: sum|X|^2/N = sum|x|^2

    assert(std::abs(time_energy - freq_energy) < 1e-6);
    std::cout << "PASS: Parseval's theorem" << std::endl;
}

void test_various_sizes() {
    for (uint32_t sz : {4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096}) {
        FFT fft(sz);
        std::vector<Complex> input(sz, Complex(1, 0));
        auto result = fft.forward(input);
        // DC should be N, all others 0
        assert(std::abs(result[0] - Complex(sz, 0)) < 1e-8);
        for (uint32_t i = 1; i < sz; ++i)
            assert(std::abs(result[i]) < 1e-8);
    }
    std::cout << "PASS: various FFT sizes" << std::endl;
}

int main() {
    std::cout << "=== FFT Unit Tests ===" << std::endl;
    test_impulse_response();
    test_round_trip();
    test_known_sinusoid();
    test_parseval_theorem();
    test_various_sizes();
    std::cout << "All FFT tests passed!" << std::endl;
    return 0;
}
