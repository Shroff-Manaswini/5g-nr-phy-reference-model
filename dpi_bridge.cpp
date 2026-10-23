#include "dpi_bridge.h"
#include "../src/nr_phy_config.h"
#include "../src/ofdm_modulator.h"
#include "../src/modulator.h"
#include "../src/crc.h"
#include <memory>
#include <vector>

static std::unique_ptr<nr::OFDMModulator> g_ofdm;
static nr::CarrierConfig g_cfg;
static double g_last_evm = 0.0;

extern "C" {

int dpi_ofdm_init(int fft_size, int num_rb, int numerology, int mod_order) {
    g_cfg.fft_size = static_cast<uint32_t>(fft_size);
    g_cfg.n_rb = static_cast<uint32_t>(num_rb);
    g_cfg.mu = static_cast<nr::Numerology>(numerology);
    g_cfg.mod_order = static_cast<nr::ModulationOrder>(mod_order);
    g_ofdm = std::make_unique<nr::OFDMModulator>(g_cfg);
    return 0;
}

int dpi_ofdm_process_symbol(const double* freq_re, const double* freq_im,
                             int num_subcarriers, int symbol_idx,
                             double* out_re, double* out_im, int* out_len) {
    if (!g_ofdm) return -1;

    std::vector<nr::Complex> freq_data(num_subcarriers);
    for (int i = 0; i < num_subcarriers; ++i)
        freq_data[i] = nr::Complex(freq_re[i], freq_im[i]);

    auto iq = g_ofdm->modulate_symbol(freq_data, static_cast<uint32_t>(symbol_idx));
    *out_len = static_cast<int>(iq.size());

    for (size_t i = 0; i < iq.size(); ++i) {
        out_re[i] = iq[i].real();
        out_im[i] = iq[i].imag();
    }
    return 0;
}

int dpi_modulate(const unsigned char* bits, int num_bits, int mod_order,
                  double* sym_re, double* sym_im, int* num_symbols) {
    std::vector<uint8_t> bit_vec(bits, bits + num_bits);
    auto symbols = nr::Modulator::modulate(bit_vec, static_cast<nr::ModulationOrder>(mod_order));
    *num_symbols = static_cast<int>(symbols.size());

    for (size_t i = 0; i < symbols.size(); ++i) {
        sym_re[i] = symbols[i].real();
        sym_im[i] = symbols[i].imag();
    }
    return 0;
}

unsigned int dpi_crc24a(const unsigned char* data, int num_bits) {
    nr::CRC crc(nr::CRC::Polynomial::CRC24A);
    std::vector<uint8_t> bits(data, data + num_bits);
    return crc.compute(bits);
}

double dpi_get_evm(void) {
    return g_last_evm;
}

void dpi_cleanup(void) {
    g_ofdm.reset();
}

} // extern "C"
