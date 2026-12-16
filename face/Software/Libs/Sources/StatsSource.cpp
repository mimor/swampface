#include "StatsSource.hpp"
#include "StatsFormat.hpp"

extern "C" {
#include "core_json.h"
}

#include <cstring>

namespace Stats
{

namespace
{

constexpr uint32_t kSecondsPerMinute = 60;

/// Finds a value by its dotted path, e.g. "rank.score".
bool find(const char *text, size_t len, const char *query,
          const char *&value, size_t &valueLen, JSONTypes_t &type)
{
  return JSON_SearchConst(text, len, query, std::strlen(query),
                          &value, &valueLen, &type) == JSONSuccess;
}

bool present(const char *text, size_t len, const char *query)
{
  const char *value = nullptr;
  size_t valueLen = 0;
  JSONTypes_t type;
  return find(text, len, query, value, valueLen, type);
}

/// A whole number from 0 to UINT32_MAX; anything else (a string, a fraction,
/// a negative or an overflow) is refused rather than read as zero.
bool getUint(const char *text, size_t len, const char *query, uint32_t &out)
{
  const char *value = nullptr;
  size_t valueLen = 0;
  JSONTypes_t type;
  if (!find(text, len, query, value, valueLen, type) ||
      (type != JSONNumber) || (valueLen == 0)) {
    return false;
  }

  uint64_t n = 0;
  for (size_t i = 0; i < valueLen; i++) {
    const char c = value[i];
    if ((c < '0') || (c > '9')) {
      return false;
    }
    n = (n * 10u) + static_cast<uint64_t>(c - '0');
    if (n > UINT32_MAX) {
      return false;
    }
  }
  out = static_cast<uint32_t>(n);
  return true;
}

/// A string, copied null-terminated and cut to fit on a UTF-8 boundary. The
/// two escapes a name could plausibly hold are decoded; any other escape
/// becomes '?', which is also what the face's font shows for a glyph it lacks.
bool getString(const char *text, size_t len, const char *query,
               char *out, size_t size)
{
  const char *value = nullptr;
  size_t valueLen = 0;
  JSONTypes_t type;
  if (!find(text, len, query, value, valueLen, type) ||
      (type != JSONString) || (size == 0)) {
    return false;
  }

  size_t n = 0;
  for (size_t i = 0; (i < valueLen) && ((n + 1) < size); i++) {
    char c = value[i];
    if ((c == '\\') && ((i + 1) < valueLen)) {
      const char next = value[++i];
      if ((next == '"') || (next == '\\') || (next == '/')) {
        c = next;
      } else {
        c = '?';
        if (next == 'u') {
          i += 4;
        }
      }
    }
    out[n++] = c;
  }

  // Never leave half a multi-byte character at the end.
  if ((n > 0) && ((static_cast<unsigned char>(out[n - 1]) & 0x80u) != 0u)) {
    size_t start = n - 1;
    while ((start > 0) &&
           ((static_cast<unsigned char>(out[start]) & 0xC0u) == 0x80u)) {
      start--;
    }
    const unsigned char lead = static_cast<unsigned char>(out[start]);
    const size_t want = (lead >= 0xF0u) ? 4u : (lead >= 0xE0u) ? 3u :
                        (lead >= 0xC0u) ? 2u : 1u;
    if ((n - start) < want) {
      n = start;
    }
  }
  out[n] = '\0';
  return true;
}

} // namespace

bool parseStats(const char *text, size_t len, StatsSource::Parsed &out)
{
  if ((text == nullptr) || (len == 0) ||
      (JSON_Validate(text, len) != JSONSuccess)) {
    return false;
  }

  StatsSource::Parsed p;
  uint32_t version = 0;
  if (!getUint(text, len, "v", version) || (version != StatsSource::kVersion) ||
      !getUint(text, len, "ts", p.fetchedAt) ||
      !getUint(text, len, "interval", p.intervalMin) || (p.intervalMin == 0)) {
    return false;
  }

  // Each section is optional, but a section that is there must be whole.
  if (present(text, len, "rank")) {
    if (!getUint(text, len, "rank.score", p.score) ||
        !getString(text, len, "rank.tier", p.rankTier, sizeof(p.rankTier))) {
      return false;
    }
    p.hasRank = true;
  }

  if (present(text, len, "pass")) {
    if (!getUint(text, len, "pass.tier", p.passTier) ||
        !getUint(text, len, "pass.of", p.passTiers) ||
        !getUint(text, len, "pass.into", p.passInto) ||
        !getUint(text, len, "pass.span", p.passSpan)) {
      return false;
    }
    p.hasPass = true;
  }

  out = p;
  return true;
}

bool isStale(uint32_t fetchedAt, uint32_t intervalMin, uint32_t nowUtc)
{
  // A fetch time ahead of the watch's clock is a clock disagreement, not old
  // stats, so it reads as fresh.
  if (nowUtc <= fetchedAt) {
    return false;
  }
  const uint64_t limit = 2ull * intervalMin * kSecondsPerMinute;
  return static_cast<uint64_t>(nowUtc - fetchedAt) > limit;
}

StatsSource::StatsSource(const SDK::Kernel &kernel, const char *path)
  : mKernel(kernel), mPath(path), mBuf{}, mLast{}, mHaveLast(false)
{
}

StatsSource::Read StatsSource::readFile(size_t &len)
{
  auto file = mKernel.fs.file(mPath);
  if (!file || !file->open(false, false)) {
    return Read::Missing;
  }

  const size_t size = file->size();
  bool ok = (size > 0) && (size <= sizeof(mBuf));
  size_t got = 0;
  if (ok) {
    ok = file->read(mBuf, size, got) && (got == size);
  }
  file->close();

  len = got;
  return ok ? Read::Ok : Read::Malformed;
}

Snapshot StatsSource::poll(uint32_t nowUtc)
{
  Snapshot s;

  size_t len = 0;
  const Read read = readFile(len);
  if (read == Read::Missing) {
    mHaveLast = false;
    s.state = State::NoStats;
    return s;
  }

  Parsed parsed;
  if ((read == Read::Ok) && parseStats(mBuf, len, parsed)) {
    mLast = parsed;
    mHaveLast = true;
  } else if (!mHaveLast) {
    s.state = State::Unreadable;
    return s;
  }

  const Parsed &p = mLast;
  if (isStale(p.fetchedAt, p.intervalMin, nowUtc)) {
    s.state = State::Stale;
    formatAge(nowUtc - p.fetchedAt, s.age, sizeof(s.age));
  } else {
    s.state = State::Fresh;
  }

  s.hasRank = p.hasRank;
  if (p.hasRank) {
    formatShortScore(p.score, s.score, sizeof(s.score));
    std::memcpy(s.rankTier, p.rankTier, sizeof(s.rankTier));
  }

  s.hasPass = p.hasPass;
  if (p.hasPass) {
    formatPassTier(p.passTier, s.passTier, sizeof(s.passTier));
    // A span of 0 is the top tier, with nothing left to earn: a full ring.
    if ((p.passSpan == 0u) || (p.passInto >= p.passSpan)) {
      s.passPermille = 1000;
    } else {
      s.passPermille = static_cast<uint16_t>(
        (static_cast<uint64_t>(p.passInto) * 1000u) / p.passSpan);
    }
  }

  return s;
}

} // namespace Stats
