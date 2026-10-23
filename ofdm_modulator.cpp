#include "ofdm_modulator.h"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace nr {

OFDMModulator::OFDMModulator(const CarrierConfig& cfg)
    : cfg_(cfg), ifft_(cfg.fft_size) {}

uint32_t OFDMModulator::get_cp_length(uint32_t symbol_idx) const {
    // 3GPP TS 38.211 Section 5.3.1: CP length
    uint32_t base_cp = cfg_.fft_size * 144 / 2048;
    // First symbol of each half-slot has extended CP
    if (symbol_idx == 0 || symbol_idx == 7)
        return base_cp + cfg_.fft_size / 2048 * 16 + (cfg_.fft_size >= 1024 ? 8 : 0);
    return base_cp;
}

IQSamples OFDMModulator::modulate_symbol(const std::vector<Complex>& freq_domain, uint32_t symbol_idx) const {
    // Map subcarriers to FFT bins (center-frequency mapping)
    std::vector<Complex> fft_input(cfg_.fft_size, Complex(0.0, 0.0));
    uint32_t n_sc = std::min(static_cast<uint32_t>(freq_domain.size()), cfg_.num_subcarriers());
    uint32_t start_sc = (cfg_.fft_size - n_sc) / 2;

    for (uint32_t i = 0; i < n_sc; ++i)
        fft_input[start_sc + i] = freq_domain[i];

    // IFFT
    auto time_domain = ifft_.inverse(fft_input);

    // Add cyclic prefix
    uint32_t cp_len = get_cp_length(symbol_idx);
    IQSamples output;
    output.reserve(cp_len + cfg_.fft_size);

    // CP = last cp_len samples of IFFT output
    for (uint32_t i = cfg_.fft_size - cp_len; i < cfg_.fft_size; ++i)
        output.push_back(time_domain[i]);
    output.insert(output.end(), time_domain.begin(), time_domain.end());

    return output;
}

IQSamples OFDMModulator::modulate_slot(const ResourceGrid& grid) const {
    IQSamples slot_samples;
    uint32_t n_sym = grid.num_symbols();

    for (uint32_t sym = 0; sym < n_sym; ++sym) {
        auto freq_data = grid.get_symbol(sym);
        auto sym_samples = modulate_symbol(freq_data, sym);
        slot_samples.insert(slot_samples.end(), sym_samples.begin(), sym_samples.end());
    }

    // Apply raised cosine windowing
    return apply_windowing(slot_samples, 4);
}

IQSamples OFDMModulator::apply_windowing(const IQSamples& samples, uint32_t window_len) const {
    if (window_len == 0 || samples.size() < 2 * window_len)
        return samples;

    IQSamples windowed = samples;
    for (uint32_t i = 0; i < window_len; ++i) {
        double w = 0.5 * (1.0 - std::cos(M_PI * i / window_len));
        windowed[i] *= w;
        windowed[windowed.size() - 1 - i] *= w;
    }
    return windowed;
}

double OFDMModulator::compute_evm(const std::vector<Complex>& ref, const std::vector<Complex>& actual) {
    if (ref.size() != actual.size() || ref.empty())
        throw std::invalid_argument("Vectors must be same non-zero size");

    double error_power = 0.0;
    double ref_power = 0.0;
    for (size_t i = 0; i < ref.size(); ++i) {
        Complex diff = actual[i] - ref[i];
        error_power += std::norm(diff);
        ref_power += std::norm(ref[i]);
    }
    return std::sqrt(error_power / ref_power) * 100.0;  // EVM in percent
}

} // namespace nr
