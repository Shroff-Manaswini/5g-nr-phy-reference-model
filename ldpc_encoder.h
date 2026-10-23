#pragma once
#include "nr_phy_config.h"
#include "crc.h"

namespace nr {

// 3GPP TS 38.212 Section 5.3.2: LDPC base graphs
enum class BaseGraph { BG1, BG2 };

class LDPCEncoder {
public:
    explicit LDPCEncoder(BaseGraph bg = BaseGraph::BG1);

    // Encode transport block bits (after CRC) using LDPC
    std::vector<uint8_t> encode(const std::vector<uint8_t>& input) const;

    // Rate matching with circular buffer
    std::vector<uint8_t> rate_match(const std::vector<uint8_t>& encoded,
                                     uint32_t output_length) const;

    // Select base graph per 38.212 Section 7.2.2
    static BaseGraph select_base_graph(uint32_t tbs, double code_rate);

    // Get systematic bits count
    uint32_t systematic_bits() const;
    uint32_t lifting_size() const { return z_c_; }

private:
    BaseGraph bg_;
    uint32_t n_cols_;   // Number of columns in BG
    uint32_t n_rows_;   // Number of rows in BG (parity)
    uint32_t k_b_;      // Systematic columns
    mutable uint32_t z_c_;      // Lifting size

    uint32_t find_lifting_size(uint32_t k_input) const;
    std::vector<std::vector<int>> get_base_matrix() const;
    void parity_check_encode(std::vector<uint8_t>& codeword, uint32_t info_bits) const;
};

} // namespace nr
