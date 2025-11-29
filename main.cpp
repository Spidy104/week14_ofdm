#include <cassert>
#include <format>
#include <fstream>
#include <print>
#include <random>

#include "OFDMTransmitter.hpp"

void run_tests(OFDMTransmitter& tx) {
  std::println("[TEST] Running Diagnostics...");
  std::vector<int> test_bits(96, 0);
  tx.process_bits(test_bits);
  auto grid = tx.get_last_freq_grid();
  assert(std::abs(grid[0]) < 1e-9);
  std::println("  [PASS] DC Null Check");
  assert(std::abs(grid[7] - 1.0) < 1e-9);
  assert(std::abs(grid[Signal::map_freq_to_fft_index(-7)] - 1.0) < 1e-9);
  std::println("  [PASS] Pilot Placement Check");
  std::vector<int> pattern_bits(96, 0);
  pattern_bits[0] = 0;
  pattern_bits[1] = 0;
  pattern_bits[2] = 0;
  pattern_bits[3] = 1;
  pattern_bits[4] = 1;
  pattern_bits[5] = 1;
  pattern_bits[6] = 1;
  pattern_bits[7] = 0;

  tx.process_bits(pattern_bits);
  auto grid2 = tx.get_last_freq_grid();
  [[maybe_unused]] auto approx_equal =
      [](const Signal::Complex& a, const Signal::Complex& b,
         double eps = 1e-9) { return std::abs(a - b) < eps; };
  assert(approx_equal(grid2[Signal::map_freq_to_fft_index(-26)],
                      Signal::QPSK_LUT[0]));  // 00
  assert(approx_equal(grid2[Signal::map_freq_to_fft_index(-25)],
                      Signal::QPSK_LUT[1]));  // 01
  assert(approx_equal(grid2[Signal::map_freq_to_fft_index(-24)],
                      Signal::QPSK_LUT[3]));  // 11
  assert(approx_equal(grid2[Signal::map_freq_to_fft_index(-23)],
                      Signal::QPSK_LUT[2]));  // 10

  std::println("  [PASS] QPSK Mapping & Placement Check");

  // Test 4: Data subcarrier count (should be 48 data carriers non-pilot)
  [[maybe_unused]] int data_count = 0;
  // Check negatives
  for (int k = -26; k <= -1; ++k) {
    bool is_pilot = (k == -21 || k == -7);
    if (is_pilot) continue;
    if (std::abs(grid2[Signal::map_freq_to_fft_index(k)]) > 1e-9) ++data_count;
  }
  // Check positives
  for (int k = 1; k <= 26; ++k) {
    bool is_pilot = (k == 7 || k == 21);
    if (is_pilot) continue;
    if (std::abs(grid2[Signal::map_freq_to_fft_index(k)]) > 1e-9) ++data_count;
  }

  assert(data_count == Signal::OfdmParams::N_DATA);
  std::println("  [PASS] Data Subcarrier Count Check (48)");

  // Test 5: Time-Domain Length & PAPR sanity check
  auto time_signal = tx.process_bits(pattern_bits);

  // Verify Size (N_FFT + N_CP)
  assert(static_cast<int>(time_signal.size()) ==
         Signal::OfdmParams::N_TOTAL_SYM);

  double papr = tx.calculate_papr(time_signal);
  assert(papr >= 0.0 && papr < 60.0);
  std::println(
      "  [PASS] Time Domain Length & PAPR Sanity Check (PAPR: {:.2f} dB)",
      papr);

  std::println("[TEST] All Diagnostics Passed.\n");
}

int main() {
  std::println("--- Starting Week 14: OFDM Transmitter (C++23) ---");

  OFDMTransmitter tx;
  run_tests(tx);

  constexpr int NUM_BITS = 96;
  std::vector<int> bits(NUM_BITS);

  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 1);
  for (int& b : bits) b = dis(gen);

  std::println("Generating OFDM Symbol with {} random bits.", NUM_BITS);

  // 3. Process
  auto tx_signal = tx.process_bits(bits);

  // 4. Calculate PAPR
  double papr_db = tx.calculate_papr(tx_signal);
  std::println("Measured PAPR: {:.2f} dB", papr_db);
  std::println("(Note: High PAPR is expected in OFDM. Typically 8-12dB).");

  // 5. Save to CSV
  std::ofstream csv_file("ofdm_output.csv");
  csv_file << "sample_idx,real,imag\n";

  int idx = 0;
  for (const auto& sample : tx_signal) {
    csv_file << std::format("{},{:.6f},{:.6f}\n", idx++, sample.real(),
                            sample.imag());
  }

  std::println("Output saved to 'ofdm_output.csv'.");
  return 0;
}