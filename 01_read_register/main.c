#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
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

int main() {
  // Open /dev/mem read only
  int fd = open("/dev/mem", O_RDONLY | O_SYNC);
  if (fd < 0) {
    perror("Could not open /dev/mem.\n");
    return 1;
  }

  void *map = mmap(NULL,       // Let the kernel decide the placement
                   HK_SPAN,    // Same length as the mapped region
                   PROT_READ,  // Read-only
                   MAP_SHARED, // Shared mapping: operate on the target region
                   fd,         // File descriptor for /dev/mem
                   HK_BASE     // Start of mapped region
  );
  if (map == MAP_FAILED) {
    perror("Failed to map memory with mmap.\n");
    return 1;
  }

  volatile uint32_t *hk = map; // Cast the map to a uint32_t pointer

  uint64_t dna_lo = hk[HK_DNA_LO / 4];
  uint64_t dna_hi =
      hk[HK_DNA_HI / 4] & 0x1FFFFFFu; // Zero out bits 31:25, keeping 24:0

  uint64_t dna = (dna_hi << 32) | dna_lo;
  printf("device DNA: 0x%015" PRIx64 "\n", dna);

  return 0;
}
