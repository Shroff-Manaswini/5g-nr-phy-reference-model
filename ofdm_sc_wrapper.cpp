#include "ofdm_sc_wrapper.h"

OFDMWrapper::OFDMWrapper(sc_module_name name, const nr::CarrierConfig& cfg)
    : sc_module(name), cfg_(cfg), input_count_(0), sym_count_(0)
{
    modulator_ = std::make_unique<nr::OFDMModulator>(cfg_);
    input_buffer_.resize(cfg_.fft_size, nr::Complex(0.0, 0.0));

    SC_THREAD(process_thread);
    sensitive << clk.pos();
    dont_initialize();

    SC_METHOD(reset_method);
    sensitive << rst_n.neg();
    dont_initialize();
}

double OFDMWrapper::fixed_to_double(sc_bv<32> val) const {
    int32_t ival = val.to_int();
    return static_cast<double>(ival) / (1 << 15);  // Q16.15 format
}

sc_bv<32> OFDMWrapper::double_to_fixed(double val) const {
    int32_t ival = static_cast<int32_t>(val * (1 << 15));
    return sc_bv<32>(ival);
}

void OFDMWrapper::reset_method() {
    output_valid.write(false);
    output_iq_re.write(sc_bv<32>(0));
    output_iq_im.write(sc_bv<32>(0));
    output_ready.write(true);
    input_count_ = 0;
    std::fill(input_buffer_.begin(), input_buffer_.end(), nr::Complex(0.0, 0.0));
}

void OFDMWrapper::process_thread() {
    while (true) {
        wait(); // Wait for clock edge

        if (!rst_n.read()) {
            input_count_ = 0;
            output_valid.write(false);
            output_ready.write(true);
            continue;
        }

        // Collect input frequency-domain samples
        if (input_valid.read() && input_count_ < cfg_.fft_size) {
            double re = fixed_to_double(input_data_re.read());
            double im = fixed_to_double(input_data_im.read());
            input_buffer_[input_count_] = nr::Complex(re, im);
            input_count_++;
        }

        // When full symbol collected, process OFDM modulation
        if (input_count_ >= cfg_.num_subcarriers()) {
            output_ready.write(false);
            uint32_t sym_idx = symbol_index.read();
            auto iq_out = modulator_->modulate_symbol(input_buffer_, sym_idx);

            // Output IQ samples one per clock
            for (const auto& sample : iq_out) {
                output_valid.write(true);
                output_iq_re.write(double_to_fixed(sample.real()));
                output_iq_im.write(double_to_fixed(sample.imag()));
                wait();
            }

            output_valid.write(false);
            output_ready.write(true);
            input_count_ = 0;
            std::fill(input_buffer_.begin(), input_buffer_.end(), nr::Complex(0.0, 0.0));
            sym_count_++;
        }
    }
}
