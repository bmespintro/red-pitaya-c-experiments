#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#define HK_BASE 0x40000000u // housekeeping block (CS[0]) of the v0.94 design
#define HK_SPAN 0x2000u     // map 0x0000-0x1FFF of it

#define HK_ID 0x000       // design ID, bits 3:0 (1 = release)
#define HK_DNA_LO 0x004   // device DNA bits 31:0
#define HK_DNA_HI 0x008   // device DNA bits 56:32 in bits 24:0
#define HK_DIR_N 0x014    // E1 DIOx_N direction, bit k = DIOk_N, 1 = output
#define HK_OUT_N 0x01C    // E1 DIOx_N output values
#define HK_IN_N 0x024     // E1 DIOx_N pin readback
#define HK_LED 0x030      // eight yellow LEDs, 1 = on
#define HK_ADC_FREQ 0x104 // ADC clock frequency meter in Hz

#define N 1000000u

static volatile uint32_t *hk;

double benchmark_read(uint32_t offset, char *comment) {
  struct timespec t0, t1;
  clock_gettime(CLOCK_MONOTONIC, &t0); // get start time

  for (uint32_t i = 0; i < N; ++i)
    (void)hk[offset / 4];

  clock_gettime(CLOCK_MONOTONIC, &t1); // get start time
  // Caluclate elapsed time
  double dt = (double)(t1.tv_sec - t0.tv_sec) +
              1e-9 * (double)(t1.tv_nsec - t0.tv_nsec);

  // Return results
  printf("Read test (%s): %lf ns/read\n", comment, dt / N * 1e9);
  return dt;
}

double benchmark_write(uint32_t offset, uint32_t value, char *comment) {
  struct timespec t0, t1;
  clock_gettime(CLOCK_MONOTONIC, &t0); // get start time

  for (uint32_t i = 0; i < N; ++i)
    hk[offset / 4] = value;

  clock_gettime(CLOCK_MONOTONIC, &t1); // get start time
  // Caluclate elapsed time
  double dt = (double)(t1.tv_sec - t0.tv_sec) +
              1e-9 * (double)(t1.tv_nsec - t0.tv_nsec);

  // Return results
  printf("Write test (%s): %lf ns/write\n", comment, dt / N * 1e9);
  return dt;
}

int main() {
  // Open /dev/mem read-write
  int fd = open("/dev/mem", O_RDWR | O_SYNC);
  if (fd < 0) {
    perror("Could not open /dev/mem.\n");
    return 1;
  }

  void *map = mmap(NULL,    // Let the kernel decide the placement
                   HK_SPAN, // Same length as the mapped region
                   PROT_READ | PROT_WRITE, // Read-write
                   MAP_SHARED, // Shared mapping: operate on the target region
                   fd,         // File descriptor for /dev/mem
                   HK_BASE     // Start of mapped region
  );
  if (map == MAP_FAILED) {
    perror("Failed to map memory with mmap.\n");
    return 1;
  }

  hk = map; // Set the map value

  benchmark_read(HK_ID, "ID");
  benchmark_read(HK_DNA_LO, "DNA_LO");
  benchmark_read(HK_DNA_HI, "DNA_HI");
  benchmark_read(HK_DIR_N, "DIR_N");
  benchmark_read(HK_OUT_N, "OUT_N");
  benchmark_read(HK_IN_N, "IN_N");
  benchmark_read(HK_LED, "LED");

  benchmark_write(HK_DIR_N, 0x00, "DIR_N");
  benchmark_write(HK_OUT_N, 0x00, "OUT_N");
  benchmark_write(HK_LED, 0xFF, "LED");

  return 0;
}
