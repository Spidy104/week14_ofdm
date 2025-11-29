#include <span>
#include <vector>

#include "OFDMConstants.hpp"
#include "fftw3.h"

/**
 * @class OFDMTransmitter
 * @brief Manages the OFDM transmission signal processing chain.
 *
 * This class handles the generation of OFDM symbols from input bits.
 * It performs QPSK modulation, Pilot insertion, IFFT processing,
 * and Cyclic Prefix addition.
 */
class OFDMTransmitter {
 public:
  /**
   * @brief Constructor. Initializes FFTW plans and buffers.
   */
  OFDMTransmitter();

  /**
   * @brief Destructor. Cleans up FFTW resources.
   */
  ~OFDMTransmitter();

  /**
   * @brief Processes a stream of bits into a time-domain OFDM signal.
   *
   * @param bits Input binary data (0s and 1s).
   * @return std::vector<Signal::Complex> Time-domain complex samples (N_FFT + N_CP).
   */
  std::vector<Signal::Complex> process_bits(std::span<const int> bits);

  /**
   * @brief Calculates the Peak-to-Average Power Ratio (PAPR) of a signal.
   *
   * @param signal Time-domain complex signal.
   * @return double PAPR in dB.
   */
  double calculate_papr(std::span<const Signal::Complex> signal);

  /**
   * @brief Retrieves the frequency domain grid of the last processed symbol.
   * Useful for debugging and visualization.
   *
   * @return std::vector<Signal::Complex> Frequency domain symbols (64 bins).
   */
  std::vector<Signal::Complex> get_last_freq_grid() const;

 private:
  /**
   * @brief Maps input bits to QPSK symbols.
   *
   * @param bits Input bits.
   * @return std::vector<Signal::Complex> Vector of QPSK symbols.
   */
  std::vector<Signal::Complex> map_qpsk(std::span<const int> bits);

  /**
   * @brief Maps data and pilot symbols to the FFT buffer.
   *
   * @param symbols Data symbols (QPSK).
   * @param fft_buffer Output buffer for IFFT input.
   */
  void map_to_grid(std::span<const Signal::Complex> symbols,
                   std::span<Signal::Complex> fft_buffer);

  /**
   * @brief Inserts pilot tones into the FFT buffer.
   *
   * @param fft_buffer The frequency grid to modify.
   */
  void insert_pilots(std::span<Signal::Complex> fft_buffer);

  fftw_complex* fft_in;
  fftw_complex* fft_out;
  fftw_plan plan;
  std::vector<Signal::Complex> last_freq_grid_debug;
};