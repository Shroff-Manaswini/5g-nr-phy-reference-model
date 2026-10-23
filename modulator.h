#pragma once
#include "nr_phy_config.h"

namespace nr {

class Modulator {
public:
    // 3GPP TS 38.211 Section 5.1: Modulation mapper
    static std::vector<Complex> modulate(const std::vector<uint8_t>& bits, ModulationOrder order);

    // Hard-decision demodulation
    static std::vector<uint8_t> demodulate(const std::vector<Complex>& symbols, ModulationOrder order);

    // Bits per symbol for given modulation order
    static uint32_t bits_per_symbol(ModulationOrder order) {
        return static_cast<uint32_t>(order);
    }

private:
    static Complex bpsk_map(uint8_t b);
    static Complex qpsk_map(uint8_t b0, uint8_t b1);
    static Complex qam16_map(const uint8_t* bits);
    static Complex qam64_map(const uint8_t* bits);
    static Complex qam256_map(const uint8_t* bits);
};

} // namespace nr
