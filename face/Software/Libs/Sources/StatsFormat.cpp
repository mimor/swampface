#include "StatsFormat.hpp"

namespace Stats
{

namespace
{

/// Appends to a null-terminated buffer, never past its end.
class Writer
{
public:
  Writer(char *buf, size_t size)
    : mBuf(buf), mSize(size), mLen(0)
  {
    if (mSize > 0) {
      mBuf[0] = '\0';
    }
  }

  void put(char c)
  {
    if ((mLen + 1) < mSize) {
      mBuf[mLen++] = c;
      mBuf[mLen] = '\0';
    }
  }

  void put(const char *s)
  {
    while (*s != '\0') {
      put(*s++);
    }
  }

  void put(uint32_t value)
  {
    char digits[10];
    size_t count = 0;
    do {
      digits[count++] = static_cast<char>('0' + (value % 10u));
      value /= 10u;
    } while (value != 0u);
    while (count > 0) {
      put(digits[--count]);
    }
  }

private:
  char  *mBuf;
  size_t mSize;
  size_t mLen;
};

struct Unit
{
  uint32_t size;
  char     suffix;
};

const Unit kUnits[] = {
  { 1000000000u, 'G' },
  { 1000000u,    'M' },
  { 1000u,       'k' },
};

} // namespace

void formatShortScore(uint32_t score, char *buf, size_t size)
{
  Writer out(buf, size);

  for (const Unit &unit : kUnits) {
    if (score < unit.size) {
      continue;
    }
    // Truncated, never rounded up: 999999 is "999k", not "1000k", and a
    // score never reads higher than it is.
    const uint32_t whole = score / unit.size;
    const uint32_t tenth = (score % unit.size) / (unit.size / 10u);
    out.put(whole);
    if ((whole < 100u) && (tenth != 0u)) {
      out.put('.');
      out.put(tenth);
    }
    out.put(unit.suffix);
    return;
  }

  out.put(score);
}

void formatAge(uint32_t seconds, char *buf, size_t size)
{
  constexpr uint32_t kMinute = 60u;
  constexpr uint32_t kHour = 60u * kMinute;
  constexpr uint32_t kDay = 24u * kHour;

  Writer out(buf, size);

  if (seconds < kHour) {
    out.put(seconds / kMinute);
    out.put('m');
  } else if (seconds < 2u * kDay) {
    out.put(seconds / kHour);
    out.put('h');
  } else {
    out.put(seconds / kDay);
    out.put('d');
  }
}

void formatPassTier(uint32_t tier, char *buf, size_t size)
{
  Writer out(buf, size);
  out.put('T');
  out.put(tier);
}

} // namespace Stats
