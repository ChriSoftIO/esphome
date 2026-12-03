#include "esphome/components/hygrostat/hygrostat_logic.h"
#include <cassert>
#include <cmath>
#include <cstdint>
using esphome::hygrostat::HygrostatLogic;
int main() {
  HygrostatLogic zero(0, 0, 0, 0);
  assert(zero.update(0, true, 49, 50));
  assert(!zero.update(1, true, 50, 50));
  assert(!zero.update(2, true, 50, 50));
  assert(!zero.update(3, true, 50, 50));
  // Tiny tolerances can round both floating-point thresholds to the target.
  HygrostatLogic rounded(1e-8f, 1e-8f, 0, 0);
  assert(rounded.update(0, true, 49, 50));
  assert(!rounded.update(1, true, 50, 50));
  assert(!rounded.update(2, true, 50, 50));
  HygrostatLogic h(2, 3, 1000, 2000);
  assert(!h.update(0, true, NAN, 50));
  assert(!h.update(1999, true, 47, 50));
  assert(h.update(2000, true, 48, 50));
  assert(h.update(2500, true, 53, 50));
  assert(!h.update(3000, true, 53, 50));
  assert(!h.update(3100, true, 47, 50));
  assert(!h.update(3200, true, NAN, 50));
  assert(!h.update(4999, true, 47, 50));
  assert(h.update(5000, true, 47, 50));
  assert(!h.update(5001, false, 47, 50));
  assert(!h.update(7001, true, INFINITY, 50));
}
