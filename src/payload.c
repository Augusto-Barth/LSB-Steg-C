#include "payload.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t header_byte(const payload_t* p, size_t i) {
  switch (i) {
    case 0:
      return p->magic;
    case 1:
      return p->flags;
    case 2:
      return (uint8_t)(p->length >> 24);
    case 3:
      return (uint8_t)(p->length >> 16);
    case 4:
      return (uint8_t)(p->length >> 8);
    default:
      return (uint8_t)p->length;
  }
}

int payload_init(payload_t* p, const uint8_t* data, size_t len) {
  memset(p, 0, sizeof(*p));
  if (len > UINT32_MAX) return -1;

  p->magic = PAYLOAD_MAGIC;
  p->length = (uint32_t)len;
  if (payload_alloc_data(p) != 0) return -1;
  if (len) memcpy(p->data, data, len);
  return 0;
}

int payload_load_file(payload_t* p, const char* path) {
  memset(p, 0, sizeof(*p));

  FILE* fp = fopen(path, "rb");
  if (!fp) return -1;

  if (fseek(fp, 0, SEEK_END) != 0) goto fail;
  long size = ftell(fp);
  if (size < 0 || fseek(fp, 0, SEEK_SET) != 0) goto fail;

  uint8_t* buf = malloc(size ? (size_t)size : 1);
  if (!buf) goto fail;

  if (fread(buf, 1, (size_t)size, fp) != (size_t)size) {
    free(buf);
    goto fail;
  }
  fclose(fp);

  int rc = payload_init(p, buf, (size_t)size);
  free(buf);
  return rc;

fail:
  fclose(fp);
  return -1;
}

int payload_write_file(const payload_t* p, const char* path) {
  FILE* fp = fopen(path, "wb");
  if (!fp) return -1;

  int rc = 0;
  if (p->length && fwrite(p->data, 1, p->length, fp) != p->length) rc = -1;
  if (fclose(fp) != 0) rc = -1;
  return rc;
}

int payload_parse_header(payload_t* p, const uint8_t hdr[PAYLOAD_HEADER_SIZE]) {
  if (hdr[0] != PAYLOAD_MAGIC) return -1;

  p->magic = hdr[0];
  p->flags = hdr[1];
  p->length = ((uint32_t)hdr[2] << 24) | ((uint32_t)hdr[3] << 16) |
              ((uint32_t)hdr[4] << 8) | (uint32_t)hdr[5];
  p->data = NULL;
  return 0;
}

int payload_alloc_data(payload_t* p) {
  p->data = calloc(p->length ? p->length : 1, 1);
  return p->data ? 0 : -1;
}

uint64_t payload_total_bits(const payload_t* p) {
  return ((uint64_t)PAYLOAD_HEADER_SIZE + p->length) * 8;
}

int payload_get_bit(const payload_t* p, uint64_t i) {
  uint64_t byte_index = i / 8;
  uint8_t byte = byte_index < PAYLOAD_HEADER_SIZE
                     ? header_byte(p, (size_t)byte_index)
                     : p->data[byte_index - PAYLOAD_HEADER_SIZE];
  return (byte >> (7 - (i % 8))) & 1;
}

void payload_free(payload_t* p) {
  free(p->data);
  memset(p, 0, sizeof(*p));
}
