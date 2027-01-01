// virtual_pedal.cpp — the unified pedal's complete firmware as a program on this
// computer, in real time, with its USB port on stdin / stdout. For the editor's
// tests and for trying the editor without a pedal (app/serve.ts).
//
//   virtual_pedal <flash file>      the file keeps setup and sounds, as the chip does
//
// A restart starts the program anew: exit code 10 = restart, 11 = update mode.
// Lines starting with ! are not USB but a hand on the pedal:
//   !knob <0..5> <0..1>   !sw <0..2> <0..2>   !foot <0|1> <0|1>   !input <level>
// The input is a plucked string; without !input it is silent. No audio is played.

#include <fcntl.h>
#include <poll.h>
#include <random>
#include <string>
#include <time.h>
#include <unistd.h>
#include <vector>

#define main pedal_main
#include "../../pedals/unified/main.cpp"
#undef main

uint32_t daisy::System::now_ms = 0;
daisy::AudioHandle::AudioCallback g_host_cb = nullptr;

static const char* g_file = nullptr;
static std::vector<uint8_t> g_flash(0x40000, 0xFF), g_saved;
static float g_level = 0.f;
static std::string g_line;

static void KeepFlash() {
  if (g_flash == g_saved) return;
  g_saved = g_flash;
  FILE* f = fopen(g_file, "wb");
  if (f) { fwrite(g_flash.data(), 1, g_flash.size(), f); fclose(f); }
}
static float String() {
  static std::mt19937 r{5}; static std::vector<float> b(873); static size_t p = 0, n = 0; static float lp = 0.f;
  if (n++ % 48000 == 0) { std::uniform_real_distribution<float> u(-1, 1); for (float& x : b) x = u(r); }
  lp += .5f * (b[p] - lp); b[p] = lp * .996f; const float y = b[p]; p = (p + 1) % b.size();
  return y * g_level;
}
static void Hand(const std::string& l) {
  int i = 0; float v = 0.f;
  if (sscanf(l.c_str(), "!knob %d %f", &i, &v) == 2 && i >= 0 && i < 6) hw.knob[i] = v;
  if (sscanf(l.c_str(), "!sw %d %f", &i, &v) == 2 && i >= 0 && i < 3) hw.tsw[i] = (int)v;
  if (sscanf(l.c_str(), "!foot %d %f", &i, &v) == 2 && i >= 0 && i < 2) hw.switches[clevelandmusicco::Hothouse::FOOTSWITCH_1 + i].down = v > 0.f;
  if (sscanf(l.c_str(), "!input %f", &v) == 1) g_level = v;
}
static double Seconds() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

void HostDelayMs(size_t ms) {
  static double due = Seconds();
  for (size_t k = 0; k < ms; k++) {
    float in[48], l[48], r[48]; for (float& x : in) x = String();
    const float* ip[2] = {in, in}; float* op[2] = {l, r};
    if (g_host_cb) g_host_cb(ip, op, 48);
    daisy::System::now_ms++;
  }
  char buf[4096]; ssize_t n;
  while ((n = read(0, buf, sizeof buf)) > 0)
    for (ssize_t i = 0; i < n; i++) {
      g_line += buf[i];
      if (buf[i] != '\n') continue;
      if (g_line[0] == '!') Hand(g_line);
      else if (daisy::UsbHandle::on_receive)
        for (size_t at = 0; at < g_line.size(); at += 64) {   // USB packets
          uint32_t len = (uint32_t)std::min<size_t>(64, g_line.size() - at);
          daisy::UsbHandle::on_receive((uint8_t*)&g_line[at], &len);
        }
      g_line.clear();
    }
  if (n == 0) { KeepFlash(); _exit(0); }                      // the cable is pulled
  KeepFlash();
  due += ms * 1e-3;
  const double wait = due - Seconds();
  if (wait > 0) usleep((useconds_t)(wait * 1e6)); else due = Seconds();
}

int main(int argc, char** argv) {
  if (argc < 2) return 2;
  g_file = argv[1];
  if (FILE* f = fopen(g_file, "rb")) { if (fread(g_flash.data(), 1, g_flash.size(), f) != g_flash.size()) g_flash.assign(g_flash.size(), 0xFF); fclose(f); }
  g_saved = g_flash;
  daisy::QSPIHandle::mem = g_flash.data();
  fcntl(0, F_SETFL, fcntl(0, F_GETFL) | O_NONBLOCK);
  daisy::UsbHandle::sink = [](const uint8_t* d, size_t n) { return write(1, d, n) == (ssize_t)n; };
  daisy::System::on_reset = [](daisy::System::BootloaderMode m) { KeepFlash(); _exit(m == daisy::System::BootloaderMode::DAISY_SKIP_TIMEOUT ? 10 : 11); };
  return pedal_main();
}
