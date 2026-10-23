# 5G NR PHY Reference Model Architecture

## Overview

This document describes the architecture of the 5G NR Physical Layer Reference
Model, a C/C++17 golden reference implementation of the downlink transmitter
processing chain as specified in 3GPP TS 38.211 (Physical channels and
modulation) and 3GPP TS 38.212 (Multiplexing and channel coding).

## Processing Chain Block Diagram

```
 +----------+     +-------+     +----------+     +-----------+
 | Transport |---->|  CRC  |---->|   LDPC   |---->|   Rate    |
 |   Block   |     | Attach|     |  Encode  |     |  Matching |
 +----------+     +-------+     +----------+     +-----------+
                                                       |
                                                       v
 +----------+     +----------+     +----------+     +----------+
 |    IQ    |<----|   OFDM   |<----|  Resource |<----|Modulation|
 | Samples  |     | Modulate |     |  Mapping  |     |  Mapper  |
 +----------+     +----------+     +----------+     +----------+
```

## Block Descriptions

### 1. Transport Block (TB) Generation
- **Input**: Raw data payload bits
- **Output**: Transport block bit sequence
- **Reference**: 3GPP TS 38.212 Section 7.2

Random bit generation for simulation purposes. In a real system, this would
receive MAC PDUs from higher layers.

### 2. CRC Attachment
- **Input**: Transport block bits
- **Output**: TB bits + 24-bit CRC parity
- **Reference**: 3GPP TS 38.212 Section 5.1
- **File**: `src/crc.h`, `src/crc.cpp`

Implements CRC24A, CRC24B, CRC24C, CRC16, and CRC6 polynomials as defined in
the specification. The CRC is computed over the transport block and appended
to enable error detection at the receiver.

**Supported polynomials:**
| Polynomial | Generator | Use Case |
|-----------|-----------|----------|
| CRC24A | `0x1864CFB` | Transport block CRC |
| CRC24B | `0x1800063` | Code block CRC |
| CRC24C | `0x1B2B117` | Polar code CRC |
| CRC16 | `0x11021` | UCI CRC |
| CRC6 | `0x61` | Short block CRC |

### 3. LDPC Encoding
- **Input**: CRC-appended bit sequence
- **Output**: LDPC-encoded codeword
- **Reference**: 3GPP TS 38.212 Section 5.3.2
- **File**: `src/ldpc_encoder.h`, `src/ldpc_encoder.cpp`

Implements LDPC encoding using Base Graph 1 (BG1) and Base Graph 2 (BG2).
Base graph selection follows Section 7.2.2: BG2 is used for small transport
blocks (TBS <= 292) or low code rates (R <= 0.25). Lifting sizes follow
Table 5.3.2-1 with values from Z=2 to Z=384.

### 4. Rate Matching
- **Input**: LDPC codeword (systematic + parity)
- **Output**: Rate-matched bit sequence of desired length
- **Reference**: 3GPP TS 38.212 Section 5.4.2.1
- **File**: `src/ldpc_encoder.cpp` (`rate_match` method)

Circular buffer rate matching: the encoded bits are written into a circular
buffer, and the output is read starting from position k0 with wrap-around
to achieve the target code rate.

### 5. Modulation Mapper
- **Input**: Rate-matched bit sequence
- **Output**: Complex modulation symbols
- **Reference**: 3GPP TS 38.211 Section 5.1, Tables 5.1-1 through 5.1-5
- **File**: `src/modulator.h`, `src/modulator.cpp`

Maps groups of bits to complex constellation points with unit average power:

| Scheme | Bits/Symbol | Normalization Factor |
|--------|------------|---------------------|
| BPSK | 1 | 1/sqrt(2) |
| QPSK | 2 | 1/sqrt(2) |
| 16QAM | 4 | 1/sqrt(10) |
| 64QAM | 6 | 1/sqrt(42) |
| 256QAM | 8 | 1/sqrt(170) |

### 6. Resource Element Mapping
- **Input**: Modulation symbols + DMRS sequences
- **Output**: Populated resource grid [symbol x subcarrier]
- **Reference**: 3GPP TS 38.211 Section 7.3.1.4 (PDSCH), Section 7.4.1.1 (DMRS)
- **File**: `src/resource_mapper.h`, `src/resource_mapper.cpp`

Maps data symbols and DMRS reference signals to the OFDM resource grid.
DMRS Type 1 places reference signals on even-numbered subcarriers in
designated OFDM symbols (positions 2 and 11 for single-symbol DMRS in
normal CP configuration).

### 7. OFDM Modulation
- **Input**: Resource grid (frequency-domain symbols per OFDM symbol)
- **Output**: Time-domain IQ samples with cyclic prefix
- **Reference**: 3GPP TS 38.211 Section 5.3
- **File**: `src/ofdm_modulator.h`, `src/ofdm_modulator.cpp`

For each OFDM symbol:
1. Subcarriers are mapped to FFT bins (center-frequency mapping)
2. IFFT converts frequency domain to time domain
3. Cyclic prefix is prepended (last N_CP samples copied to front)
4. Raised-cosine windowing is applied for spectral containment

CP lengths follow Section 5.3.1: the first symbol of each half-slot
(symbols 0 and 7) has an extended CP.

## FFT Engine
- **File**: `src/fft.h`, `src/fft.cpp`

Radix-2 Cooley-Tukey FFT implementation supporting power-of-2 sizes from 4
to 4096. Uses pre-computed bit-reversal tables for efficient permutation.
Both forward (time-to-frequency) and inverse (frequency-to-time with 1/N
normalization) transforms are supported.

## Configuration
- **File**: `src/nr_phy_config.h`

Centralized configuration definitions including:
- Numerology (mu=0..3, SCS 15..120 kHz)
- Cyclic prefix type (Normal, Extended)
- Modulation order
- Bandwidth and resource block configuration
- FFT size selection based on bandwidth and numerology

---

## Co-Verification Methodology

### DPI-C Bridge for UVM Co-Simulation

The `sv_dpi/` directory provides a SystemVerilog DPI-C bridge that enables
RTL testbenches to call the C++ reference model functions directly:

```
 +------------------+          +-------------------+
 |  SystemVerilog   |  DPI-C   |   C++ Reference   |
 |  UVM Testbench   |<-------->|      Model        |
 +------------------+          +-------------------+
 |  tb_top.sv       |          |  dpi_bridge.cpp   |
 |  dpi_bridge.sv   |          |  nr_phy_core lib  |
 +------------------+          +-------------------+
```

**DPI-C Functions:**
- `dpi_ofdm_init()` - Initialize modulator with carrier configuration
- `dpi_ofdm_process_symbol()` - Process one OFDM symbol (freq -> time)
- `dpi_modulate()` - Map bits to constellation symbols
- `dpi_crc24a()` - Compute CRC24A checksum
- `dpi_get_evm()` - Retrieve EVM measurement
- `dpi_cleanup()` - Release resources

### SystemC TLM Wrapper

The `systemc/` directory provides a SystemC wrapper with cycle-accurate
ports for integration into SystemC-based verification environments:

```
 +------------------+     +------------------+     +------------------+
 |  SystemC         |     |  OFDMWrapper     |     |  C++ Reference   |
 |  Testbench       |---->|  (SC_MODULE)     |---->|  Model           |
 |  (sc_main.cpp)   |     |  Q16.15 I/O      |     |  (double prec)  |
 +------------------+     +------------------+     +------------------+
```

**Features:**
- Clock-driven interface (10 ns clock period)
- Q16.15 fixed-point I/O for hardware compatibility
- Streaming input/output with valid/ready handshake
- Automatic EVM comparison against golden reference

---

## Verification Strategy

### Unit Tests (per block)

| Test Suite | File | Coverage |
|-----------|------|----------|
| FFT | `test/test_fft.cpp` | Impulse response, round-trip, Parseval's theorem, sinusoid detection, multiple sizes |
| Modulator | `test/test_modulator.cpp` | All constellation mappings, round-trip demod, bits-per-symbol |
| OFDM | `test/test_ofdm.cpp` | Symbol length, CP lengths, full slot, frequency round-trip, EVM |
| LDPC/CRC | `test/test_ldpc.cpp` | Base graph selection, CRC attach/check, systematic preservation, parity generation, rate matching |

### Integration Tests

The `src/main.cpp` executable runs the full processing chain end-to-end:
1. Generate random transport block
2. Attach CRC24A
3. LDPC encode and rate-match
4. Modulate (BPSK through 256QAM)
5. Map to resource grid with DMRS
6. OFDM modulate all 14 symbols
7. Verify round-trip EVM on symbol 0

### EVM-Based Comparison

The `scripts/compare_results.py` script provides automated comparison:
- Reads binary IQ files from C++ model and RTL simulation
- Computes per-symbol and overall EVM
- Generates constellation and time-domain comparison plots
- Reports PASS/FAIL against configurable EVM threshold (default: 5%)

### Test Vector Generation

The `scripts/generate_test_vectors.py` script creates hex-format test vectors
compatible with SystemVerilog `$readmemh` for offline RTL verification.
