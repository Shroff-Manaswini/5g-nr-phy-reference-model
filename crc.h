#pragma once
#include <cstdint>
#include <vector>

namespace nr {

// 3GPP TS 38.212 Section 5.1: CRC polynomials
class CRC {
public:
    enum class Polynomial : uint32_t {
        CRC24A = 0x1864CFB,  // g_CRC24A per 38.212
        CRC24B = 0x1800063,  // g_CRC24B
        CRC24C = 0x1B2B117,  // g_CRC24C
        CRC16  = 0x11021,    // g_CRC16
        CRC6   = 0x61        // g_CRC6
    };

    explicit CRC(Polynomial poly);

    uint32_t compute(const std::vector<uint8_t>& data) const;
    std::vector<uint8_t> append(const std::vector<uint8_t>& data) const;
    bool check(const std::vector<uint8_t>& data_with_crc) const;

    uint32_t crc_length() const { return crc_bits_; }

private:
    uint32_t poly_;
    uint32_t crc_bits_;
    uint32_t mask_;
};

} // namespace nr
