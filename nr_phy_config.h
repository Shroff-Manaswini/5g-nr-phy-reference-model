#pragma once
#include <cstdint>
#include <array>
#include <complex>
#include <vector>
#include <stdexcept>

namespace nr {

using Complex = std::complex<double>;
using IQSamples = std::vector<Complex>;

// 3GPP TS 38.211 Table 4.2-1: Supported subcarrier spacings
enum class Numerology : uint8_t {
    MU_0 = 0,  // 15 kHz SCS
    MU_1 = 1,  // 30 kHz SCS
    MU_2 = 2,  // 60 kHz SCS
    MU_3 = 3   // 120 kHz SCS
};

enum class CyclicPrefix { NORMAL, EXTENDED };

// 3GPP TS 38.211 Table 5.1-1: Modulation schemes
enum class ModulationOrder : uint8_t {
    BPSK   = 1,
    QPSK   = 2,
    QAM16  = 4,
    QAM64  = 6,
    QAM256 = 8
};

// Subcarrier spacing in Hz for each numerology
constexpr uint32_t subcarrier_spacing(Numerology mu) {
    return 15000u * (1u << static_cast<uint8_t>(mu));
}

// Number of subcarriers per resource block (always 12)
constexpr uint32_t N_SC_RB = 12;

// Number of OFDM symbols per slot
constexpr uint32_t symbols_per_slot(CyclicPrefix cp) {
    return (cp == CyclicPrefix::NORMAL) ? 14u : 12u;
}

// FFT size lookup for bandwidth and numerology
constexpr uint32_t fft_size_for_bw(uint32_t bw_mhz, Numerology mu) {
    uint32_t scs = subcarrier_spacing(mu);
    uint32_t required = (bw_mhz * 1000000u) / scs;
    if (required <= 256)  return 256;
    if (required <= 512)  return 512;
    if (required <= 1024) return 1024;
    if (required <= 2048) return 2048;
    return 4096;
}

// 3GPP TS 38.211 Table 4.3.2-1: Number of RBs per bandwidth
struct BandwidthConfig {
    uint32_t bw_mhz;
    uint32_t n_rb;       // Number of resource blocks
    uint32_t fft_size;
    Numerology mu;
    CyclicPrefix cp;
};

// Normal CP length in samples (first symbol is longer)
// 3GPP TS 38.211 Section 5.3.1
constexpr uint32_t cp_length_normal(uint32_t fft_size, bool first_symbol) {
    uint32_t base = fft_size * 144 / 2048;
    return first_symbol ? (base + fft_size / 2048 * 16) : base;
}

struct CarrierConfig {
    Numerology mu = Numerology::MU_1;
    CyclicPrefix cp = CyclicPrefix::NORMAL;
    uint32_t bw_mhz = 20;
    uint32_t n_rb = 51;
    uint32_t fft_size = 1024;
    ModulationOrder mod_order = ModulationOrder::QAM64;

    uint32_t num_subcarriers() const { return n_rb * N_SC_RB; }
    uint32_t num_symbols() const { return symbols_per_slot(cp); }
    uint32_t scs() const { return subcarrier_spacing(mu); }
};

struct SlotConfig {
    uint16_t frame_number = 0;
    uint8_t  subframe_number = 0;
    uint8_t  slot_number = 0;
};

} // namespace nr
