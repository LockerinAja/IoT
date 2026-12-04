#include "MemoryBudget.h"
#include <cassert>
int main() {
  // The two crashing snapshots must never enter a full handshake again.
  assert(!MemoryBudget::handshake(27040,22616));
  assert(!MemoryBudget::handshake(28032,23120));
  assert(!MemoryBudget::handshake(40000,19000)); // Fragmented despite free RAM.
  assert(MemoryBudget::handshake(40000,30000));
  assert(MemoryBudget::handshake(32000,20000));
  assert(!MemoryBudget::mqtt(9000,8000));
  assert(!MemoryBudget::mqtt(16000,4096));
  assert(MemoryBudget::mqtt(12000,5000)); // Separate allocations, not a 6 KiB buffer.
  assert(MemoryBudget::mqtt(10000,4352));
  assert(MemoryBudget::mqtt(12000,7000));
}
