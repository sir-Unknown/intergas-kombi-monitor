// Writing parameters on the Intergas Kombi Kompakt HRE. OPTIONAL: only the read-write configuration
// (intergas-hre-monitor-rw.yaml) includes this header. Without it the firmware cannot send a
// single write command: hre_ids.h and the read-only configuration contain none.
//
// Plain C++ apart from the standard library, so it can be tested on a PC (tests/test_hre_write.cpp).
//
// "P" + chr(position) + chr(value): 3 bytes, no CR, no checksum, no reply (IDS, docs/protocol.md
// 8.3). The boiler does not confirm: the value is read back with "V?"/"V1" (record_params). Only the
// positions in WRITABLE can be written, each within the range of the installation manual (Kombi
// Kompakt HRE A, section 7.2) and only after the value was read from the boiler. Not writable on
// purpose, named as in the manual: parameters 1, 2, 4, A, b, C, d, F, F., h, o., E., P. and every
// other extended parameter. Never add the burner test programs 'SL'/'Sh'/'SH'/'SQ', 'W'/'N' (clear
// counters) or 'I' (write info block).
#pragma once
#define HRE_WRITE_H  // the poll loop in intergas-hre-monitor.yaml only writes when this is defined

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>

#include "hre_ids.h"

namespace hre {

struct WritableParam {
  uint8_t pos;
  int16_t min, max;
  const char *name;
};

static const WritableParam WRITABLE[] = {
    {1, 0, 2, "Tapcomfort"},                                 // 0/1/2 = Uit/Eco/Aan; Eco = 1 seen on the boiler
    {2, 30, 90, "Max. CV-aanvoertemperatuur"},               // <= parameter 5. (position 48)
    {3, 40, 65, "Tapwatertemperatuur"},
    {10, 20, 100, "Parameter 3 max. CV-vermogen"},           // >= parameter c (position 20)
    {15, 0, 15, "Parameter 8 pompnadraaitijd CV"},
    {20, 20, 50, "Parameter c min. toerental CV"},           // <= parameter 3 (position 10)
    {22, 10, 60, "Parameter E min. aanvoertemperatuur OT-RF"},
    {28, 0, 15, "Parameter P antipendeltijd"},
    {38, 0, 15, "Parameter O. wachttijd CV-vraag"},
    {51, 15, 100, "Parameter c. min. pompcapaciteit"},       // <= parameter 3. (position 52)
    {52, 15, 100, "Parameter 3. max. pompcapaciteit"},       // >= parameter c. (position 51)
};

// Last read value per position: "V?" gives 0-30 (signed), "V1" gives 32-62 (unsigned).
inline int16_t param_cache[64];
inline bool param_known[64];
inline float cached(uint8_t pos) { return pos < 64 && param_known[pos] ? (float) param_cache[pos] : NAN; }

inline const WritableParam *find_writable(uint8_t pos) {
  for (const WritableParam &w : WRITABLE)
    if (w.pos == pos)
      return &w;
  return nullptr;
}

// Limits from the configuration (intergas-hre-write.yaml): the allowed range per position, never
// wider than the range of the manual in WRITABLE. Without set_limits the manual's range applies.
inline int16_t limit_min[64];
inline int16_t limit_max[64];
inline bool limit_set[64];
inline int effective_min(const WritableParam &w) { return limit_set[w.pos] ? limit_min[w.pos] : w.min; }
inline int effective_max(const WritableParam &w) { return limit_set[w.pos] ? limit_max[w.pos] : w.max; }

// Narrows the range of one position. Returns false when the range cannot be used as given: min above
// max or entirely outside the manual's range (then the manual's range stays), or partly outside it
// (then it is cut to the manual's range).
inline bool set_limits(uint8_t pos, int min, int max) {
  const WritableParam *w = find_writable(pos);
  if (w == nullptr || min > max)
    return false;
  const int lo = min > w->min ? min : w->min;
  const int hi = max < w->max ? max : w->max;
  if (lo > hi)
    return false;
  limit_min[pos] = (int16_t) lo;
  limit_max[pos] = (int16_t) hi;
  limit_set[pos] = true;
  return lo == min && hi == max;
}

enum class WriteCheck { OK, NOT_WRITABLE, NOT_READ, OUT_OF_RANGE, PARTNER_UNKNOWN, PARTNER_CONFLICT };

// Position of the parameter whose value limits this one (manual 7.2), or -1.
inline int partner_position(uint8_t pos) {
  switch (pos) {
    case 2: return 48;
    case 10: return 20;
    case 20: return 10;
    case 51: return 52;
    case 52: return 51;
    default: return -1;
  }
}

inline WriteCheck check_write(uint8_t pos, int value) {
  const WritableParam *w = find_writable(pos);
  if (w == nullptr)
    return WriteCheck::NOT_WRITABLE;
  if (!param_known[pos])
    return WriteCheck::NOT_READ;
  if (value < effective_min(*w) || value > effective_max(*w))
    return WriteCheck::OUT_OF_RANGE;
  const int partner = partner_position(pos);
  if (partner >= 0) {
    // 2, 20 and 51 must not exceed their partner; 10 and 52 must not go below it.
    const bool upper = pos == 2 || pos == 20 || pos == 51;
    if (!param_known[partner])
      return WriteCheck::PARTNER_UNKNOWN;
    if (upper ? value > param_cache[partner] : value < param_cache[partner])
      return WriteCheck::PARTNER_CONFLICT;
  }
  return WriteCheck::OK;
}

struct WriteRequest {
  bool active;
  uint8_t pos;
  uint8_t value;
};
struct WriteVerify {
  bool pending;
  uint8_t pos;
  int value;
  int reads;
  uint32_t sent_ms;
};
inline WriteRequest write_request{};
inline WriteVerify write_verify{};
inline std::string write_status = "Geen";

// Queues one write. Returns false (and sets write_status) when it is refused. write_tick sends it
// when no read is waiting for a reply.
inline bool request_write(uint8_t pos, int value, bool allowed) {
  char text[160];
  const WritableParam *w = find_writable(pos);
  const char *name = w != nullptr ? w->name : "?";
  if (!allowed) {
    write_status = "Geblokkeerd: zet Schrijven toestaan aan";
    return false;
  }
  if (write_request.active || write_verify.pending) {
    write_status = "Wacht: de vorige schrijfactie loopt nog";
    return false;
  }
  switch (check_write(pos, value)) {
    case WriteCheck::OK:
      break;
    case WriteCheck::NOT_WRITABLE:
      snprintf(text, sizeof(text), "Geweigerd: positie %u is niet instelbaar", (unsigned) pos);
      write_status = text;
      return false;
    case WriteCheck::NOT_READ:
      snprintf(text, sizeof(text), "Geweigerd: %s is nog niet van de ketel gelezen", name);
      write_status = text;
      return false;
    case WriteCheck::OUT_OF_RANGE:
      snprintf(text, sizeof(text), "Geweigerd: %s = %d valt buiten %d-%d", name, value, effective_min(*w),
               effective_max(*w));
      write_status = text;
      return false;
    case WriteCheck::PARTNER_UNKNOWN:
      snprintf(text, sizeof(text), "Geweigerd: positie %d is nog niet gelezen (grens voor %s)",
               partner_position(pos), name);
      write_status = text;
      return false;
    case WriteCheck::PARTNER_CONFLICT:
      snprintf(text, sizeof(text), "Geweigerd: %s = %d past niet bij de parameter op positie %d (nu %d)", name, value,
               partner_position(pos), (int) param_cache[partner_position(pos)]);
      write_status = text;
      return false;
  }
  write_request.active = true;
  write_request.pos = pos;
  write_request.value = (uint8_t) value;
  snprintf(text, sizeof(text), "Wachten op een vrij moment: %s = %d", name, value);
  write_status = text;
  return true;
}

inline void encode_write(uint8_t pos, uint8_t value, uint8_t out[3]) {
  out[0] = 'P';
  out[1] = pos;
  out[2] = value;
}

// Call right after the 3 bytes went out: from now on the next "V?"/"V1" read is the confirmation.
inline void write_sent(uint32_t now_ms) {
  char text[160];
  const WritableParam *w = find_writable(write_request.pos);
  write_verify.pending = true;
  write_verify.pos = write_request.pos;
  write_verify.value = write_request.value;
  write_verify.reads = 0;
  write_verify.sent_ms = now_ms;
  write_request.active = false;
  snprintf(text, sizeof(text), "Verstuurd: %s = %d, wacht op teruglezen", w != nullptr ? w->name : "?",
           (int) write_request.value);
  write_status = text;
}

// Stores a "V?" (ext = false) or "V1" (ext = true) reply. Returns true when the value just written
// has not arrived yet and the group should be read once more shortly.
inline bool record_params(const uint8_t *b, bool ext) {
  const size_t base = ext ? 32 : 0, n = ext ? EXT_PARAM_COUNT : PARAM_COUNT;
  for (size_t i = 0; i < n; i++) {
    param_cache[base + i] = ext ? (int16_t) b[i] : (int16_t) param(b, i);
    param_known[base + i] = true;
  }
  if (!write_verify.pending || (write_verify.pos >= 32) != ext)
    return false;
  char text[160];
  const WritableParam *w = find_writable(write_verify.pos);
  const char *name = w != nullptr ? w->name : "?";
  const int got = param_cache[write_verify.pos];
  write_verify.reads++;
  if (got == write_verify.value) {
    snprintf(text, sizeof(text), "Bevestigd: %s = %d", name, got);
    write_status = text;
    write_verify.pending = false;
    return false;
  }
  if (write_verify.reads < 2)
    return true;
  snprintf(text, sizeof(text), "Mislukt: %s meldt %d, verwacht %d", name, got, write_verify.value);
  write_status = text;
  write_verify.pending = false;
  return false;
}

// Gives up waiting for the read-back, so a missing reply cannot block later writes for good.
inline void write_verify_timeout(uint32_t now_ms) {
  if (write_verify.pending && now_ms - write_verify.sent_ms > 60000) {
    write_status = "Mislukt: geen antwoord bij het teruglezen";
    write_verify.pending = false;
  }
}

// Tapcomfort (position 1): 0/1/2 = Uit/Eco/Aan, the order IDS lists. Eco = 1 was seen on the boiler
// (panel on Eco, 9 December 2026); Uit = 0 and Aan = 2 are not confirmed yet.
inline const char *comfort_text(float v) {
  if (std::isnan(v))
    return nullptr;
  switch ((int) v) {
    case 0: return "Uit";
    case 1: return "Eco";
    case 2: return "Aan";
    default: return nullptr;
  }
}
inline int comfort_value(const std::string &s) { return s == "Uit" ? 0 : s == "Eco" ? 1 : s == "Aan" ? 2 : -1; }

// ---- Poll loop hook ----------------------------------------------------------------------------
enum WriteTick { WRITE_IDLE, WRITE_BUSY, WRITE_SENT_PARAMS, WRITE_SENT_EXT };

inline bool write_settling = false;
inline uint32_t write_sent_at = 0;

// Called by the poll loop when no read is waiting for a reply. WRITE_IDLE: carry on with the reads.
// WRITE_BUSY: do nothing this tick. WRITE_SENT_*: the write went out; read that group back.
// `Uart` needs available(), read_byte(uint8_t *) and write_array(const uint8_t *, size_t); ESPHome's
// id(uart_boiler) is a pointer to it.
template <typename Uart> inline WriteTick write_tick(Uart *uart, uint32_t now_ms, bool connected) {
  if (write_settling) {
    // IDS waits 0.1 s after a write; 300 ms here, then the read-back.
    if (now_ms - write_sent_at < 300)
      return WRITE_BUSY;
    write_settling = false;
  }
  if (!write_request.active)
    return WRITE_IDLE;
  if (!connected) {
    write_request.active = false;
    write_status = "Geweigerd: geen verbinding met de ketel";
    return WRITE_BUSY;
  }
  uint8_t c = 0;
  while (uart->available())
    uart->read_byte(&c);
  uint8_t msg[3];
  encode_write(write_request.pos, write_request.value, msg);
  uart->write_array(msg, 3);
  const bool ext = write_request.pos >= 32;
  write_sent(now_ms);
  write_settling = true;
  write_sent_at = now_ms;
  return ext ? WRITE_SENT_EXT : WRITE_SENT_PARAMS;
}

// ---- Entities ----------------------------------------------------------------------------------
// intergas-hre-write.yaml registers one publisher per writable position and one for the status text
// at boot; the poll loop and the status interval call these so that the entities follow the boiler.
inline std::function<void(float)> writable_publisher[64];
inline float writable_last[64];
inline bool writable_published[64];

inline void publish_writables() {
  for (const WritableParam &w : WRITABLE) {
    const float v = cached(w.pos);
    if (!writable_publisher[w.pos] || std::isnan(v))
      continue;
    if (writable_published[w.pos] && writable_last[w.pos] == v)
      continue;
    writable_publisher[w.pos](v);
    writable_last[w.pos] = v;
    writable_published[w.pos] = true;
  }
}

// Forget what was published for one position, so the entity is set to the boiler's value again
// (used when a change from Home Assistant was refused).
inline void republish_writable(uint8_t pos) {
  const float v = pos < 64 ? cached(pos) : NAN;
  if (pos < 64 && writable_publisher[pos] && !std::isnan(v)) {
    writable_publisher[pos](v);
    writable_last[pos] = v;
    writable_published[pos] = true;
  }
}

inline std::function<void(const std::string &)> status_publisher;
inline std::string status_last;
inline bool status_published = false;

inline void publish_status() {
  if (!status_publisher || (status_published && status_last == write_status))
    return;
  status_publisher(write_status);
  status_last = write_status;
  status_published = true;
}

}  // namespace hre
