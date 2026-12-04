#pragma once
#include <stddef.h>
namespace MemoryBudget {
// Headroom for standard 16 KiB TLS records, SSL/X509 contexts and temporaries.
inline bool handshake(size_t heap, size_t largestBlock) {
  return heap>=32000 && largestBlock>=20000;
}
// MQTT is created only after TLS releases the handshake-only X509 validator.
inline bool mqtt(size_t heap, size_t largestBlock) {
  // Largest allocation is MQTT's 4096-byte receive buffer plus terminator.
  // Include allocator overhead; the transmit buffer is allocated separately.
  return heap>=10000 && largestBlock>=4352;
}
}
