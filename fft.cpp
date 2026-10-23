#include "fft.h"
#include <cmath>
#include <stdexcept>

namespace nr {

FFT::FFT(uint32_t size) : n_(size) {
    if (size == 0 || (size & (size - 1)) != 0)
        throw std::invalid_argument("FFT size must be a power of 2");
    build_bit_reversal_table();
}

void FFT::build_bit_reversal_table() {
    bit_rev_table_.resize(n_);
    uint32_t log2n = static_cast<uint32_t>(std::log2(n_));
    for (uint32_t i = 0; i < n_; ++i) {
        uint32_t rev = 0;
        uint32_t val = i;
        for (uint32_t j = 0; j < log2n; ++j) {
            rev = (rev << 1) | (val & 1);
            val >>= 1;
        }
        bit_rev_table_[i] = rev;
    }
}

void FFT::bit_reverse(std::vector<Complex>& data) const {
    for (uint32_t i = 0; i < n_; ++i) {
        if (bit_rev_table_[i] > i)
            std::swap(data[i], data[bit_rev_table_[i]]);
    }
}

void FFT::compute(std::vector<Complex>& data, bool inverse_transform) const {
    bit_reverse(data);

    for (uint32_t len = 2; len <= n_; len <<= 1) {
        double angle = 2.0 * M_PI / static_cast<double>(len);
        if (!inverse_transform) angle = -angle;
        Complex wn(std::cos(angle), std::sin(angle));

        for (uint32_t i = 0; i < n_; i += len) {
            Complex w(1.0, 0.0);
            for (uint32_t j = 0; j < len / 2; ++j) {
                Complex u = data[i + j];
                Complex v = w * data[i + j + len / 2];
                data[i + j]           = u + v;
                data[i + j + len / 2] = u - v;
                w *= wn;
            }
        }
    }

    if (inverse_transform) {
        double inv_n = 1.0 / static_cast<double>(n_);
        for (auto& x : data) x *= inv_n;
    }
}

std::vector<Complex> FFT::forward(const std::vector<Complex>& input) const {
    if (input.size() != n_)
        throw std::invalid_argument("Input size must match FFT size");
    auto data = input;
    compute(data, false);
    return data;
}

std::vector<Complex> FFT::inverse(const std::vector<Complex>& input) const {
    if (input.size() != n_)
        throw std::invalid_argument("Input size must match FFT size");
    auto data = input;
    compute(data, true);
    return data;
}

} // namespace nr
