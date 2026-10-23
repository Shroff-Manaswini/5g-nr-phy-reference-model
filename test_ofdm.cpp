#include "../src/ofdm_modulator.h"
#include "../src/modulator.h"
#include "../src/fft.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>

using namespace nr;

void test_single_symbol() {
    CarrierConfig cfg;
    cfg.fft_size = 256;
    cfg.n_rb = 15;
    cfg.mu = Numerology::MU_0;

    OFDMModulator mod(cfg);
    std::vector<Complex> freq(cfg.num_subcarriers(), Complex(1.0, 0.0));
    auto iq = mod.modulate_symbol(freq, 0);

    uint32_t expected_len = mod.get_cp_length(0) + cfg.fft_size;
    assert(iq.size() == expected_len);
    std::cout << "PASS: single symbol length (" << iq.size() << " samples)" << std::endl;
}

void test_cp_length() {
    CarrierConfig cfg;
    cfg.fft_size = 2048;
    cfg.mu = Numerology::MU_0;

    OFDMModulator mod(cfg);
    uint32_t cp0 = mod.get_cp_length(0);  // Extended (first of half-slot)
    uint32_t cp1 = mod.get_cp_length(1);  // Normal
    assert(cp0 > cp1); // First symbol has longer CP
    std::cout << "PASS: CP lengths (sym0=" << cp0 << ", sym1=" << cp1 << ")" << std::endl;
}

void test_full_slot() {
    CarrierConfig cfg;
    cfg.fft_size = 512;
    cfg.n_rb = 25;
    cfg.mu = Numerology::MU_1;

    ResourceGrid grid(14, cfg.num_subcarriers());
    std::mt19937 rng(42);
    double scale = 1.0 / std::sqrt(2.0);
    for (uint32_t s = 0; s < 14; ++s)
        for (uint32_t k = 0; k < cfg.num_subcarriers(); ++k)
            grid.set(s, k, Complex(scale * ((rng() & 1) ? 1 : -1), scale * ((rng() & 1) ? 1 : -1)));

    OFDMModulator mod(cfg);
    auto slot_iq = mod.modulate_slot(grid);
    assert(slot_iq.size() > 0);
    std::cout << "PASS: full slot (" << slot_iq.size() << " samples, 14 symbols)" << std::endl;
}

void test_frequency_round_trip() {
    CarrierConfig cfg;
    cfg.fft_size = 256;
    cfg.n_rb = 15;

    OFDMModulator mod(cfg);
    FFT fft(cfg.fft_size);

    // Create known frequency data
    std::vector<Complex> freq(cfg.num_subcarriers());
    for (uint32_t i = 0; i < freq.size(); ++i)
        freq[i] = Complex(std::cos(0.1 * i), std::sin(0.1 * i));

    // OFDM modulate (IFFT + CP)
    auto time_samples = mod.modulate_symbol(freq, 1);

    // Strip CP and FFT back
    uint32_t cp = mod.get_cp_length(1);
    std::vector<Complex> no_cp(time_samples.begin() + cp, time_samples.end());
    auto recovered = fft.forward(no_cp);

    // Check subcarriers match (center-mapped)
    uint32_t start = (cfg.fft_size - cfg.num_subcarriers()) / 2;
    double evm = 0;
    for (uint32_t i = 0; i < cfg.num_subcarriers(); ++i) {
        Complex diff = recovered[start + i] - freq[i];
        evm += std::norm(diff);
    }
    evm = std::sqrt(evm / cfg.num_subcarriers());
    assert(evm < 0.01);
    std::cout << "PASS: frequency round-trip (EVM=" << evm << ")" << std::endl;
}

void test_evm_computation() {
    std::vector<Complex> ref = {{1, 0}, {0, 1}, {-1, 0}};
    auto actual = ref; // identical
    assert(OFDMModulator::compute_evm(ref, actual) < 1e-10);

    // Add small error
    actual[0] += Complex(0.01, 0.01);
    double evm = OFDMModulator::compute_evm(ref, actual);
    assert(evm > 0 && evm < 5.0);
    std::cout << "PASS: EVM computation" << std::endl;
}

int main() {
    std::cout << "=== OFDM Integration Tests ===" << std::endl;
    test_single_symbol();
    test_cp_length();
    test_full_slot();
    test_frequency_round_trip();
    test_evm_computation();
    std::cout << "All OFDM tests passed!" << std::endl;
    return 0;
}
