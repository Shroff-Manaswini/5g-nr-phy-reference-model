#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Initialize OFDM modulator with given configuration
int dpi_ofdm_init(int fft_size, int num_rb, int numerology, int mod_order);

// Process one OFDM symbol: input freq-domain, output time-domain IQ
int dpi_ofdm_process_symbol(const double* freq_re, const double* freq_im,
                             int num_subcarriers, int symbol_idx,
                             double* out_re, double* out_im, int* out_len);

// Modulate bits to complex symbols
int dpi_modulate(const unsigned char* bits, int num_bits, int mod_order,
                  double* sym_re, double* sym_im, int* num_symbols);

// Compute CRC
unsigned int dpi_crc24a(const unsigned char* data, int num_bits);

// Get EVM of last processed symbol
double dpi_get_evm(void);

// Cleanup resources
void dpi_cleanup(void);

#ifdef __cplusplus
}
#endif
