#include "modulator.h"
#include <cmath>
#include <stdexcept>

namespace nr {

// 3GPP TS 38.211 Table 5.1-1
Complex Modulator::bpsk_map(uint8_t b) {
    double val = 1.0 / std::sqrt(2.0);
    return Complex(val * (1 - 2 * b), val * (1 - 2 * b));
}

// 3GPP TS 38.211 Table 5.1-2
Complex Modulator::qpsk_map(uint8_t b0, uint8_t b1) {
    double scale = 1.0 / std::sqrt(2.0);
    return Complex(scale * (1 - 2 * b0), scale * (1 - 2 * b1));
}

// 3GPP TS 38.211 Table 5.1-3
Complex Modulator::qam16_map(const uint8_t* bits) {
    double scale = 1.0 / std::sqrt(10.0);
    double i_val = (1 - 2 * bits[0]) * (2 - (1 - 2 * bits[2]));
    double q_val = (1 - 2 * bits[1]) * (2 - (1 - 2 * bits[3]));
    return Complex(scale * i_val, scale * q_val);
}

// 3GPP TS 38.211 Table 5.1-4
Complex Modulator::qam64_map(const uint8_t* bits) {
    double scale = 1.0 / std::sqrt(42.0);
    double i_val = (1 - 2 * bits[0]) * (4 - (1 - 2 * bits[2]) * (2 - (1 - 2 * bits[4])));
    double q_val = (1 - 2 * bits[1]) * (4 - (1 - 2 * bits[3]) * (2 - (1 - 2 * bits[5])));
    return Complex(scale * i_val, scale * q_val);
}

// 3GPP TS 38.211 Table 5.1-5
Complex Modulator::qam256_map(const uint8_t* bits) {
    double scale = 1.0 / std::sqrt(170.0);
    double i_val = (1 - 2 * bits[0]) *
                   (8 - (1 - 2 * bits[2]) *
                   (4 - (1 - 2 * bits[4]) *
                   (2 - (1 - 2 * bits[6]))));
    double q_val = (1 - 2 * bits[1]) *
                   (8 - (1 - 2 * bits[3]) *
                   (4 - (1 - 2 * bits[5]) *
                   (2 - (1 - 2 * bits[7]))));
    return Complex(scale * i_val, scale * q_val);
}

std::vector<Complex> Modulator::modulate(const std::vector<uint8_t>& bits, ModulationOrder order) {
    uint32_t bps = bits_per_symbol(order);
    if (bits.size() % bps != 0)
        throw std::invalid_argument("Bit count not aligned to modulation order");

    std::vector<Complex> symbols;
    symbols.reserve(bits.size() / bps);

    for (size_t i = 0; i < bits.size(); i += bps) {
        switch (order) {
            case ModulationOrder::BPSK:
                symbols.push_back(bpsk_map(bits[i]));
                break;
            case ModulationOrder::QPSK:
                symbols.push_back(qpsk_map(bits[i], bits[i+1]));
                break;
            case ModulationOrder::QAM16:
                symbols.push_back(qam16_map(&bits[i]));
                break;
            case ModulationOrder::QAM64:
                symbols.push_back(qam64_map(&bits[i]));
                break;
            case ModulationOrder::QAM256:
                symbols.push_back(qam256_map(&bits[i]));
                break;
        }
    }
    return symbols;
}

std::vector<uint8_t> Modulator::demodulate(const std::vector<Complex>& symbols, ModulationOrder order) {
    uint32_t bps = bits_per_symbol(order);
    std::vector<uint8_t> bits;
    bits.reserve(symbols.size() * bps);

    for (const auto& sym : symbols) {
        switch (order) {
            case ModulationOrder::BPSK:
                bits.push_back(sym.real() < 0 ? 1 : 0);
                break;
            case ModulationOrder::QPSK:
                bits.push_back(sym.real() < 0 ? 1 : 0);
                bits.push_back(sym.imag() < 0 ? 1 : 0);
                break;
            case ModulationOrder::QAM16: {
                double scale = std::sqrt(10.0);
                double si = sym.real() * scale;
                double sq = sym.imag() * scale;
                bits.push_back(si < 0 ? 1 : 0);
                bits.push_back(sq < 0 ? 1 : 0);
                bits.push_back(std::abs(si) < 2.0 ? 1 : 0);
                bits.push_back(std::abs(sq) < 2.0 ? 1 : 0);
                break;
            }
            case ModulationOrder::QAM64: {
                double scale = std::sqrt(42.0);
                double si = sym.real() * scale;
                double sq = sym.imag() * scale;
                bits.push_back(si < 0 ? 1 : 0);
                bits.push_back(sq < 0 ? 1 : 0);
                bits.push_back(std::abs(si) < 4.0 ? 1 : 0);
                bits.push_back(std::abs(sq) < 4.0 ? 1 : 0);
                bits.push_back(std::abs(std::abs(si) - 4.0) > 2.0 ? 0 : 1);
                bits.push_back(std::abs(std::abs(sq) - 4.0) > 2.0 ? 0 : 1);
                break;
            }
            case ModulationOrder::QAM256: {
                double scale = std::sqrt(170.0);
                double si = sym.real() * scale;
                double sq = sym.imag() * scale;
                bits.push_back(si < 0 ? 1 : 0);
                bits.push_back(sq < 0 ? 1 : 0);
                bits.push_back(std::abs(si) < 8.0 ? 1 : 0);
                bits.push_back(std::abs(sq) < 8.0 ? 1 : 0);
                double ai = std::abs(si);
                double aq = std::abs(sq);
                bits.push_back((ai > 4.0 && ai < 12.0) ? 0 : 1);
                bits.push_back((aq > 4.0 && aq < 12.0) ? 0 : 1);
                bits.push_back(std::fmod(ai, 4.0) < 2.0 ? 0 : 1);
                bits.push_back(std::fmod(aq, 4.0) < 2.0 ? 0 : 1);
                break;
            }
        }
    }
    return bits;
}

} // namespace nr
