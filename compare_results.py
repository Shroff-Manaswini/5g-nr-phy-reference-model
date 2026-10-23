#!/usr/bin/env python3
"""Compare golden C++ model output against RTL simulation output.

Reads IQ sample files (binary: interleaved double-precision real/imag),
computes EVM per symbol and per slot, generates comparison plots.
"""

import argparse
import struct
import sys
import math
from pathlib import Path

try:
    import matplotlib.pyplot as plt
    HAS_MATPLOTLIB = True
except ImportError:
    HAS_MATPLOTLIB = False


def read_iq_file(path: Path) -> list:
    """Read binary IQ file (interleaved double re, im)."""
    samples = []
    with open(path, "rb") as f:
        while True:
            data = f.read(16)  # 2 x float64
            if len(data) < 16:
                break
            re, im = struct.unpack("dd", data)
            samples.append(complex(re, im))
    return samples


def compute_evm(ref: list, actual: list) -> float:
    """Compute EVM in percent."""
    if len(ref) != len(actual) or not ref:
        raise ValueError("Mismatched or empty vectors")
    error_power = sum(abs(a - r) ** 2 for r, a in zip(ref, actual))
    ref_power = sum(abs(r) ** 2 for r in ref)
    if ref_power == 0:
        return 0.0
    return math.sqrt(error_power / ref_power) * 100.0


def compute_per_symbol_evm(
    ref: list, actual: list, symbol_size: int
) -> list:
    """Compute EVM per OFDM symbol."""
    evms = []
    for i in range(0, min(len(ref), len(actual)), symbol_size):
        end = min(i + symbol_size, len(ref), len(actual))
        if end - i > 0:
            evms.append(compute_evm(ref[i:end], actual[i:end]))
    return evms


def plot_comparison(
    ref: list, actual: list, output_dir: Path
) -> None:
    """Generate comparison plots."""
    if not HAS_MATPLOTLIB:
        print("matplotlib not available, skipping plots")
        return

    output_dir.mkdir(parents=True, exist_ok=True)

    # Constellation diagram
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    max_pts = min(2000, len(ref))
    axes[0].scatter([s.real for s in ref[:max_pts]], [s.imag for s in ref[:max_pts]],
                    s=1, alpha=0.5)
    axes[0].set_title("Golden (C++ Model)")
    axes[0].set_xlabel("I"); axes[0].set_ylabel("Q")
    axes[0].grid(True); axes[0].set_aspect("equal")

    axes[1].scatter([s.real for s in actual[:max_pts]], [s.imag for s in actual[:max_pts]],
                    s=1, alpha=0.5, color="red")
    axes[1].set_title("RTL Simulation")
    axes[1].set_xlabel("I"); axes[1].set_ylabel("Q")
    axes[1].grid(True); axes[1].set_aspect("equal")
    plt.tight_layout()
    plt.savefig(output_dir / "constellation.png", dpi=150)
    plt.close()

    # Time-domain comparison
    n_plot = min(500, len(ref))
    fig, axes = plt.subplots(2, 1, figsize=(12, 6))
    axes[0].plot([s.real for s in ref[:n_plot]], label="Golden I", alpha=0.7)
    axes[0].plot([s.real for s in actual[:n_plot]], label="RTL I", alpha=0.7, linestyle="--")
    axes[0].legend(); axes[0].set_title("I Component"); axes[0].grid(True)

    axes[1].plot([s.imag for s in ref[:n_plot]], label="Golden Q", alpha=0.7)
    axes[1].plot([s.imag for s in actual[:n_plot]], label="RTL Q", alpha=0.7, linestyle="--")
    axes[1].legend(); axes[1].set_title("Q Component"); axes[1].grid(True)
    plt.tight_layout()
    plt.savefig(output_dir / "time_domain.png", dpi=150)
    plt.close()

    print(f"Plots saved to {output_dir}")


def main():
    parser = argparse.ArgumentParser(description="Compare golden vs RTL IQ outputs")
    parser.add_argument("--golden", required=True, help="Golden IQ file path")
    parser.add_argument("--rtl", required=True, help="RTL IQ file path")
    parser.add_argument("--symbol-size", type=int, default=1024, help="Samples per OFDM symbol")
    parser.add_argument("--evm-threshold", type=float, default=5.0, help="EVM pass threshold (%%)")
    parser.add_argument("--plot-dir", default="plots", help="Output directory for plots")
    args = parser.parse_args()

    golden = read_iq_file(Path(args.golden))
    rtl = read_iq_file(Path(args.rtl))
    print(f"Golden: {len(golden)} samples")
    print(f"RTL:    {len(rtl)} samples")

    min_len = min(len(golden), len(rtl))
    if min_len == 0:
        print("ERROR: Empty input files")
        sys.exit(1)

    overall_evm = compute_evm(golden[:min_len], rtl[:min_len])
    per_sym_evm = compute_per_symbol_evm(golden, rtl, args.symbol_size)

    print(f"\nOverall EVM: {overall_evm:.4f} %")
    print(f"Per-symbol EVM (first 14):")
    for i, evm in enumerate(per_sym_evm[:14]):
        print(f"  Symbol {i:2d}: {evm:.4f} %")

    if per_sym_evm:
        print(f"Max symbol EVM: {max(per_sym_evm):.4f} %")
        print(f"Min symbol EVM: {min(per_sym_evm):.4f} %")

    plot_comparison(golden[:min_len], rtl[:min_len], Path(args.plot_dir))

    if overall_evm <= args.evm_threshold:
        print(f"\n*** PASS: EVM {overall_evm:.4f}% <= {args.evm_threshold}% ***")
        sys.exit(0)
    else:
        print(f"\n*** FAIL: EVM {overall_evm:.4f}% > {args.evm_threshold}% ***")
        sys.exit(1)


if __name__ == "__main__":
    main()
