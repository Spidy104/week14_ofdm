import numpy as np
import matplotlib.pyplot as plt

# 1. Load Data
try:
    data = np.loadtxt("build/ofdm_output.csv", delimiter=",", skiprows=1)
except OSError:
    print("Error: 'ofdm_output.csv' not found. Run the C++ app first!")
    exit()

samples = data[:, 1] + 1j * data[:, 2]

N_FFT = 64
N_CP = 16

print(f"Loaded {len(samples)} samples.")
print(f"Energy: {np.sum(np.abs(samples)**2):.2f}")

# --- Plot 1: Time Domain ---
plt.figure(figsize=(12, 5))

# Plot Real/Imag
plt.plot(np.real(samples), label="I (Real)", alpha=0.8)
plt.plot(np.imag(samples), label="Q (Imag)", alpha=0.8)

# Highlight Regions
plt.axvspan(0, N_CP, color='red', alpha=0.1, label="Cyclic Prefix (CP)")
plt.axvspan(N_CP, N_CP+N_FFT, color='green', alpha=0.1, label="Data Body")

plt.title("OFDM Time Domain Symbol")
plt.xlabel("Sample Index")
plt.legend(loc="upper right")
plt.grid(True, alpha=0.3)
plt.tight_layout()
plt.show()

# --- Plot 2: Frequency Domain Verification ---
# Remove CP first!
rx_core = samples[N_CP : N_CP + N_FFT]
spectrum = np.fft.fft(rx_core)

# Helper to normalize for plot
spectrum_mag = np.abs(spectrum)

plt.figure(figsize=(6, 6))
plt.scatter(np.real(spectrum), np.imag(spectrum), c='blue', label="Rx Subcarriers")

# Draw Unit Circle
theta = np.linspace(0, 2*np.pi, 100)
plt.plot(np.cos(theta)*np.sqrt(N_FFT), np.sin(theta)*np.sqrt(N_FFT), 
         'k--', alpha=0.3, label="Expected Power Ring")

plt.title("Received Constellation (Unscaled)")
plt.xlabel("In-Phase")
plt.ylabel("Quadrature")
plt.grid(True)
plt.legend()
plt.axis('equal')
plt.show()