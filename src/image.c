#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"
#include "payload.h"
#include "utils.h"

void free_image(image_t* img) {
  if (!img->row_pointers) abort();

  for (int y = 0; y < img->height; y++) {
    free(img->row_pointers[y]);
  }
  free(img->row_pointers);
  img->row_pointers = NULL;
}

void copy_image(image_t* dest, image_t* src) {
  if (!src->row_pointers) abort();

  dest->width = src->width;
  dest->height = src->height;
  dest->color_type = src->color_type;
  dest->bit_depth = src->bit_depth;

  // read_png_file always produces 8-bit RGBA, so each row is width * 4 bytes.
  size_t row_bytes = (size_t)src->width * 4;

  dest->row_pointers = (png_bytep*)malloc(sizeof(png_bytep) * dest->height);
  if (!dest->row_pointers) abort();
  for (uint32_t y = 0; y < dest->height; y++) {
    dest->row_pointers[y] = (png_byte*)malloc(row_bytes);
    if (!dest->row_pointers[y]) abort();
    memcpy(dest->row_pointers[y], src->row_pointers[y], row_bytes);
  }
}

image_t* read_png_file(char* filename) {
  FILE* fp = fopen(filename, "rb");
  if (!fp) return NULL;
  image_t* img;

  if (!(img = (image_t*)calloc(1, sizeof(image_t)))) abort();

  png_structp png =
      png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
  if (!png) abort();

  png_infop info = png_create_info_struct(png);
  if (!info) abort();

  if (setjmp(png_jmpbuf(png))) abort();

  png_init_io(png, fp);

  png_read_info(png, info);

  img->width = png_get_image_width(png, info);
  img->height = png_get_image_height(png, info);
  img->color_type = png_get_color_type(png, info);
  img->bit_depth = png_get_bit_depth(png, info);

  // Read any color_type into 8bit depth, RGBA format.
  // See http://www.libpng.org/pub/png/libpng-manual.txt

  if (img->bit_depth == 16) png_set_strip_16(png);

  if (img->color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);

  // PNG_COLOR_TYPE_GRAY_ALPHA is always 8 or 16bit depth.
  if (img->color_type == PNG_COLOR_TYPE_GRAY && img->bit_depth < 8)
    png_set_expand_gray_1_2_4_to_8(png);

  if (png_get_valid(png, info, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png);

  // These color_type don't have an alpha channel then fill it with 0xff.
  if (img->color_type == PNG_COLOR_TYPE_RGB ||
      img->color_type == PNG_COLOR_TYPE_GRAY ||
      img->color_type == PNG_COLOR_TYPE_PALETTE)
    png_set_filler(png, 0xFF, PNG_FILLER_AFTER);

  if (img->color_type == PNG_COLOR_TYPE_GRAY ||
      img->color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
    png_set_gray_to_rgb(png);

  png_read_update_info(png, info);

  if (img->row_pointers) abort();

  img->row_pointers = (png_bytep*)malloc(sizeof(png_bytep) * img->height);
  for (int y = 0; y < img->height; y++) {
    img->row_pointers[y] = (png_byte*)malloc(png_get_rowbytes(png, info));
  }

  png_read_image(png, img->row_pointers);

  fclose(fp);

  png_destroy_read_struct(&png, &info, NULL);

  return img;
}

void write_png_file(image_t* img, char* filename) {
  FILE* fp = fopen(filename, "wb");
  if (!fp) abort();

  png_structp png =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
  if (!png) abort();

  png_infop info = png_create_info_struct(png);
  if (!info) abort();

  if (setjmp(png_jmpbuf(png))) abort();

  png_init_io(png, fp);

  // Output is 8bit depth, RGBA format.
  png_set_IHDR(png, info, img->width, img->height, 8, PNG_COLOR_TYPE_RGBA,
               PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT,
               PNG_FILTER_TYPE_DEFAULT);
  png_write_info(png, info);

  // To remove the alpha channel for PNG_COLOR_TYPE_RGB format,
  // Use png_set_filler().
  // png_set_filler(png, 0, PNG_FILLER_AFTER);

  if (!img->row_pointers) abort();

  png_write_image(png, img->row_pointers);
  png_write_end(png, NULL);

  fclose(fp);

  png_destroy_write_struct(&png, &info);
}

void extract_bit_planes(image_t* img, char* filename, int bit) {
  int mask = 1 << (bit - 1);
  char curr_filename[128] = {0};
  unsigned int size_filename = strlen(filename);
  image_t* curr_img = (image_t*)malloc(sizeof(image_t));

  for (int color = 0; color < 3; color++) {
    copy_image(curr_img, img);

    for (int x = 0; x < curr_img->width; x++) {
      for (int y = 0; y < curr_img->height; y++) {
        png_bytep row = curr_img->row_pointers[y];
        png_bytep px = &(row[x * 4]);
        if ((px[color] & mask)) {
          px[0] = 255;
          px[1] = 255;
          px[2] = 255;
        } else {
          px[0] = 0;
          px[1] = 0;
          px[2] = 0;
        }
      }
    }
    switch (color) {
      case 0:
        strcpy(curr_filename, filename);
        strcpy(&curr_filename[size_filename - 4], "_red.png");
        write_png_file(curr_img, curr_filename);
        break;
      case 1:
        strcpy(curr_filename, filename);
        strcpy(&curr_filename[size_filename - 4], "_green.png");
        write_png_file(curr_img, curr_filename);
        break;
      case 2:
        strcpy(curr_filename, filename);
        strcpy(&curr_filename[size_filename - 4], "_blue.png");
        write_png_file(curr_img, curr_filename);
        break;
    }
    free_image(curr_img);
  }
}

// The hidden stream is bitDepth bits per color channel (R, G, B), 3 channels
// per pixel, pixels visited in the order given by `order`. Stream bit `i`
// lives at group i / bitDepth; within a group the first bit is the MSB of the
// low bitDepth bits.
static png_bytep stream_channel(image_t* img, const uint32_t* order,
                                int bitDepth, uint64_t i, int* shift) {
  uint64_t group = i / bitDepth;
  uint32_t p = order[group / 3];
  *shift = bitDepth - 1 - (int)(i % bitDepth);
  return &img->row_pointers[p / img->width][(p % img->width) * 4 +
                                            (group % 3)];
}

static void write_stream_bit(image_t* img, const uint32_t* order, int bitDepth,
                             uint64_t i, int bit) {
  int shift;
  png_bytep ch = stream_channel(img, order, bitDepth, i, &shift);
  *ch = (png_byte)((*ch & ~(1 << shift)) | (bit << shift));
}

static void read_stream_bytes(image_t* img, const uint32_t* order,
                              int bitDepth, uint64_t first_bit, uint8_t* out,
                              uint64_t nbytes) {
  for (uint64_t n = 0; n < nbytes; n++) {
    uint8_t byte = 0;
    for (int b = 0; b < 8; b++) {
      int shift;
      png_bytep ch =
          stream_channel(img, order, bitDepth, first_bit + n * 8 + b, &shift);
      byte = (uint8_t)((byte << 1) | ((*ch >> shift) & 1));
    }
    out[n] = byte;
  }
}

uint64_t image_capacity(const image_t* img, int bitDepth) {
  uint64_t bits = (uint64_t)img->width * img->height * 3 * bitDepth;
  uint64_t bytes = bits / 8;
  return bytes > PAYLOAD_HEADER_SIZE ? bytes - PAYLOAD_HEADER_SIZE : 0;
}

void encrypt_png_file(image_t* img, char* filename, int bitDepth, char* pwd) {
  if (bitDepth > 8 || bitDepth < 1) {
    puts("Invalid bit depth size. Must be between 1 and 8.");
    abort();
  }

  payload_t payload;
  if (payload_load_file(&payload, filename) != 0) {
    fprintf(stderr, "Could not read %s\n", filename);
    exit(EXIT_FAILURE);
  }

  uint64_t total_bits = payload_total_bits(&payload);
  uint64_t pixels = (uint64_t)img->width * img->height;
  if (total_bits > pixels * 3 * bitDepth) {
    printf("Insufficient space on cover image with %d depth\n", bitDepth);
    payload_free(&payload);
    exit(EXIT_FAILURE);
  }

  uint32_t* order = make_pixel_order(img->width * img->height,
                                     seed_from_password(pwd));
  if (!order) abort();

  for (uint64_t i = 0; i < total_bits; i++) {
    write_stream_bit(img, order, bitDepth, i, payload_get_bit(&payload, i));
  }

  free(order);
  payload_free(&payload);
}

void decrypt_png_file(image_t* img, char* outFilename, int bitDepth,
                      char* pwd) {
  if (bitDepth > 8 || bitDepth < 1) {
    puts("Invalid bit depth size. Must be between 1 and 8.");
    abort();
  }

  uint64_t capacity = (uint64_t)img->width * img->height * 3 * bitDepth;
  if (capacity < PAYLOAD_HEADER_SIZE * 8) {
    fputs("Image too small to hold a payload\n", stderr);
    exit(EXIT_FAILURE);
  }

  uint32_t* order = make_pixel_order(img->width * img->height,
                                     seed_from_password(pwd));
  if (!order) abort();

  uint8_t header[PAYLOAD_HEADER_SIZE];
  read_stream_bytes(img, order, bitDepth, 0, header, PAYLOAD_HEADER_SIZE);

  payload_t payload;
  if (payload_parse_header(&payload, header) != 0 ||
      payload_total_bits(&payload) > capacity) {
    fputs("No payload found (wrong password, bit depth or image)\n", stderr);
    free(order);
    exit(EXIT_FAILURE);
  }

  if (payload_alloc_data(&payload) != 0) abort();
  read_stream_bytes(img, order, bitDepth, PAYLOAD_HEADER_SIZE * 8,
                    payload.data, payload.length);
  free(order);

  if (payload_write_file(&payload, outFilename) != 0) {
    fprintf(stderr, "Could not write %s\n", outFilename);
    payload_free(&payload);
    exit(EXIT_FAILURE);
  }
  payload_free(&payload);
}
