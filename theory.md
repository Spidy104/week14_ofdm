# Orthogonal Frequency Division Multiplexing (OFDM): Theory and Implementation

This document provides a comprehensive theoretical framework and detailed implementation guide for the OFDM transmitter developed in this project. It covers the mathematical foundations, signal processing chain, and specific design choices made for the C++23 implementation.

## 1. Mathematical Foundation of OFDM

OFDM is a multi-carrier modulation scheme that transmits data over a large number of orthogonal subcarriers. The key principle is **orthogonality**, which allows subcarriers to be spaced closely without interference, maximizing spectral efficiency.

### 1.1. Orthogonality Condition
Two signals $x_1(t)$ and $x_2(t)$ are orthogonal over a symbol period $T$ if:

$$ \int_{0}^{T} x_1(t) x_2^*(t) dt = 0 $$

In OFDM, subcarriers are chosen such that they are orthogonal harmonics. The $k$-th subcarrier is a complex exponential:

$$ \phi_k(t) = e^{j 2\pi k \Delta f t} $$
where $\Delta f = 1/T$ is the subcarrier spacing.

### 1.2. The OFDM Symbol
An OFDM symbol in the time domain, $x(t)$, is the sum of $N$ modulated subcarriers:

$$ x(t) = \sum_{k=0}^{N-1} X_k e^{j 2\pi k \Delta f t} $$
where:
*   $N$ is the number of subcarriers (FFT size).
*   $X_k$ is the data symbol (e.g., QPSK) on the $k$-th subcarrier.

### 1.3. Discrete Implementation (IDFT/IFFT)
In digital systems, we process discrete samples. Sampling $x(t)$ at $t = n T_s$ (where $T_s = T/N$) yields the Inverse Discrete Fourier Transform (IDFT):

$$ x[n] = \frac{1}{\sqrt{N}} \sum_{k=0}^{N-1} X[k] e^{j 2\pi k n / N} $$
for $n = 0, 1, ..., N-1$.

This project utilizes the **Fast Fourier Transform (FFT)** algorithm (specifically the FFTW3 library) to efficiently compute this transformation. The transmitter performs an **IFFT** to convert frequency-domain symbols ($X[k]$) into time-domain samples ($x[n]$).

## 2. System Architecture and Parameters

The system is designed with specific parameters to simulate a realistic wireless link.

| Parameter | Symbol | Value | Description |
| :--- | :--- | :--- | :--- |
| **FFT Size** | $N_{FFT}$ | 64 | Total number of subcarriers/samples per symbol core. |
| **Cyclic Prefix** | $N_{CP}$ | 16 | Guard interval samples. |
| **Symbol Length** | $N_{SYM}$ | 80 | Total samples per OFDM symbol ($N_{FFT} + N_{CP}$). |
| **Data Subcarriers** | $N_{DATA}$ | 48 | Subcarriers carrying payload. |
| **Pilot Subcarriers** | $N_{PILOT}$ | 4 | Subcarriers for channel estimation. |
| **Null Subcarriers** | $N_{NULL}$ | 12 | DC (1) + Guard Bands (11). |

### 2.1. Frequency Domain Mapping
The 64 subcarriers are indexed logically from -32 to +31. However, FFT algorithms typically expect the DC component (0 Hz) at index 0, positive frequencies at 1 to $N/2 - 1$, and negative frequencies at $N/2$ to $N-1$.

**Mapping Scheme:**
*   **DC (Index 0):** Null (0 + j0). Prevents DC offset issues in RF hardware.
*   **Positive Frequencies (1 to 31):**
    *   Data and Pilots.
    *   Guard Band: Indices 27 to 31 are Null.
*   **Negative Frequencies (32 to 63):**
    *   Mapped from logical indices -32 to -1.
    *   Guard Band: Logical indices -32 to -27 are Null.

**Pilot Locations:**
Pilots are inserted at logical indices: $\{-21, -7, 7, 21\}$.
These correspond to FFT indices: $\{43, 57, 7, 21\}$.

### 3. Signal Processing Chain

The `OFDMTransmitter` class executes the following pipeline:

```text
+------------+       +-------------+       +------------------------+
| Input Bits | ----> | QPSK Mapper | ----> | Resource Grid Assembly | <---- [Pilots]
+------------+       +-------------+       +------------------------+
                                                       |
                                                       v
                                                    [IFFT]
                                                       |
                                                       v
                                              +-------------------+
                                              | Add Cyclic Prefix |
                                              +-------------------+
                                                       |
                                                       v
                                             (( Output OFDM Symbol ))
```

**Detailed Flow:**
1.  **Input Bits:** Raw binary data.
2.  **QPSK Mapper:** Maps bits to complex symbols.
3.  **Resource Grid:** Assembles data and pilots into frequency bins.
4.  **IFFT:** Converts to time domain.
5.  **Cyclic Prefix:** Prepends guard interval.
6.  **Output:** Final 80-sample symbol ready for transmission.

### Step 1: Bit Generation and Coding
*   **Input:** A stream of binary data (0s and 1s).
*   **Processing:** Currently, raw bits are processed. In a full system, Forward Error Correction (FEC) and interleaving would occur here.

### Step 2: Constellation Mapping (QPSK)
*   **Modulation:** Quadrature Phase Shift Keying (QPSK).
*   **Bits per Symbol:** 2.
*   **Mapping Table (Gray Coded):**
    *   `00` $\rightarrow \frac{1}{\sqrt{2}} + j\frac{1}{\sqrt{2}}$ (First Quadrant)
    *   `01` $\rightarrow -\frac{1}{\sqrt{2}} + j\frac{1}{\sqrt{2}}$ (Second Quadrant)
    *   `11` $\rightarrow -\frac{1}{\sqrt{2}} - j\frac{1}{\sqrt{2}}$ (Third Quadrant)
    *   `10` $\rightarrow \frac{1}{\sqrt{2}} - j\frac{1}{\sqrt{2}}$ (Fourth Quadrant)
*   **Normalization:** The factor $1/\sqrt{2}$ ensures unit average power ($E[|X_k|^2] = 1$).

### Step 3: Resource Grid Assembly
A frequency domain buffer of size 64 is prepared.
1.  **Clear:** All bins initialized to 0.
2.  **Pilots:** Pilot symbols ($1.0 + j0.0$) are placed at the designated pilot indices.
3.  **Data:** QPSK symbols are placed sequentially into the remaining active subcarriers, skipping DC and pilots.

### Step 4: IFFT (Frequency to Time)
*   **Operation:** 64-point complex-to-complex IFFT.
*   **Library:** FFTW3 (`fftw_plan_dft_1d`).
*   **Output:** 64 complex time-domain samples.

### Step 5: Cyclic Prefix (CP) Insertion
*   **Purpose:** To mitigate Inter-Symbol Interference (ISI) caused by multipath delay spread.
*   **Mechanism:** The last $N_{CP} = 16$ samples of the IFFT output are copied and prepended to the start of the symbol.
*   **Result:** A circular structure is created. If the channel delay spread is less than the CP duration, the linear convolution with the channel becomes a circular convolution, which can be easily equalized in the frequency domain (single-tap equalizer).

## 4. Performance Metrics

### 4.1. Peak-to-Average Power Ratio (PAPR)
OFDM signals are the sum of many independent subcarriers, leading to a Gaussian-like amplitude distribution (Central Limit Theorem). This results in occasional high peaks.

$$ \text{PAPR}_{dB} = 10 \log_{10} \left( \frac{\max |x[n]|^2}{E[|x[n]|^2]} \right) $$

*   **Impact:** High PAPR forces power amplifiers to operate in their linear region (inefficient) or causes clipping distortion (spectral regrowth).
*   **Expected Values:** For uncoded OFDM with this configuration, PAPR typically falls between 8 dB and 12 dB.

### 4.2. Spectral Efficiency
*   **Raw Data Rate:** $N_{DATA} \times \text{bits/symbol} \times \frac{1}{T_{SYM}}$.
*   **Overheads:** CP and Pilots reduce the effective throughput.
*   **Efficiency:** $\frac{N_{DATA}}{N_{FFT} + N_{CP}} \times \log_2(M)$.

## 5. C++ Implementation Details

*   **`std::complex<double>`:** Used for all signal processing to maintain precision.
*   **`std::span`:** Used extensively for zero-copy array views, allowing efficient passing of data buffers.
*   **`constexpr`:** Look-up tables (QPSK) and parameters are computed at compile-time for performance.
*   **Memory Management:** RAII is used for FFTW resources (plans and buffers) within the `OFDMTransmitter` class.
