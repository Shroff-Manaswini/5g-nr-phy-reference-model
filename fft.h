#pragma once
#include "nr_phy_config.h"
#include <vector>

namespace nr {

class FFT {
public:
    explicit FFT(uint32_t size);

    // Forward DFT: time -> frequency
    std::vector<Complex> forward(const std::vector<Complex>& input) const;

    // Inverse DFT: frequency -> time (with 1/N normalization)
    std::vector<Complex> inverse(const std::vector<Complex>& input) const;

    uint32_t size() const { return n_; }

private:
    uint32_t n_;
    std::vector<uint32_t> bit_rev_table_;

    void compute(std::vector<Complex>& data, bool inverse_transform) const;
    void bit_reverse(std::vector<Complex>& data) const;
    void build_bit_reversal_table();
};

} // namespace nr
