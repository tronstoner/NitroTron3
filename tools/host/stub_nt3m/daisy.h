#pragma once
// Host stub of the libDaisy surface used by pedals/nitrotron3/main.cpp,
// pedals/nitrotron3m/main.cpp and pedals/nitrotron3/preset_system.h — for
// tools/host/nt3m_ab.cpp only (the other host tests use tools/host/stub/).
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>

#define DSY_SDRAM_BSS
#define DTCM_MEM_SECTION

#define REV_ID_V 0x2003U
static inline uint32_t HAL_GetREVID() { return REV_ID_V; }
// FPSCR (flush-to-zero) has no host equivalent here: x86 SSE keeps denormals,
// for BOTH sides of the A/B, so the comparison is unaffected.
static inline uint32_t __get_FPSCR() { return 0; }
static inline void __set_FPSCR(uint32_t) {}

namespace daisy {

struct Pin { int port = 0, pin = 0; };
// Flash memory: a plain array the test provides (nullptr = never used). Like the
// chip: Erase works on 4 KB sectors, Write can only clear bits.
struct QSPIHandle {
  inline static uint8_t* mem = nullptr;
  inline static long     cut = -1;      // >= 0: power fails after this many more bytes
  static void Power() { if (cut >= 0 && cut-- == 0) std::_Exit(9); }
  void* GetData(uint32_t offset) { return mem + offset; }
  void Erase(uint32_t a, uint32_t b) { for (a &= ~0xFFFu; a < ((b + 0xFFFu) & ~0xFFFu); a++) { Power(); mem[a] = 0xFF; } }
  void Write(uint32_t a, uint32_t n, uint8_t* d) { for (uint32_t i = 0; i < n; i++) { Power(); mem[a + i] &= d[i]; } }
};

// USB serial: what the pedal sends goes to `sink` (false = busy), the test calls `on_receive`.
struct UsbHandle {
  enum class Result { OK, ERR };
  enum UsbPeriph { FS_INTERNAL };
  typedef void (*ReceiveCallback)(uint8_t*, uint32_t*);
  inline static ReceiveCallback on_receive = nullptr;
  inline static bool (*sink)(const uint8_t*, size_t) = nullptr;
  void SetReceiveCallback(ReceiveCallback cb, UsbPeriph) { on_receive = cb; }
  Result TransmitInternal(uint8_t* d, size_t n) { return sink && sink(d, n) ? Result::OK : Result::ERR; }
};

class Led {
 public:
  void Init(Pin, bool, float = 1000.f) {}
  void Set(float v) { v_ = v; }
  void Update() {}
  float v_ = 0.f;
};

struct System {
  enum class BootloaderMode { STM = 0, DAISY, DAISY_SKIP_TIMEOUT, DAISY_INFINITE_TIMEOUT };
  static uint32_t now_ms;
  enum MemoryRegion { INTERNAL_FLASH = 0 };
  static MemoryRegion GetProgramMemoryRegion() { return INTERNAL_FLASH; }
  static uint32_t GetNow() { return now_ms; }
  static uint32_t GetUs() { return now_ms * 1000u; }
  static void Delay(uint32_t) {}
  inline static void (*on_reset)(BootloaderMode) = nullptr;
  static void ResetToBootloader(BootloaderMode m = BootloaderMode::STM) {
    if (on_reset) on_reset(m);
    std::fprintf(stderr, "host stub: unexpected ResetToBootloader\n");
    std::exit(3);
  }
};

struct AudioHandle {
  typedef const float* const* InputBuffer;
  typedef float** OutputBuffer;
  typedef void (*AudioCallback)(InputBuffer in, OutputBuffer out, size_t size);
};

struct SaiHandle {
  struct Config {
    enum class SampleRate { SAI_8KHZ, SAI_16KHZ, SAI_32KHZ, SAI_48KHZ, SAI_96KHZ };
  };
};

class CpuLoadMeter {
 public:
  void Init(float, size_t, float = 1.f) {}
  void OnBlockStart() {}
  void OnBlockEnd() {}
  float GetMaxCpuLoad() const { return 0.f; }
  float GetAvgCpuLoad() const { return 0.f; }
  void Reset() {}
};

}  // namespace daisy

static inline void dsy_dma_invalidate_cache_for_buffer(uint8_t*, size_t) {}
