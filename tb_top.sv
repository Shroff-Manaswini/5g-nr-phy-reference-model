`timescale 1ns/1ps

module tb_top;

    import nr_dpi_pkg::*;

    int result;

    initial begin
        $display("=== 5G NR PHY DPI-C Co-Verification ===");

        // Initialize OFDM modulator: 1024-FFT, 51 RBs, mu=1, 64QAM
        result = dpi_ofdm_init(1024, 51, 1, 6);
        if (result != 0) begin
            $display("FAIL: dpi_ofdm_init returned %0d", result);
            $finish;
        end
        $display("OFDM modulator initialized");

        // Test modulation
        begin
            byte unsigned test_bits[];
            real sym_re[], sym_im[];
            int num_sym;
            int pass;

            // QPSK test: 100 bits
            test_bits = new[100];
            foreach (test_bits[i]) test_bits[i] = $urandom_range(0, 1);

            verify_modulation(test_bits, 100, 2, pass);
            if (pass) $display("PASS: QPSK modulation");
            else      $display("FAIL: QPSK modulation");

            // 64QAM test: 120 bits (must be multiple of 6)
            test_bits = new[120];
            foreach (test_bits[i]) test_bits[i] = $urandom_range(0, 1);

            verify_modulation(test_bits, 120, 6, pass);
            if (pass) $display("PASS: 64QAM modulation");
            else      $display("FAIL: 64QAM modulation");
        end

        // Test CRC
        begin
            byte unsigned crc_data[];
            int unsigned crc_val;
            crc_data = new[24];
            foreach (crc_data[i]) crc_data[i] = (i % 2);
            crc_val = dpi_crc24a(crc_data, 24);
            $display("CRC24A = 0x%06h", crc_val);
        end

        // Test OFDM symbol processing
        begin
            real freq_re[], freq_im[];
            real out_re[], out_im[];
            int out_len;
            int num_sc = 612; // 51 RBs * 12

            freq_re = new[num_sc];
            freq_im = new[num_sc];
            out_re = new[2048]; // max output size
            out_im = new[2048];

            foreach (freq_re[i]) begin
                freq_re[i] = 0.707 * (($urandom_range(0,1)) ? 1.0 : -1.0);
                freq_im[i] = 0.707 * (($urandom_range(0,1)) ? 1.0 : -1.0);
            end

            result = dpi_ofdm_process_symbol(freq_re, freq_im, num_sc, 0, out_re, out_im, out_len);
            if (result == 0)
                $display("PASS: OFDM symbol processed, %0d output samples", out_len);
            else
                $display("FAIL: OFDM symbol processing error");
        end

        // Cleanup
        dpi_cleanup();
        $display("=== Co-Verification Complete ===");
        $finish;
    end

endmodule
