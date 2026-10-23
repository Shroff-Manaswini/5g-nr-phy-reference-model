#include <systemc.h>
#include "ofdm_sc_wrapper.h"
#include "../src/modulator.h"
#include "../src/resource_mapper.h"
#include <iostream>
#include <random>
#include <cmath>

int sc_main(int argc, char* argv[]) {
    // Configuration
    nr::CarrierConfig cfg;
    cfg.mu = nr::Numerology::MU_1;
    cfg.bw_mhz = 20;
    cfg.fft_size = 1024;
    cfg.n_rb = 51;
    cfg.mod_order = nr::ModulationOrder::QPSK;

    // Signals
    sc_clock clk("clk", 10, SC_NS);
    sc_signal<bool> rst_n;
    sc_signal<bool> input_valid;
    sc_signal<sc_bv<32>> input_data_re, input_data_im;
    sc_signal<sc_uint<4>> symbol_index;
    sc_signal<bool> output_valid;
    sc_signal<sc_bv<32>> output_iq_re, output_iq_im;
    sc_signal<bool> output_ready;

    // DUT
    OFDMWrapper dut("ofdm_dut", cfg);
    dut.clk(clk);
    dut.rst_n(rst_n);
    dut.input_valid(input_valid);
    dut.input_data_re(input_data_re);
    dut.input_data_im(input_data_im);
    dut.symbol_index(symbol_index);
    dut.output_valid(output_valid);
    dut.output_iq_re(output_iq_re);
    dut.output_iq_im(output_iq_im);
    dut.output_ready(output_ready);

    // Generate test data using standalone C++ model
    std::mt19937 rng(42);
    uint32_t num_bits = cfg.num_subcarriers() * nr::Modulator::bits_per_symbol(cfg.mod_order);
    std::vector<uint8_t> bits(num_bits);
    for (auto& b : bits) b = rng() & 1;
    auto symbols = nr::Modulator::modulate(bits, cfg.mod_order);

    // Get golden reference from C++ model
    nr::OFDMModulator ref_mod(cfg);
    std::vector<nr::Complex> freq_data(cfg.fft_size, nr::Complex(0.0, 0.0));
    for (size_t i = 0; i < std::min(symbols.size(), static_cast<size_t>(cfg.num_subcarriers())); ++i)
        freq_data[i] = symbols[i];
    auto golden_iq = ref_mod.modulate_symbol(freq_data, 0);

    // Simulate
    std::cout << "=== SystemC Co-Verification ===" << std::endl;
    std::cout << "FFT size: " << cfg.fft_size << std::endl;
    std::cout << "Subcarriers: " << cfg.num_subcarriers() << std::endl;

    // Reset phase
    rst_n.write(false);
    input_valid.write(false);
    sc_start(100, SC_NS);
    rst_n.write(true);
    sc_start(20, SC_NS);

    // Feed input data
    symbol_index.write(0);
    for (uint32_t i = 0; i < cfg.num_subcarriers(); ++i) {
        input_valid.write(true);
        int32_t re_fixed = static_cast<int32_t>(freq_data[i].real() * (1 << 15));
        int32_t im_fixed = static_cast<int32_t>(freq_data[i].imag() * (1 << 15));
        input_data_re.write(sc_bv<32>(re_fixed));
        input_data_im.write(sc_bv<32>(im_fixed));
        sc_start(10, SC_NS);
    }
    input_valid.write(false);

    // Collect output and compare
    std::vector<nr::Complex> sc_output;
    int timeout = 0;
    while (sc_output.size() < golden_iq.size() && timeout < 100000) {
        sc_start(10, SC_NS);
        if (output_valid.read()) {
            int32_t re = output_iq_re.read().to_int();
            int32_t im = output_iq_im.read().to_int();
            sc_output.emplace_back(
                static_cast<double>(re) / (1 << 15),
                static_cast<double>(im) / (1 << 15)
            );
        }
        timeout++;
    }

    // Compare
    if (sc_output.size() == golden_iq.size()) {
        double evm = nr::OFDMModulator::compute_evm(golden_iq, sc_output);
        std::cout << "Output samples: " << sc_output.size() << std::endl;
        std::cout << "EVM: " << evm << " %" << std::endl;
        if (evm < 1.0) {
            std::cout << "*** PASS: EVM within tolerance ***" << std::endl;
        } else {
            std::cout << "*** FAIL: EVM exceeds threshold ***" << std::endl;
        }
    } else {
        std::cout << "*** FAIL: Output size mismatch (got " << sc_output.size()
                  << ", expected " << golden_iq.size() << ") ***" << std::endl;
    }

    return 0;
}
