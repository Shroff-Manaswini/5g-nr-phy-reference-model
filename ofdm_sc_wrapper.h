#pragma once
#include <systemc.h>
#include "../src/ofdm_modulator.h"
#include "../src/resource_mapper.h"

// SystemC TLM wrapper for OFDM modulator
// Provides cycle-accurate interface for co-verification with RTL

SC_MODULE(OFDMWrapper) {
    // Ports
    sc_in<bool>         clk;
    sc_in<bool>         rst_n;
    sc_in<bool>         input_valid;
    sc_in<sc_bv<32>>    input_data_re;  // Fixed-point real
    sc_in<sc_bv<32>>    input_data_im;  // Fixed-point imag
    sc_in<sc_uint<4>>   symbol_index;

    sc_out<bool>        output_valid;
    sc_out<sc_bv<32>>   output_iq_re;
    sc_out<sc_bv<32>>   output_iq_im;
    sc_out<bool>        output_ready;

    // Constructor
    SC_HAS_PROCESS(OFDMWrapper);
    OFDMWrapper(sc_module_name name, const nr::CarrierConfig& cfg);

    // Processes
    void process_thread();
    void reset_method();

    // Statistics
    uint64_t symbols_processed() const { return sym_count_; }

private:
    nr::CarrierConfig cfg_;
    std::unique_ptr<nr::OFDMModulator> modulator_;
    std::vector<nr::Complex> input_buffer_;
    uint32_t input_count_;
    uint64_t sym_count_;

    double fixed_to_double(sc_bv<32> val) const;
    sc_bv<32> double_to_fixed(double val) const;
};
