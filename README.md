# 5G NR Physical Layer Reference Model

A C/C++17 golden reference model implementing the 3GPP TS 38.211/38.212
physical layer downlink transmitter processing chain for RTL co-verification.

## Architecture

```
 +----------+     +-------+     +----------+     +-----------+
 | Transport |---->|  CRC  |---->|   LDPC   |---->|   Rate    |
 |   Block   |     | 38.212|     |  Encode  |     |  Matching |
 |  (data)   |     | Sec5.1|     | Sec5.3.2 |     | Sec5.4.2  |
 +----------+     +-------+     +----------+     +-----------+
                                                       |
                                                       v
 +----------+     +----------+     +----------+     +----------+
 |    IQ    |<----|   OFDM   |<----|  Resource |<----|Modulation|
 | Samples  |     | Modulate |     |  Mapping  |     |  Mapper  |
 |  (.dat)  |     | 38.211   |     | 38.211   |     | 38.211   |
 +----------+     | Sec5.3   |     | Sec7.4   |     | Sec5.1   |
                  +----------+     +----------+     +----------+
```

## Features

- **OFDM Modulator**: IFFT-based with cyclic prefix insertion and raised-cosine
  windowing per 3GPP TS 38.211 Section 5.3
- **LDPC Encoder**: Base Graph 1 and 2 with automatic selection per
  3GPP TS 38.212 Section 5.3.2, circular buffer rate matching
- **Modulation Mapper**: BPSK, QPSK, 16QAM, 64QAM, 256QAM constellation
  mapping per 3GPP TS 38.211 Tables 5.1-1 through 5.1-5
- **Resource Grid Mapper**: Data and DMRS placement with Type 1/Type 2
  DMRS patterns per 3GPP TS 38.211 Section 7.4.1.1
- **CRC Engine**: CRC24A, CRC24B, CRC24C, CRC16, CRC6 per
  3GPP TS 38.212 Section 5.1
- **FFT Engine**: Radix-2 Cooley-Tukey, sizes 4 to 4096
- **SystemC TLM Wrapper**: Cycle-accurate Q16.15 fixed-point interface for
  SystemC-based co-simulation
- **DPI-C Bridge**: Direct call interface for UVM/SystemVerilog testbenches

## Directory Structure

```
5g_nr_phy_model/
+-- CMakeLists.txt          # Build system
+-- README.md               # This file
+-- src/                    # Core C++ model
|   +-- nr_phy_config.h     # Configuration and types
|   +-- fft.h/cpp           # FFT engine
|   +-- modulator.h/cpp     # Modulation mapper
|   +-- resource_mapper.h/cpp # Resource grid and DMRS
|   +-- ofdm_modulator.h/cpp  # OFDM modulator
|   +-- ldpc_encoder.h/cpp  # LDPC encoder + rate matching
|   +-- crc.h/cpp           # CRC engine
|   +-- main.cpp            # Full chain executable
+-- systemc/                # SystemC co-verification
|   +-- ofdm_sc_wrapper.h/cpp # SC_MODULE wrapper
|   +-- sc_main.cpp         # SystemC testbench
+-- sv_dpi/                 # SystemVerilog DPI-C bridge
|   +-- dpi_bridge.h/cpp    # C-callable DPI functions
|   +-- dpi_bridge.sv       # SV package with DPI imports
|   +-- tb_top.sv           # SV testbench
+-- test/                   # Unit and integration tests
|   +-- test_fft.cpp        # FFT verification
|   +-- test_modulator.cpp  # Modulator verification
|   +-- test_ofdm.cpp       # OFDM integration tests
|   +-- test_ldpc.cpp       # LDPC and CRC tests
+-- scripts/                # Python utilities
|   +-- compare_results.py  # Golden vs RTL comparison
|   +-- generate_test_vectors.py # Test vector generation
+-- docs/                   # Documentation
    +-- architecture.md     # Detailed architecture description
```

## Build Instructions

### Prerequisites

- C++17 compiler (GCC 7+, Clang 5+, MSVC 2019+)
- CMake 3.16+
- (Optional) SystemC 2.3+ for co-simulation
- (Optional) Python 3.8+ with matplotlib for analysis scripts

### Build

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

### On Windows with MSVC

```powershell
mkdir build; cd build
cmake .. -G "Visual Studio 16 2019"
cmake --build . --config Release
```

## Running Tests

```bash
cd build

# Run all tests via CTest
ctest --output-on-failure

# Run individual test suites
./test_fft
./test_modulator
./test_ofdm
./test_ldpc
```

## Running the Full Chain

```bash
cd build

# Default: 20 MHz, mu=1 (30 kHz SCS), 64QAM
./nr_phy_sim

# Custom configuration
./nr_phy_sim --bw 40 --mu 1 --mod 256qam --output my_iq.dat --seed 123

# Available options
./nr_phy_sim --help
```

**Output:**
- Console: configuration summary, chain statistics, round-trip EVM
- Binary: IQ sample file (interleaved double-precision real/imag)

## Co-Verification Methodology

### DPI-C Bridge (UVM Co-Simulation)

Build the shared library and link with your simulator:

```bash
# The nr_dpi shared library is built automatically
# Link with your SystemVerilog simulator:
# VCS:    vcs -sverilog -LDFLAGS "-L./build -lnr_dpi" sv_dpi/dpi_bridge.sv sv_dpi/tb_top.sv
# Questa: vsim -sv_lib ./build/libnr_dpi tb_top
```

The DPI bridge enables the RTL testbench to:
1. Initialize the C++ model with matching configuration
2. Process symbols through the golden reference
3. Compare RTL output against golden output sample-by-sample
4. Compute EVM and report PASS/FAIL

### SystemC Co-Simulation

```bash
# Build with SystemC (requires SystemC installation)
cmake .. -DSystemCLanguage_DIR=/path/to/systemc/lib/cmake/SystemCLanguage
cmake --build .
./sc_sim
```

### Golden vs RTL Comparison

```bash
# Generate golden IQ data
./nr_phy_sim --output golden.dat

# After RTL simulation produces rtl_output.dat:
python scripts/compare_results.py --golden golden.dat --rtl rtl_output.dat --evm-threshold 5.0
```

### Test Vector Generation

```bash
# Generate hex test vectors for $readmemh
python scripts/generate_test_vectors.py --num-symbols 1024 --modulation qpsk --output-dir test_vectors/
```

## 3GPP Specification References

| Specification | Title | Sections Used |
|--------------|-------|---------------|
| TS 38.211 | Physical channels and modulation | 4.2 (numerology), 5.1 (modulation), 5.3 (OFDM), 7.4.1.1 (DMRS) |
| TS 38.212 | Multiplexing and channel coding | 5.1 (CRC), 5.3.2 (LDPC), 5.4.2 (rate matching), 7.2.2 (BG selection) |

## License

MIT License

Copyright (c) 2024

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
