#pragma once
#include "nr_phy_config.h"
#include "fft.h"
#include "resource_mapper.h"

namespace nr {

class OFDMModulator {
public:
    explicit OFDMModulator(const CarrierConfig& cfg);

    // Process entire slot: resource grid -> time-domain IQ samples
    // 3GPP TS 38.211 Section 5.3
    IQSamples modulate_slot(const ResourceGrid& grid) const;

    // Process single OFDM symbol
    IQSamples modulate_symbol(const std::vector<Complex>& freq_domain, uint32_t symbol_idx) const;

    // Get CP length for given symbol index
    uint32_t get_cp_length(uint32_t symbol_idx) const;

    // Compute EVM between reference and actual
    static double compute_evm(const std::vector<Complex>& ref, const std::vector<Complex>& actual);

private:
    CarrierConfig cfg_;
    FFT ifft_;

    // Raised cosine windowing
    IQSamples apply_windowing(const IQSamples& samples, uint32_t window_len) const;
};

} // namespace nr
