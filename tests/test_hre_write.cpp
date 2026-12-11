// Host test for esphome/hre_write.h (the read-write part of the HRE firmware):
//   g++ -std=c++20 -Wall -Wextra -Werror -I esphome tests/test_hre_write.cpp -o /tmp/t && /tmp/t
// What must hold: only the approved positions can be written, only inside the ranges of the
// installation manual, never without the allow switch, the read-back decides the outcome, and
// hre_ids.h (the read-only part) contains no write command at all.
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

#include "hre_write.h"

static int failures = 0;
#define CHECK(cond)                                                      \
  do {                                                                   \
    if (!(cond)) {                                                       \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
      failures++;                                                        \
    }                                                                    \
  } while (0)

// "V?" and "V1" replies of the HRE 28/24 A (IC3 V2.56), as read on 9 December 2026.
static const uint8_t V_REPLY[32] = {0x01, 0x00, 0x3C, 0x37, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1E,
                                    0x64, 0x19, 0xF9, 0x19, 0x03, 0x01, 0x00, 0x01, 0x01, 0x19, 0x19,
                                    0x1E, 0x01, 0x32, 0x2E, 0x55, 0x00, 0x05, 0x00, 0x32, 0x00};
static const uint8_t V1_REPLY[32] = {0x55, 0x19, 0x96, 0x32, 0x00, 0x00, 0x00, 0x01, 0x32, 0x1E, 0x1E,
                                     0x01, 0x32, 0x02, 0x34, 0x00, 0x5A, 0x4F, 0x14, 0x32, 0x3C, 0x1E,
                                     0x00, 0xFF, 0xFF, 0x41, 0x00, 0x00, 0x00, 0x00, 0x5A, 0xFF};

static void reset() {
  std::memset(hre::limit_set, 0, sizeof hre::limit_set);
  std::memset(hre::param_known, 0, sizeof hre::param_known);
  std::memset(hre::param_cache, 0, sizeof hre::param_cache);
  hre::write_request = {};
  hre::write_verify = {};
  hre::write_status = "Geen";
  hre::write_settling = false;
}

static void read_all() {
  hre::record_params(V_REPLY, false);
  hre::record_params(V1_REPLY, true);
}

static bool status_has(const char *text) { return hre::write_status.find(text) != std::string::npos; }

// A serial port that records what is written and holds some stale bytes to be flushed.
struct FakeUart {
  int stale = 0;
  size_t written = 0;
  uint8_t out[16] = {};
  int available() { return stale; }
  bool read_byte(uint8_t *b) {
    *b = 0;
    stale--;
    return true;
  }
  void write_array(const uint8_t *data, size_t n) {
    std::memcpy(out + written, data, n);
    written += n;
  }
};

int main() {
  using hre::WriteCheck;

  // The list of writable positions is the contract: nothing else may ever be added silently.
  const uint8_t approved[] = {1, 2, 3, 10, 15, 20, 22, 28, 38, 51, 52};
  CHECK(sizeof(hre::WRITABLE) / sizeof(hre::WRITABLE[0]) == sizeof(approved));
  for (uint8_t p : approved)
    CHECK(hre::find_writable(p) != nullptr);
  // Not approved: manual parameters 1, 2, 4, 5, d, h, F, F., b, C, A, o., E., P., q ... and the rest.
  for (uint8_t p : {0, 4, 5, 8, 9, 11, 12, 17, 18, 19, 21, 23, 24, 25, 26, 27, 29, 30, 31, 32, 48, 53, 58, 62, 63})
    CHECK(hre::find_writable(p) == nullptr);

  // Nothing is written before the value has been read from the boiler.
  reset();
  CHECK(!hre::request_write(20, 22, true));
  CHECK(status_has("nog niet"));
  CHECK(hre::check_write(20, 22) == WriteCheck::NOT_READ);

  read_all();
  CHECK(hre::cached(20) == 25.0f);  // parameter c
  CHECK(hre::cached(13) == -7.0f);  // signed in "V?"
  CHECK(hre::cached(51) == 50.0f);  // parameter c., from "V1"
  CHECK(std::isnan(hre::cached(31)));

  // Never without the switch.
  CHECK(!hre::request_write(20, 22, false));
  CHECK(status_has("Geblokkeerd"));
  CHECK(!hre::write_request.active);

  // Positions that are not approved are refused even when everything else is fine.
  for (uint8_t p : {4, 8, 23, 31, 63})
    CHECK(hre::check_write(p, 1) == WriteCheck::NOT_WRITABLE);
  CHECK(!hre::request_write(4, 5, true));
  CHECK(status_has("niet instelbaar"));

  // Ranges of the manual (7.2).
  CHECK(hre::check_write(3, 40) == WriteCheck::OK);
  CHECK(hre::check_write(3, 65) == WriteCheck::OK);
  CHECK(hre::check_write(3, 39) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(3, 66) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(20, 20) == WriteCheck::OK);
  CHECK(hre::check_write(20, 19) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(20, 51) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(28, 15) == WriteCheck::OK);
  CHECK(hre::check_write(28, 16) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(28, -1) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(38, 16) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(15, 16) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(22, 9) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(22, 61) == WriteCheck::OUT_OF_RANGE);
  CHECK(hre::check_write(1, 3) == WriteCheck::OUT_OF_RANGE);

  // Ranges that depend on another parameter: c <= 3 (30), 3 >= c (25), c. <= 3. (60), 3. >= c.
  CHECK(hre::check_write(20, 30) == WriteCheck::OK);
  CHECK(hre::check_write(20, 31) == WriteCheck::PARTNER_CONFLICT);
  CHECK(hre::check_write(10, 25) == WriteCheck::OK);
  CHECK(hre::check_write(10, 24) == WriteCheck::PARTNER_CONFLICT);
  CHECK(hre::check_write(51, 60) == WriteCheck::OK);
  CHECK(hre::check_write(51, 61) == WriteCheck::PARTNER_CONFLICT);
  CHECK(hre::check_write(52, 50) == WriteCheck::OK);
  CHECK(hre::check_write(52, 49) == WriteCheck::PARTNER_CONFLICT);
  CHECK(hre::check_write(2, 90) == WriteCheck::OK);  // parameter 5. = 90
  hre::param_cache[48] = 80;
  CHECK(hre::check_write(2, 81) == WriteCheck::PARTNER_CONFLICT);
  CHECK(hre::check_write(2, 80) == WriteCheck::OK);
  hre::param_known[48] = false;
  CHECK(hre::check_write(2, 60) == WriteCheck::PARTNER_UNKNOWN);

  // Limits from the configuration narrow the range, and can never widen it beyond the manual.
  reset();
  read_all();
  CHECK(hre::set_limits(3, 50, 60));
  CHECK(hre::check_write(3, 50) == WriteCheck::OK);
  CHECK(hre::check_write(3, 60) == WriteCheck::OK);
  CHECK(hre::check_write(3, 49) == WriteCheck::OUT_OF_RANGE);  // inside the manual (40-65), outside the limit
  CHECK(hre::check_write(3, 61) == WriteCheck::OUT_OF_RANGE);
  CHECK(!hre::request_write(3, 61, true));
  CHECK(status_has("valt buiten 50-60"));
  CHECK(!hre::set_limits(3, 30, 70));  // wider than the manual: cut back, reported
  CHECK(hre::check_write(3, 40) == WriteCheck::OK && hre::check_write(3, 65) == WriteCheck::OK);
  CHECK(hre::check_write(3, 39) == WriteCheck::OUT_OF_RANGE && hre::check_write(3, 66) == WriteCheck::OUT_OF_RANGE);
  CHECK(!hre::set_limits(3, 70, 80));  // entirely outside the manual: the manual's range stays
  CHECK(hre::check_write(3, 40) == WriteCheck::OK);
  CHECK(!hre::set_limits(3, 60, 50));  // min above max
  CHECK(!hre::set_limits(4, 0, 10));   // not a writable position
  CHECK(hre::check_write(4, 5) == WriteCheck::NOT_WRITABLE);
  // A limit does not replace the dependency check: c may not exceed parameter 3 (30) even inside its limits.
  CHECK(hre::set_limits(20, 20, 40));
  CHECK(hre::check_write(20, 40) == WriteCheck::PARTNER_CONFLICT);
  CHECK(hre::check_write(20, 30) == WriteCheck::OK);
  reset();
  read_all();

  // The command: 'P', position, value; no CR, no checksum.
  uint8_t msg[3];
  hre::encode_write(20, 22, msg);
  CHECK(msg[0] == 'P' && msg[1] == 20 && msg[2] == 22);
  hre::encode_write(51, 40, msg);
  CHECK(msg[0] == 'P' && msg[1] == 51 && msg[2] == 40);

  // Confirmed: the boiler reports the new value on the next read.
  reset();
  read_all();
  CHECK(hre::request_write(20, 22, true));
  CHECK(hre::write_request.active && hre::write_request.pos == 20 && hre::write_request.value == 22);
  CHECK(!hre::request_write(28, 8, true));  // one write at a time
  CHECK(status_has("Wacht"));
  hre::write_sent(1000);
  CHECK(!hre::write_request.active && hre::write_verify.pending);
  CHECK(!hre::request_write(28, 8, true));  // still waiting for the read-back
  uint8_t v_after[32];
  std::memcpy(v_after, V_REPLY, 32);
  v_after[20] = 22;
  CHECK(!hre::record_params(V1_REPLY, true));  // another group: not the confirmation
  CHECK(hre::write_verify.pending);
  CHECK(!hre::record_params(v_after, false));
  CHECK(!hre::write_verify.pending);
  CHECK(status_has("Bevestigd"));
  CHECK(hre::cached(20) == 22.0f);

  // Not confirmed: one more read, then the outcome is "Mislukt" and later writes are possible again.
  reset();
  read_all();
  CHECK(hre::request_write(20, 22, true));
  hre::write_sent(0);
  CHECK(hre::record_params(V_REPLY, false));  // old value: read again
  CHECK(hre::write_verify.pending);
  CHECK(!hre::record_params(V_REPLY, false));
  CHECK(!hre::write_verify.pending);
  CHECK(status_has("Mislukt"));
  CHECK(hre::request_write(20, 22, true));

  // Extended position: confirmed by "V1", not by "V?".
  reset();
  read_all();
  CHECK(hre::request_write(51, 40, true));
  hre::write_sent(0);
  CHECK(!hre::record_params(V_REPLY, false));
  CHECK(hre::write_verify.pending);
  uint8_t v1_after[32];
  std::memcpy(v1_after, V1_REPLY, 32);
  v1_after[51 - 32] = 40;
  CHECK(!hre::record_params(v1_after, true));
  CHECK(!hre::write_verify.pending && status_has("Bevestigd"));

  // No answer to the read-back: give up after a minute.
  reset();
  read_all();
  CHECK(hre::request_write(28, 8, true));
  hre::write_sent(1000);
  hre::write_verify_timeout(60000);
  CHECK(hre::write_verify.pending);
  hre::write_verify_timeout(61001);
  CHECK(!hre::write_verify.pending);
  CHECK(status_has("geen antwoord"));

  // The poll loop hook: nothing queued, nothing sent.
  reset();
  read_all();
  {
    FakeUart uart;
    CHECK(hre::write_tick(&uart, 5000, true) == hre::WRITE_IDLE);
    CHECK(uart.written == 0);
  }
  // A queued write: stale bytes are flushed, exactly 'P' + position + value goes out, the group to
  // read back is reported, and the loop stays quiet for 300 ms.
  {
    FakeUart uart;
    uart.stale = 5;
    CHECK(hre::request_write(20, 22, true));
    CHECK(hre::write_tick(&uart, 5000, true) == hre::WRITE_SENT_PARAMS);
    CHECK(uart.stale == 0);
    CHECK(uart.written == 3 && uart.out[0] == 'P' && uart.out[1] == 20 && uart.out[2] == 22);
    CHECK(hre::write_verify.pending && !hre::write_request.active);
    CHECK(hre::write_tick(&uart, 5299, true) == hre::WRITE_BUSY);
    CHECK(hre::write_tick(&uart, 5300, true) == hre::WRITE_IDLE);
    CHECK(uart.written == 3);
  }
  // An extended position is read back from "V1".
  reset();
  read_all();
  {
    FakeUart uart;
    CHECK(hre::request_write(38, 1, true));
    CHECK(hre::write_tick(&uart, 0, true) == hre::WRITE_SENT_EXT);
    CHECK(uart.out[0] == 'P' && uart.out[1] == 38 && uart.out[2] == 1);
  }
  // Boiler not connected: the queued write is dropped, nothing is sent.
  reset();
  read_all();
  {
    FakeUart uart;
    CHECK(hre::request_write(28, 8, true));
    CHECK(hre::write_tick(&uart, 0, false) == hre::WRITE_BUSY);
    CHECK(uart.written == 0 && !hre::write_request.active);
    CHECK(status_has("geen verbinding"));
  }

  // Entities follow the boiler: published once per change, and again on request.
  reset();
  read_all();
  static int published = 0;
  static float last_value = 0;
  hre::writable_published[28] = false;
  hre::writable_publisher[28] = [](float v) {
    published++;
    last_value = v;
  };
  hre::publish_writables();
  CHECK(published == 1 && last_value == 5.0f);
  hre::publish_writables();
  CHECK(published == 1);  // unchanged: no second publish
  hre::republish_writable(28);
  CHECK(published == 2);
  hre::publish_status();  // no publisher registered: must not crash
  static std::string seen;
  hre::status_publisher = [](const std::string &s) { seen = s; };
  hre::status_published = false;
  hre::write_status = "Bevestigd: test";
  hre::publish_status();
  CHECK(seen == "Bevestigd: test");

  // Tapcomfort: 0/1/2 = Uit/Eco/Aan.
  CHECK(std::strcmp(hre::comfort_text(0), "Uit") == 0);
  CHECK(std::strcmp(hre::comfort_text(1), "Eco") == 0);
  CHECK(std::strcmp(hre::comfort_text(2), "Aan") == 0);
  CHECK(hre::comfort_text(3) == nullptr);
  CHECK(hre::comfort_text(NAN) == nullptr);
  CHECK(hre::comfort_value("Uit") == 0 && hre::comfort_value("Eco") == 1 && hre::comfort_value("Aan") == 2);
  CHECK(hre::comfort_value("?") == -1);
  reset();
  read_all();
  CHECK(!hre::request_write(1, hre::comfort_value("?"), true));  // -1 is out of range

  // The read-only part cannot write: hre_ids.h has no write command and does not define HRE_WRITE_H.
  {
    std::ifstream f("esphome/hre_ids.h");
    std::stringstream ss;
    ss << f.rdbuf();
    const std::string text = ss.str();
    CHECK(!text.empty());
    CHECK(text.find("HRE_WRITE_H") == std::string::npos);
    CHECK(text.find("write_array") == std::string::npos);
    CHECK(text.find("encode_write") == std::string::npos);
    CHECK(text.find("{'P'") == std::string::npos);  // no command array starting with 'P'
  }

  if (failures == 0)
    std::printf("OK\n");
  return failures == 0 ? 0 : 1;
}
