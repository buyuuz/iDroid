// SPDX-License-Identifier: GPL-3.0-or-later
#include "frame_hint.hpp"
#include <cassert>
#include <cerrno>

static int graphics, standard, released, closed, result, reports;
static size_t count;
static int token;
static void log_line(const char*, ...) {}

static void check(bool enabled, bool complete, int cap, int rc) {
  graphics = standard = released = closed = reports = 0;
  result = rc;
  static int limit;
  limit = cap;
  FrameHint::Seams s{};
  s.threads = [] { return std::vector<int32_t>{1, 2, 3}; };
  s.self = [] { return 3; };
  s.thread_kind = [](int32_t) { return FrameHint::ThreadKind::kHost; };
  s.max_threads = [](void*) { return limit; };
  s.create = [](void*, const int32_t*, size_t n, int64_t) -> void* {
    ++standard;
    count = n;
    return &token;
  };
  s.close = [](void*) { ++closed; };
  s.update_target = [](void*, int64_t) { return 0; };
  s.report = [](void*, int64_t) { ++reports; return 0; };
  auto& g = s.graphics;
  g.make = []() -> void* { return &token; };
  g.release = [](void*) { ++released; };
  g.threads = [](void*, const pid_t* ids, size_t n) {
    count = n;
    if (n < 3) assert(ids[0] == 3);
  };
  g.target = [](void*, int64_t t) { assert(t > 0); };
  if (complete) g.enable = [](void*, bool on) { assert(on); };
  g.create = [](void*, void*, void** out) { ++graphics; *out = &token; return result; };
  FrameHint hint(log_line, s, &token);
  hint.report(4000000, 16666667, enabled);
  hint.report(4000000, 16666667, enabled);
  const bool attempt = enabled && complete && cap > 0;
  assert(graphics == attempt && released == graphics);
  assert(standard == (!attempt || rc != 0));
  assert(closed == (attempt && rc != 0));
  assert(count == static_cast<size_t>(attempt ? std::min(cap, 3) : 3) && reports == 2);
}

int main() {
  check(false, true, 2, 0);
  check(true, false, 2, 0);
  check(true, true, 0, 0);
  check(true, true, 2, 0);
  check(true, true, 8, 0);
  check(true, true, 1, EBUSY);
}
