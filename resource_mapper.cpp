#include "resource_mapper.h"
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace nr {

ResourceGrid::ResourceGrid(uint32_t num_symbols, uint32_t num_subcarriers)
    : num_symbols_(num_symbols), num_sc_(num_subcarriers),
      grid_(num_symbols, std::vector<Complex>(num_subcarriers, Complex(0.0, 0.0))) {}

void ResourceGrid::set(uint32_t symbol, uint32_t subcarrier, Complex value) {
    grid_.at(symbol).at(subcarrier) = value;
}

Complex ResourceGrid::get(uint32_t symbol, uint32_t subcarrier) const {
    return grid_.at(symbol).at(subcarrier);
}

void ResourceGrid::clear() {
    for (auto& sym : grid_)
        std::fill(sym.begin(), sym.end(), Complex(0.0, 0.0));
}

std::vector<Complex> ResourceGrid::get_symbol(uint32_t symbol_idx) const {
    return grid_.at(symbol_idx);
}

ResourceMapper::ResourceMapper(const CarrierConfig& cfg) : cfg_(cfg) {}

std::vector<uint32_t> ResourceMapper::dmrs_symbol_positions() const {
    // Single-symbol DMRS in symbols 2 and 11 for normal CP
    return {2, 11};
}

std::vector<Complex> ResourceMapper::generate_dmrs_sequence(uint32_t length, uint16_t n_id, uint8_t slot) const {
    // Simplified Gold sequence-based DMRS per 38.211 Section 7.4.1.1.1
    std::vector<Complex> seq(length);
    uint32_t c_init = ((slot + 1) * (2 * n_id + 1) * 512 + n_id) & 0x7FFFFFFF;
    uint32_t x1 = 1, x2 = c_init;
    // Skip first 1600 samples as per spec
    for (int n = 0; n < 1600; ++n) {
        x1 = ((x1 >> 3) ^ x1) & 1 ? (x1 >> 1) | (1u << 30) : (x1 >> 1);
        x2 = ((x2 >> 3) ^ (x2 >> 2) ^ (x2 >> 1) ^ x2) & 1 ? (x2 >> 1) | (1u << 30) : (x2 >> 1);
    }
    double scale = 1.0 / std::sqrt(2.0);
    for (uint32_t i = 0; i < length; ++i) {
        uint8_t c_re = ((x1 >> i) ^ (x2 >> i)) & 1;
        uint8_t c_im = ((x1 >> (i + length)) ^ (x2 >> (i + length))) & 1;
        seq[i] = Complex(scale * (1 - 2.0 * c_re), scale * (1 - 2.0 * c_im));
    }
    return seq;
}

void ResourceMapper::insert_dmrs(ResourceGrid& grid, DMRSType type, const SlotConfig& slot) const {
    auto positions = dmrs_symbol_positions();
    uint32_t n_sc = cfg_.num_subcarriers();
    auto dmrs_seq = generate_dmrs_sequence(n_sc / 2, 0, slot.slot_number);

    for (uint32_t sym : positions) {
        uint32_t dmrs_idx = 0;
        for (uint32_t sc = 0; sc < n_sc && dmrs_idx < dmrs_seq.size(); sc += 2) {
            // Type 1: DMRS on even subcarriers
            if (type == DMRSType::TYPE1) {
                grid.set(sym, sc, dmrs_seq[dmrs_idx++]);
            } else {
                // Type 2: DMRS in groups of 2
                if ((sc / 2) % 3 < 2) {
                    grid.set(sym, sc, dmrs_seq[dmrs_idx++]);
                }
            }
        }
    }
}

ResourceGrid ResourceMapper::map(const std::vector<Complex>& data_symbols, const SlotConfig& slot) const {
    uint32_t n_sym = cfg_.num_symbols();
    uint32_t n_sc  = cfg_.num_subcarriers();
    ResourceGrid grid(n_sym, n_sc);

    // Insert DMRS first
    insert_dmrs(grid, DMRSType::TYPE1, slot);

    auto dmrs_positions = dmrs_symbol_positions();
    size_t data_idx = 0;

    for (uint32_t sym = 0; sym < n_sym && data_idx < data_symbols.size(); ++sym) {
        bool is_dmrs = false;
        for (auto dp : dmrs_positions) { if (sym == dp) { is_dmrs = true; break; } }

        for (uint32_t sc = 0; sc < n_sc && data_idx < data_symbols.size(); ++sc) {
            if (is_dmrs && sc % 2 == 0) continue; // Skip DMRS subcarriers
            grid.set(sym, sc, data_symbols[data_idx++]);
        }
    }
    return grid;
}

std::vector<Complex> ResourceMapper::extract_data(const ResourceGrid& grid) const {
    std::vector<Complex> data;
    auto dmrs_positions = dmrs_symbol_positions();

    for (uint32_t sym = 0; sym < grid.num_symbols(); ++sym) {
        bool is_dmrs = false;
        for (auto dp : dmrs_positions) { if (sym == dp) { is_dmrs = true; break; } }

        for (uint32_t sc = 0; sc < grid.num_subcarriers(); ++sc) {
            if (is_dmrs && sc % 2 == 0) continue;
            Complex val = grid.get(sym, sc);
            if (std::abs(val) > 1e-10) data.push_back(val);
        }
    }
    return data;
}

} // namespace nr
