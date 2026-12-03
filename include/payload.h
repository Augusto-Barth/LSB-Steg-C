#ifndef PAYLOAD_H
#define PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

// Serialized layout (all multi-byte fields big-endian, bits MSB first):
//   magic (1) | flags (1) | length (4) | data (length)
#define PAYLOAD_MAGIC 0xA5
#define PAYLOAD_HEADER_SIZE 6

typedef struct payload {
  uint8_t magic;
  uint8_t flags;  // reserved (e.g. bit 0 = deflated)
  uint32_t length;  // size of data in bytes
  uint8_t* data;    // owned by the payload
} payload_t;

// All functions returning int return 0 on success and -1 on failure.

// Copies len bytes of data into a new payload.
int payload_init(payload_t* p, const uint8_t* data, size_t len);

// Reads a whole file (binary) into a new payload.
int payload_load_file(payload_t* p, const char* path);

// Writes p->data to a file (binary).
int payload_write_file(const payload_t* p, const char* path);

// Fills the header fields from PAYLOAD_HEADER_SIZE bytes. Fails if the magic
// does not match. Does not allocate p->data.
int payload_parse_header(payload_t* p, const uint8_t hdr[PAYLOAD_HEADER_SIZE]);

// Allocates p->data for p->length bytes (zeroed). Call after parse_header.
int payload_alloc_data(payload_t* p);

// Total size in bits of the serialized form (header + data).
uint64_t payload_total_bits(const payload_t* p);

// Returns bit i (0 or 1) of the serialized form.
int payload_get_bit(const payload_t* p, uint64_t i);

void payload_free(payload_t* p);

#endif  // PAYLOAD_H
