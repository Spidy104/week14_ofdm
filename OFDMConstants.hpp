#include <array>
#include <complex>

namespace Signal {
using Complex = std::complex<double>;
struct OfdmParams {
  static constexpr int N_FFT{64};
  static constexpr int N_CP{16};
  static constexpr int N_DATA{48};
  static constexpr int N_PILOT{4};
  static constexpr int N_TOTAL_SYM{N_FFT + N_CP};
};
static constexpr std::array<int, 4> PILOT_INDICES{-21, -7, 7, 21};
consteval auto create_qpsk_table() {
  // Use a compile-time constant for 1/sqrt(2) to ensure constexpr
  // initialization
  constexpr double scale{0.7071067811865476};
  return std::array<Complex, 4>{
      Complex{scale, scale},    // 00
      Complex{-scale, scale},   // 01
      Complex{-scale, -scale},  // 11
      Complex{scale, -scale}    // 10
  };
}
static constexpr auto QPSK_LUT = create_qpsk_table();
constexpr int map_freq_to_fft_index(int freq_index) {
  if (freq_index < 0) {
    return freq_index + OfdmParams::N_FFT;
  }
  return freq_index;
}

}  // namespace Signal