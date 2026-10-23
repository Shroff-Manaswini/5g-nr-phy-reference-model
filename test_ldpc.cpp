#include "../src/ldpc_encoder.h"
#include "../src/crc.h"
#include <cassert>
#include <iostream>
#include <random>

using namespace nr;

void test_base_graph_selection() {
    assert(LDPCEncoder::select_base_graph(200, 0.5)  == BaseGraph::BG2);
    assert(LDPCEncoder::select_base_graph(4000, 0.8) == BaseGraph::BG1);
    assert(LDPCEncoder::select_base_graph(3000, 0.5) == BaseGraph::BG2);
    assert(LDPCEncoder::select_base_graph(5000, 0.2) == BaseGraph::BG2);
    std::cout << "PASS: base graph selection" << std::endl;
}

void test_crc_attachment() {
    CRC crc(CRC::Polynomial::CRC24A);
    std::vector<uint8_t> data = {1, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1, 1};
    auto with_crc = crc.append(data);
    assert(with_crc.size() == data.size() + 24);
    // Verify CRC check passes
    assert(crc.check(with_crc));
    std::cout << "PASS: CRC24A attachment and check" << std::endl;
}

void test_systematic_bits_preserved() {
    LDPCEncoder enc(BaseGraph::BG1);
    std::mt19937 rng(42);
    std::vector<uint8_t> input(100);
    for (auto& b : input) b = rng() & 1;

    auto encoded = enc.encode(input);
    // First K bits should contain systematic (input) bits
    for (size_t i = 0; i < input.size(); ++i)
        assert(encoded[i] == input[i]);
    std::cout << "PASS: systematic bits preserved" << std::endl;
}

void test_encoding_produces_parity() {
    LDPCEncoder enc(BaseGraph::BG1);
    std::vector<uint8_t> input(200, 0);
    input[0] = 1;
    auto encoded = enc.encode(input);
    assert(encoded.size() > input.size());

    // Parity bits should not all be zero
    bool has_parity = false;
    for (size_t i = enc.systematic_bits(); i < encoded.size(); ++i) {
        if (encoded[i] != 0) { has_parity = true; break; }
    }
    assert(has_parity);
    std::cout << "PASS: LDPC produces parity bits" << std::endl;
}

void test_rate_matching() {
    LDPCEncoder enc(BaseGraph::BG2);
    std::vector<uint8_t> input(50);
    for (size_t i = 0; i < input.size(); ++i) input[i] = i % 2;

    auto encoded = enc.encode(input);
    auto rm_short = enc.rate_match(encoded, 100);
    auto rm_long  = enc.rate_match(encoded, static_cast<uint32_t>(encoded.size()) * 2);

    assert(rm_short.size() == 100);
    assert(rm_long.size() == encoded.size() * 2);
    std::cout << "PASS: rate matching output sizes" << std::endl;
}

int main() {
    std::cout << "=== LDPC Encoder Unit Tests ===" << std::endl;
    test_base_graph_selection();
    test_crc_attachment();
    test_systematic_bits_preserved();
    test_encoding_produces_parity();
    test_rate_matching();
    std::cout << "All LDPC tests passed!" << std::endl;
    return 0;
}
