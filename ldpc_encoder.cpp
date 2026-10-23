#include "ldpc_encoder.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace nr {

LDPCEncoder::LDPCEncoder(BaseGraph bg) : bg_(bg) {
    if (bg == BaseGraph::BG1) {
        n_cols_ = 68; n_rows_ = 46; k_b_ = 22;
    } else {
        n_cols_ = 52; n_rows_ = 42; k_b_ = 10;
    }
    z_c_ = 2;
}

uint32_t LDPCEncoder::find_lifting_size(uint32_t k_input) const {
    // 3GPP TS 38.212 Table 5.3.2-1: Lifting sizes
    static const std::vector<uint32_t> z_values = {
        2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
        18, 20, 22, 24, 26, 28, 30, 32, 36, 40, 44, 48, 52,
        56, 60, 64, 72, 80, 88, 96, 104, 112, 120, 128, 144,
        160, 176, 192, 208, 224, 240, 256, 288, 320, 352, 384
    };
    uint32_t kb = k_b_;
    for (uint32_t z : z_values) {
        if (kb * z >= k_input) return z;
    }
    return z_values.back();
}

uint32_t LDPCEncoder::systematic_bits() const {
    return k_b_ * z_c_;
}

BaseGraph LDPCEncoder::select_base_graph(uint32_t tbs, double code_rate) {
    // 3GPP TS 38.212 Section 7.2.2
    if (tbs <= 292 || (tbs <= 3824 && code_rate <= 0.67) || code_rate <= 0.25)
        return BaseGraph::BG2;
    return BaseGraph::BG1;
}

std::vector<std::vector<int>> LDPCEncoder::get_base_matrix() const {
    // Simplified parity portion of base graph
    // In production, this would be the full 3GPP base matrix
    uint32_t parity_cols = n_cols_ - k_b_;
    std::vector<std::vector<int>> H(n_rows_, std::vector<int>(n_cols_, -1));

    // Systematic identity-like structure (diagonal in parity region)
    for (uint32_t r = 0; r < std::min(n_rows_, parity_cols); ++r) {
        H[r][k_b_ + r] = 0;
        if (r > 0) H[r][k_b_ + r - 1] = 0;
        // Connect to a few systematic columns
        H[r][r % k_b_] = r % z_c_;
        H[r][(r + 1) % k_b_] = (r + 1) % z_c_;
    }
    return H;
}

void LDPCEncoder::parity_check_encode(std::vector<uint8_t>& codeword, uint32_t info_bits) const {
    // Simplified encoding: XOR-based parity generation
    uint32_t parity_bits = n_rows_ * z_c_;
    codeword.resize(info_bits + parity_bits, 0);

    auto H = get_base_matrix();
    for (uint32_t r = 0; r < n_rows_; ++r) {
        for (uint32_t z = 0; z < z_c_; ++z) {
            uint8_t parity = 0;
            for (uint32_t c = 0; c < k_b_; ++c) {
                if (H[r][c] >= 0) {
                    uint32_t shift = (static_cast<uint32_t>(H[r][c]) + z) % z_c_;
                    uint32_t idx = c * z_c_ + shift;
                    if (idx < info_bits)
                        parity ^= codeword[idx];
                }
            }
            uint32_t parity_idx = info_bits + r * z_c_ + z;
            if (parity_idx < codeword.size())
                codeword[parity_idx] = parity;
        }
    }
}

std::vector<uint8_t> LDPCEncoder::encode(const std::vector<uint8_t>& input) const {
    z_c_ = find_lifting_size(static_cast<uint32_t>(input.size()));

    // Pad input to multiple of z_c * k_b
    uint32_t K = k_b_ * z_c_;
    std::vector<uint8_t> padded = input;
    while (padded.size() < K)
        padded.push_back(0);

    std::vector<uint8_t> codeword = padded;
    parity_check_encode(codeword, K);
    return codeword;
}

std::vector<uint8_t> LDPCEncoder::rate_match(const std::vector<uint8_t>& encoded,
                                               uint32_t output_length) const {
    // Circular buffer rate matching per 38.212 Section 5.4.2.1
    std::vector<uint8_t> output(output_length);
    uint32_t k0 = 0; // Starting position in circular buffer
    uint32_t j = 0;
    uint32_t k = k0;

    while (j < output_length) {
        output[j] = encoded[k % encoded.size()];
        k++;
        j++;
    }
    return output;
}

} // namespace nr
