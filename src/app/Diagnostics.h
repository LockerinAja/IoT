#pragma once
// Log ringkas ke Serial setiap 10 detik: jaringan, memori, sensor, pendingin.
// Dipakai untuk memantau apakah RAM stabil di perangkat.
#include <stdint.h>

#include "AccessController.h"
#include "BoxController.h"
#include "EventReporter.h"
#include "storage/ConfigStore.h"

namespace Diagnostics {

// Cetak alasan reset terakhir dan memori awal. Panggil di akhir setup().
void printBoot();

// Cetak status bila sudah waktunya.
void tick(uint32_t nowMs, const BoxController& box, const AccessController& access, const ConfigStore& config,
          const EventReporter& events, const Sensors& sensors);

}  // namespace Diagnostics
