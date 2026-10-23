#include "crc.h"
#include <cmath>

namespace nr {

CRC::CRC(Polynomial poly) : poly_(static_cast<uint32_t>(poly)) {
    // Determine CRC length from polynomial degree
    uint32_t p = poly_;
    crc_bits_ = 0;
    while (p > 1) { p >>= 1; crc_bits_++; }
    mask_ = (1u << crc_bits_) - 1;
}

uint32_t CRC::compute(const std::vector<uint8_t>& data) const {
    uint32_t crc = 0;
    for (uint8_t bit : data) {
        crc ^= (static_cast<uint32_t>(bit & 1) << (crc_bits_ - 1));
        if (crc & (1u << (crc_bits_ - 1)))
            crc = ((crc << 1) ^ poly_) & ((1u << crc_bits_) | mask_);
        else
            crc = (crc << 1) & ((1u << crc_bits_) | mask_);
    }
    // Final mask
    return crc & mask_;
}

std::vector<uint8_t> CRC::append(const std::vector<uint8_t>& data) const {
    // Append crc_bits_ zeros, compute CRC
    std::vector<uint8_t> padded = data;
    for (uint32_t i = 0; i < crc_bits_; ++i)
        padded.push_back(0);

    uint32_t crc_val = compute(padded);

    // Append CRC bits MSB first
    std::vector<uint8_t> result = data;
    for (int i = static_cast<int>(crc_bits_) - 1; i >= 0; --i)
        result.push_back((crc_val >> i) & 1);

    return result;
}

bool CRC::check(const std::vector<uint8_t>& data_with_crc) const {
    return compute(data_with_crc) == 0;
}

} // namespace nr
