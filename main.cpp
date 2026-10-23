#include "nr_phy_config.h"
#include "fft.h"
#include "modulator.h"
#include "resource_mapper.h"
#include "ofdm_modulator.h"
#include "ldpc_encoder.h"
#include "crc.h"
#include <iostream>
#include <fstream>
#include <random>
#include <iomanip>
#include <cstring>

using namespace nr;

void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [options]\n"
              << "  --bw <MHz>     Bandwidth (5,10,20,40) [default: 20]\n"
              << "  --mu <0-3>     Numerology [default: 1]\n"
              << "  --mod <mod>    Modulation (bpsk,qpsk,16qam,64qam,256qam) [default: 64qam]\n"
              << "  --output <f>   Output IQ file [default: iq_output.dat]\n"
              << "  --seed <n>     Random seed [default: 42]\n";
}

ModulationOrder parse_modulation(const std::string& s) {
    if (s == "bpsk")   return ModulationOrder::BPSK;
    if (s == "qpsk")   return ModulationOrder::QPSK;
    if (s == "16qam")  return ModulationOrder::QAM16;
    if (s == "64qam")  return ModulationOrder::QAM64;
    if (s == "256qam") return ModulationOrder::QAM256;
    throw std::invalid_argument("Unknown modulation: " + s);
}

int main(int argc, char* argv[]) {
    // Defaults
    uint32_t bw_mhz = 20;
    Numerology mu = Numerology::MU_1;
    ModulationOrder mod = ModulationOrder::QAM64;
    std::string output_file = "iq_output.dat";
    uint32_t seed = 42;

    // Parse args
    for (int i = 1; i < argc; i += 2) {
        if (std::strcmp(argv[i], "--bw") == 0)     bw_mhz = std::stoi(argv[i+1]);
        else if (std::strcmp(argv[i], "--mu") == 0) mu = static_cast<Numerology>(std::stoi(argv[i+1]));
        else if (std::strcmp(argv[i], "--mod") == 0) mod = parse_modulation(argv[i+1]);
        else if (std::strcmp(argv[i], "--output") == 0) output_file = argv[i+1];
        else if (std::strcmp(argv[i], "--seed") == 0) seed = std::stoi(argv[i+1]);
        else if (std::strcmp(argv[i], "--help") == 0) { print_usage(argv[0]); return 0; }
    }

    // Configure carrier
    CarrierConfig cfg;
    cfg.mu = mu;
    cfg.bw_mhz = bw_mhz;
    cfg.mod_order = mod;
    cfg.fft_size = fft_size_for_bw(bw_mhz, mu);
    cfg.n_rb = (bw_mhz * 1000000 / subcarrier_spacing(mu)) / N_SC_RB;

    std::cout << "=== 5G NR PHY Reference Model ===" << std::endl;
    std::cout << "Bandwidth:   " << bw_mhz << " MHz" << std::endl;
    std::cout << "Numerology:  mu=" << static_cast<int>(mu) << " (SCS=" << cfg.scs()/1000 << " kHz)" << std::endl;
    std::cout << "FFT size:    " << cfg.fft_size << std::endl;
    std::cout << "RBs:         " << cfg.n_rb << std::endl;
    std::cout << "Subcarriers: " << cfg.num_subcarriers() << std::endl;
    std::cout << "Modulation:  " << Modulator::bits_per_symbol(mod) << "-bit" << std::endl;

    // Generate random transport block
    std::mt19937 rng(seed);
    uint32_t bps = Modulator::bits_per_symbol(mod);
    uint32_t num_data_re = cfg.num_subcarriers() * cfg.num_symbols() * 3 / 4; // ~75% data REs
    uint32_t num_bits = num_data_re * bps;

    std::vector<uint8_t> tb_bits(num_bits);
    for (auto& b : tb_bits) b = rng() & 1;
    std::cout << "TB bits:     " << num_bits << std::endl;

    // CRC attachment
    CRC crc24a(CRC::Polynomial::CRC24A);
    auto tb_with_crc = crc24a.append(tb_bits);
    std::cout << "After CRC:   " << tb_with_crc.size() << " bits" << std::endl;

    // LDPC encode
    auto bg = LDPCEncoder::select_base_graph(static_cast<uint32_t>(tb_bits.size()), 0.5);
    LDPCEncoder ldpc(bg);
    auto encoded = ldpc.encode(tb_with_crc);
    auto rate_matched = ldpc.rate_match(encoded, num_bits);
    std::cout << "Encoded:     " << encoded.size() << " bits" << std::endl;
    std::cout << "Rate-matched:" << rate_matched.size() << " bits" << std::endl;

    // Modulate
    auto symbols = Modulator::modulate(rate_matched, mod);
    std::cout << "Symbols:     " << symbols.size() << std::endl;

    // Resource mapping
    SlotConfig slot{0, 0, 0};
    ResourceMapper mapper(cfg);
    auto grid = mapper.map(symbols, slot);

    // OFDM modulation
    OFDMModulator ofdm(cfg);
    auto iq_samples = ofdm.modulate_slot(grid);
    std::cout << "IQ samples:  " << iq_samples.size() << std::endl;

    // Verify round-trip (demod a symbol)
    FFT fft(cfg.fft_size);
    auto sym0_freq = grid.get_symbol(0);
    auto sym0_time = ofdm.modulate_symbol(sym0_freq, 0);
    // Strip CP for round-trip
    uint32_t cp_len = ofdm.get_cp_length(0);
    std::vector<Complex> sym0_no_cp(sym0_time.begin() + cp_len, sym0_time.end());
    auto recovered_freq = fft.forward(sym0_no_cp);
    double evm = OFDMModulator::compute_evm(
        std::vector<Complex>(sym0_freq.begin(), sym0_freq.begin() + std::min(sym0_freq.size(), recovered_freq.size())),
        std::vector<Complex>(recovered_freq.begin(), recovered_freq.begin() + std::min(sym0_freq.size(), recovered_freq.size()))
    );
    std::cout << "\n=== Verification ===" << std::endl;
    std::cout << "Symbol 0 round-trip EVM: " << std::fixed << std::setprecision(4) << evm << " %" << std::endl;

    // Write IQ output
    std::ofstream out(output_file, std::ios::binary);
    for (const auto& s : iq_samples) {
        double re = s.real(), im = s.imag();
        out.write(reinterpret_cast<const char*>(&re), sizeof(double));
        out.write(reinterpret_cast<const char*>(&im), sizeof(double));
    }
    out.close();
    std::cout << "IQ written to: " << output_file << std::endl;

    return 0;
}
