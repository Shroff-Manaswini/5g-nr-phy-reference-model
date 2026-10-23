#pragma once
#include "nr_phy_config.h"

namespace nr {

// 3GPP TS 38.211 Section 7.4.1.1: DMRS configuration
enum class DMRSType { TYPE1, TYPE2 };

class ResourceGrid {
public:
    ResourceGrid(uint32_t num_symbols, uint32_t num_subcarriers);

    void set(uint32_t symbol, uint32_t subcarrier, Complex value);
    Complex get(uint32_t symbol, uint32_t subcarrier) const;
    void clear();

    uint32_t num_symbols() const { return num_symbols_; }
    uint32_t num_subcarriers() const { return num_sc_; }

    // Get all subcarriers for one OFDM symbol
    std::vector<Complex> get_symbol(uint32_t symbol_idx) const;

private:
    uint32_t num_symbols_;
    uint32_t num_sc_;
    std::vector<std::vector<Complex>> grid_;  // [symbol][subcarrier]
};

class ResourceMapper {
public:
    explicit ResourceMapper(const CarrierConfig& cfg);

    // Map modulated data symbols to resource grid
    ResourceGrid map(const std::vector<Complex>& data_symbols, const SlotConfig& slot) const;

    // Insert DMRS symbols per 3GPP TS 38.211 Section 7.4.1.1
    void insert_dmrs(ResourceGrid& grid, DMRSType type, const SlotConfig& slot) const;

    // Extract data symbols from grid (for verification)
    std::vector<Complex> extract_data(const ResourceGrid& grid) const;

private:
    CarrierConfig cfg_;
    std::vector<uint32_t> dmrs_symbol_positions() const;
    std::vector<Complex> generate_dmrs_sequence(uint32_t length, uint16_t n_id, uint8_t slot) const;
};

} // namespace nr
