#pragma once
// Antrean event FIFO di flash (ring buffer 100 slot, sesuai kontrak).
// RAM hanya menyimpan posisi head/count; isi event tetap di file.
#include <stdint.h>

#include "protocol/Types.h"

class EventQueue {
 public:
  // Buka / buat file antrean. false bila flash bermasalah.
  bool begin();

  // Tambah event di belakang. Bila penuh, event paling lama dibuang.
  bool push(const EventRecord& event);

  // Baca event paling depan tanpa menghapus. false bila kosong.
  bool peek(EventRecord& out);

  // Hapus event paling depan (setelah berhasil terkirim).
  bool pop();

  uint8_t size() const { return header_.count; }

 private:
  struct Header {
    uint32_t magic;
    uint8_t head;
    uint8_t count;
  };

  // Tulis header ke awal file.
  bool writeHeader();

  // Posisi byte slot ke-index di dalam file.
  static uint32_t slotOffset(uint8_t index);

  Header header_ = {0, 0, 0};
  bool ready_ = false;
};
