#include "OFDMTransmitter.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

OFDMTransmitter::OFDMTransmitter() {
  // Initialize any necessary parameters or state here
  fft_in = static_cast<fftw_complex*>(
      fftw_malloc(sizeof(fftw_complex) * Signal::OfdmParams::N_FFT));
  fft_out = static_cast<fftw_complex*>(
      fftw_malloc(sizeof(fftw_complex) * Signal::OfdmParams::N_FFT));
  plan = fftw_plan_dft_1d(Signal::OfdmParams::N_FFT, fft_in, fft_out,
                          FFTW_BACKWARD, FFTW_ESTIMATE);
  last_freq_grid_debug.resize(Signal::OfdmParams::N_FFT);
}

OFDMTransmitter::~OFDMTransmitter() {
  fftw_destroy_plan(plan);
  fftw_free(fft_in);
  fftw_free(fft_out);
}

std::vector<Signal::Complex> OFDMTransmitter::map_qpsk(
    std::span<const int> bits) {
  std::vector<Signal::Complex> symbols;
  symbols.reserve(bits.size() / 2);

  for (size_t i = 0; i < bits.size(); i += 2) {
    if (i + 1 >= bits.size()) break;
    int idx = (bits[i] << 1) | bits[i + 1];  // '00'->0, '01'->1 ...
    symbols.push_back(Signal::QPSK_LUT[idx]);
  }

  return symbols;
}

void OFDMTransmitter::map_to_grid(std::span<const Signal::Complex> symbols,
                                  std::span<Signal::Complex> fft_buffer) {
  std::ranges::fill(fft_buffer, Signal::Complex(0, 0));

  size_t symbol_idx{0};
  auto max_symbols{symbols.size()};
  auto is_pilot = [&](int k) {
    for (const auto& pilot_pos : Signal::PILOT_INDICES) {
      if (k == pilot_pos) return true;
    }
    return false;
  };

  for (int k{-26}; k <= -1; ++k) {
    if (!is_pilot(k) && symbol_idx < max_symbols) {
      fft_buffer[Signal::map_freq_to_fft_index(k)] = symbols[symbol_idx++];
    }
  }

  for (int k{1}; k <= 26; ++k) {
    if (!is_pilot(k) && symbol_idx < max_symbols) {
      fft_buffer[Signal::map_freq_to_fft_index(k)] = symbols[symbol_idx++];
    }
  }
}

// --- Step 3: Insert Pilots ---
void OFDMTransmitter::insert_pilots(std::span<Signal::Complex> fft_buffer) {
  // We insert a fixed Pilot (1+0j)
  // In real systems, pilots might be random sequences (Gold Codes)
  Signal::Complex pilot_val(1.0, 0.0);

  for (int p_idx : Signal::PILOT_INDICES) {
    fft_buffer[Signal::map_freq_to_fft_index(p_idx)] = pilot_val;
  }
}

// --- Main Pipeline (UPDATED WITH SCALING) ---
std::vector<Signal::Complex> OFDMTransmitter::process_bits(
    std::span<const int> bits) {
  auto qpsk_symbols = map_qpsk(bits);

  std::span<Signal::Complex> fft_in_span(
      reinterpret_cast<Signal::Complex*>(fft_in), Signal::OfdmParams::N_FFT);

  map_to_grid(qpsk_symbols, fft_in_span);
  insert_pilots(fft_in_span);
  std::copy(fft_in_span.begin(), fft_in_span.end(),
            last_freq_grid_debug.begin());

  fftw_execute(plan);
  std::span<Signal::Complex> fft_out_span(
      reinterpret_cast<Signal::Complex*>(fft_out), Signal::OfdmParams::N_FFT);
  constexpr double scale_factor = 1.0 / Signal::OfdmParams::N_FFT;
  std::ranges::for_each(
      fft_out_span, [&](Signal::Complex& sample) { sample *= scale_factor; });
  std::vector<Signal::Complex> time_symbol;
  time_symbol.reserve(Signal::OfdmParams::N_TOTAL_SYM);

  // Copy Tail -> Front
  auto tail_start = fft_out_span.end() - Signal::OfdmParams::N_CP;
  time_symbol.insert(time_symbol.end(), tail_start, fft_out_span.end());

  // Copy Body
  time_symbol.insert(time_symbol.end(), fft_out_span.begin(),
                     fft_out_span.end());

  return time_symbol;
}

// --- Diagnostics ---
double OFDMTransmitter::calculate_papr(
    std::span<const Signal::Complex> signal) {
  double peak_power = 0.0;
  double total_power = 0.0;

  for (const auto& s : signal) {
    double p = std::norm(s);  // Real^2 + Imag^2
    if (p > peak_power) peak_power = p;
    total_power += p;
  }

  double avg_power = total_power / signal.size();
  if (avg_power == 0) return 0.0;

  // Return in dB
  return 10.0 * std::log10(peak_power / avg_power);
}

std::vector<Signal::Complex> OFDMTransmitter::get_last_freq_grid() const {
  return last_freq_grid_debug;
}
