#include "../src/modulator.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace nr;

void test_qpsk_constellation() {
    // QPSK: 4 constellation points per 3GPP TS 38.211 Table 5.1-2
    double scale = 1.0 / std::sqrt(2.0);
    std::vector<std::pair<std::vector<uint8_t>, Complex>> expected = {
        {{0, 0}, Complex( scale,  scale)},
        {{0, 1}, Complex( scale, -scale)},
        {{1, 0}, Complex(-scale,  scale)},
        {{1, 1}, Complex(-scale, -scale)}
    };
    for (const auto& [bits, exp] : expected) {
        auto sym = Modulator::modulate(bits, ModulationOrder::QPSK);
        assert(sym.size() == 1);
        assert(std::abs(sym[0] - exp) < 1e-10);
    }
    std::cout << "PASS: QPSK constellation" << std::endl;
}

void test_16qam_constellation() {
    // 16QAM: spot check corner point
    std::vector<uint8_t> bits = {0, 0, 0, 0}; // should map to (3/sqrt(10), 3/sqrt(10))
    auto sym = Modulator::modulate(bits, ModulationOrder::QAM16);
    double scale = 1.0 / std::sqrt(10.0);
    Complex expected(3.0 * scale, 3.0 * scale);
    assert(std::abs(sym[0] - expected) < 1e-10);
    std::cout << "PASS: 16QAM constellation" << std::endl;
}

void test_modulation_round_trip() {
    // Verify demod(mod(bits)) == bits for QPSK
    std::vector<uint8_t> bits = {0, 1, 1, 0, 0, 0, 1, 1, 0, 1};
    auto symbols = Modulator::modulate(bits, ModulationOrder::QPSK);
    auto recovered = Modulator::demodulate(symbols, ModulationOrder::QPSK);
    assert(bits == recovered);
    std::cout << "PASS: QPSK modulation round-trip" << std::endl;
}

void test_64qam_round_trip() {
    // 64QAM round-trip
    std::vector<uint8_t> bits;
    for (int i = 0; i < 60; ++i) bits.push_back(i % 2);
    auto symbols = Modulator::modulate(bits, ModulationOrder::QAM64);
    auto recovered = Modulator::demodulate(symbols, ModulationOrder::QAM64);
    assert(bits.size() == recovered.size());
    assert(bits == recovered);
    std::cout << "PASS: 64QAM round-trip" << std::endl;
}

void test_bits_per_symbol() {
    assert(Modulator::bits_per_symbol(ModulationOrder::BPSK) == 1);
    assert(Modulator::bits_per_symbol(ModulationOrder::QPSK) == 2);
    assert(Modulator::bits_per_symbol(ModulationOrder::QAM16) == 4);
    assert(Modulator::bits_per_symbol(ModulationOrder::QAM64) == 6);
    assert(Modulator::bits_per_symbol(ModulationOrder::QAM256) == 8);
    std::cout << "PASS: bits_per_symbol" << std::endl;
}

int main() {
    std::cout << "=== Modulator Unit Tests ===" << std::endl;
    test_qpsk_constellation();
    test_16qam_constellation();
    test_modulation_round_trip();
    test_64qam_round_trip();
    test_bits_per_symbol();
    std::cout << "All modulator tests passed!" << std::endl;
    return 0;
}
