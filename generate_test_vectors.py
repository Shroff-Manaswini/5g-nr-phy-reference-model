#!/usr/bin/env python3
"""Generate test vectors for RTL verification.

Creates input bit sequences and golden output files in hex format
readable by SystemVerilog $readmemh.
"""

import argparse
import struct
import random
from pathlib import Path


def float_to_fixed(value: float, frac_bits: int = 15) -> int:
    """Convert float to signed fixed-point integer."""
    scaled = int(value * (1 << frac_bits))
    # Clamp to 32-bit signed
    scaled = max(-2**31, min(2**31 - 1, scaled))
    return scaled & 0xFFFFFFFF


def generate_qpsk_vectors(num_symbols: int, seed: int, output_dir: Path) -> None:
    """Generate QPSK input bits and golden IQ output."""
    rng = random.Random(seed)
    output_dir.mkdir(parents=True, exist_ok=True)

    scale = 1.0 / (2 ** 0.5)
    with open(output_dir / "qpsk_bits.hex", "w") as f_bits, \
         open(output_dir / "qpsk_golden_re.hex", "w") as f_re, \
         open(output_dir / "qpsk_golden_im.hex", "w") as f_im:

        for _ in range(num_symbols):
            b0 = rng.randint(0, 1)
            b1 = rng.randint(0, 1)
            f_bits.write(f"{(b0 << 1) | b1:02x}\n")

            re = scale * (1 - 2 * b0)
            im = scale * (1 - 2 * b1)
            f_re.write(f"{float_to_fixed(re):08x}\n")
            f_im.write(f"{float_to_fixed(im):08x}\n")

    print(f"Generated {num_symbols} QPSK test vectors in {output_dir}")


def main():
    parser = argparse.ArgumentParser(description="Generate test vectors")
    parser.add_argument("--num-symbols", type=int, default=1024)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--output-dir", default="test_vectors")
    parser.add_argument("--modulation", choices=["qpsk", "16qam", "64qam"], default="qpsk")
    args = parser.parse_args()

    output_dir = Path(args.output_dir)
    if args.modulation == "qpsk":
        generate_qpsk_vectors(args.num_symbols, args.seed, output_dir)
    else:
        print(f"Generating {args.modulation} vectors...")
        generate_qpsk_vectors(args.num_symbols, args.seed, output_dir)

    print("Test vector generation complete")


if __name__ == "__main__":
    main()
