# OFDM Transmitter Project (C++23) - Boring Project Series 14

## Overview

This project implements a high-performance, standard-compliant Orthogonal Frequency Division Multiplexing (OFDM) transmitter in C++23. It serves as an educational and experimental platform for understanding the physical layer of modern wireless communication systems (like LTE, 5G, and Wi-Fi).

The transmitter generates a baseband OFDM signal by performing the following operations:
1.  **Random Bit Generation:** Simulates a data source.
2.  **QPSK Mapping:** Modulates bits into complex symbols.
3.  **Pilot Insertion:** Adds reference signals for channel estimation.
4.  **IFFT Processing:** Converts frequency-domain symbols to the time domain.
5.  **Cyclic Prefix Addition:** Adds a guard interval to combat multipath fading.

## Prerequisites

Ensure your development environment meets the following requirements before building the project.
### Software Dependencies
*   **C++ Compiler:** A compiler with C++23 support is strictly required.
    *   GCC 13 or later
    *   Clang 16 or later
    *   MSVC 19.36 or later
*   **CMake:** Version 3.20 or newer.
*   **FFTW3:** The "Fastest Fourier Transform in the West" library.
*   **Python 3:** For the visualization script.
    *   Packages: `numpy`, `matplotlib`

### Installation Guide (Ubuntu/Debian)

```bash
# Update package list
sudo apt update

# Install build tools and CMake
sudo apt install build-essential cmake

# Install GCC 13 (if not default)
sudo apt install gcc-13 g++-13

# Install FFTW3 development libraries
sudo apt install libfftw3-dev

# Install Python and dependencies
sudo apt install python3 python3-pip
pip3 install numpy matplotlib --break-system-packages
```

### Installation Guide (Fedora)

```bash
# Install build tools, CMake, and GCC
sudo dnf install @development-tools cmake gcc-c++

# Install FFTW3 development libraries
sudo dnf install fftw-devel

# Install Python and dependencies
sudo dnf install python3 python3-numpy python3-matplotlib
```

## Build Instructions

This project uses CMake. We recommend an out-of-source build.

1.  **Configure:**
    Generate the build system.
    ```bash
    cmake -B build -S .
    ```
    *Note: To specify a compiler (e.g., GCC 13), append `-DCMAKE_CXX_COMPILER=g++-13`.*

2.  **Build:**
    Compile the project.
    ```bash
    cmake --build build
    ```

## Usage Guide

### Running the Transmitter

After a successful build, the executable is located in the `build` directory.

```bash
./build/OFDM_Tx
```

**What happens when you run it?**
1.  **Self-Diagnostics:** The program runs a series of internal unit tests to verify the correctness of the QPSK mapper, Pilot placement, and FFT operations.
2.  **Signal Generation:** It generates a random OFDM symbol consisting of 96 bits (48 data subcarriers * 2 bits/symbol).
3.  **PAPR Analysis:** It calculates and prints the Peak-to-Average Power Ratio (PAPR) in dB.
4.  **Data Export:** It saves the generated time-domain complex samples to a CSV file named `ofdm_output.csv` in the current directory.

### Visualizing the Results

A Python script `validator.py` is provided to visualize the generated signal. This is crucial for verifying the time-domain structure and frequency-domain content.

```bash
python3 validator.py
```

**Plots Generated:**
1.  **Time Domain:** Displays the Real (In-Phase) and Imaginary (Quadrature) components of the signal. The Cyclic Prefix (CP) and Data Body are highlighted in different colors.
2.  **Frequency Domain:** Performs an FFT on the received time-domain signal (stripping the CP) and plots the constellation diagram. You should see clear QPSK points (4 clusters) and Pilot tones.

### Output File Format

The `ofdm_output.csv` file contains the generated time-domain signal in CSV format.
*   **Columns:** `sample_idx`, `real`, `imag`
*   **Rows:** Each row represents one complex sample in time.
*   **Total Rows:** 80 (16 CP + 64 Data).

Example:
```csv
sample_idx,real,imag
0,0.123456,-0.987654
1,-0.555555,0.444444
...
```

## Theoretical Background

For a detailed explanation of the mathematical principles, signal processing chain, and implementation specifics (including QPSK mapping, Pilot insertion, and PAPR calculations), please refer to the **[Theory Guide](theory.md)**.

## Troubleshooting

### Common Issues

**1. "CMake Error: C++23 support not detected"**
*   **Cause:** Your compiler is too old.
*   **Fix:** Install GCC 13+ or Clang 16+ and pass it to CMake as shown in the Build Instructions.

**2. "fatal error: fftw3.h: No such file or directory"**
*   **Cause:** The FFTW3 library is not installed or not found.
*   **Fix:** Install `libfftw3-dev` (Ubuntu) or `fftw` (Homebrew). If installed in a custom location, add `-DCMAKE_PREFIX_PATH=/path/to/fftw` to the CMake command.

**3. "FileNotFoundError: 'ofdm_output.csv' not found"**
*   **Cause:** You ran the python script before running the C++ executable.
*   **Fix:** Run `./build/OFDM_Tx` first.

## Project Structure

*   **`main.cpp`**: The application entry point. Orchestrates the test runner and the main transmission loop.
*   **`OFDMTransmitter.hpp` / `.cpp`**: The core engine. Encapsulates the signal processing pipeline.
    *   `process_bits()`: Main processing function.
    *   `map_qpsk()`: Symbol mapper.
    *   `insert_pilots()`: Pilot insertion logic.
    *   `calculate_papr()`: Metric calculation.
*   **`OFDMConstants.hpp`**: Centralized configuration. Defines FFT size, CP length, and the compile-time QPSK lookup table.
*   **`validator.py`**: Analysis tool. Reads the CSV output and generates engineering plots.
*   **`theory.md`**: Detailed theoretical reference and mathematical explanation.

## Future Improvements

*   **Channel Model:** Add a fading channel model (Rayleigh/Rician) and AWGN noise.
*   **Receiver:** Implement a full receiver chain with synchronization and equalization.
*   **FEC:** Add Convolutional or Turbo codes for error correction.
