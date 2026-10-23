// DPI-C import declarations for 5G NR PHY reference model co-verification

package nr_dpi_pkg;

    import "DPI-C" function int dpi_ofdm_init(
        input int fft_size, input int num_rb,
        input int numerology, input int mod_order
    );

    import "DPI-C" function int dpi_ofdm_process_symbol(
        input real freq_re[], input real freq_im[],
        input int num_subcarriers, input int symbol_idx,
        output real out_re[], output real out_im[],
        output int out_len
    );

    import "DPI-C" function int dpi_modulate(
        input byte unsigned bits[], input int num_bits,
        input int mod_order,
        output real sym_re[], output real sym_im[],
        output int num_symbols
    );

    import "DPI-C" function int unsigned dpi_crc24a(
        input byte unsigned data[], input int num_bits
    );

    import "DPI-C" function real dpi_get_evm();
    import "DPI-C" function void dpi_cleanup();

    // Helper task: initialize and run modulation verification
    task automatic verify_modulation(
        input byte unsigned bits[],
        input int num_bits,
        input int mod_order,
        output int pass
    );
        real sym_re[];
        real sym_im[];
        int  num_sym;
        sym_re = new[num_bits]; // over-allocate
        sym_im = new[num_bits];

        if (dpi_modulate(bits, num_bits, mod_order, sym_re, sym_im, num_sym) != 0) begin
            $display("ERROR: dpi_modulate failed");
            pass = 0;
            return;
        end
        $display("Modulated %0d bits -> %0d symbols (mod_order=%0d)", num_bits, num_sym, mod_order);
        pass = 1;
    endtask

endpackage
