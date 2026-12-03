#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"
#include "utils.h"

typedef struct payload {
  uint8_t magic[1];
  // uint8_t flag[1];
  uint32_t text_size;
  char* text;
} payload_t;

void make_payload(payload_t* payload, char* text) {
  payload->magic[0] = 0xFF;
  // payload->flag[0] = 0x00;

  payload->text_size = strlen(text) * 8;
  char* binary_text = (char*)calloc(payload->text_size + 1, sizeof(char));
  char* binary_text_pointer = binary_text;

  for (int i = 0; i < strlen(text); i++) {
    for (int j = 7; j >= 0; j--) {
      *binary_text_pointer++ = (text[i] >> j) & 1;
    }
  }
  *binary_text_pointer = '\0';

  payload->text = binary_text;
}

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

void encrypt_png_file(image_t* img, char* filename, int bitDepth, char* pwd) {
  if (bitDepth > 8 || bitDepth < 1) {
    puts("Invalid bit depth size. Must be between 1 and 8.");
    abort();
  }

  FILE* fp = fopen(filename, "rb");
  if (fp == NULL) abort();

  unsigned int text_size = 0;
  char ch;
  while (fread(&ch, 1, 1, fp)) {
    text_size++;
  }
  text_size++;

  char* text = (char*)calloc(text_size, sizeof(char));
  char* text_pointer = text;
  int text_index = 0;
  fseek(fp, 0, SEEK_SET);

  while (fread(&text[text_index++], 1, 1, fp)) {
  }
  text[text_index] = 0;

  fclose(fp);

  unsigned int binary_size = text_size * 8;
  if ((binary_size) > img->height * img->width * 3 * bitDepth) {
    printf("Insuffiecient space on cover image with %d depth\n", bitDepth);
    exit(EXIT_FAILURE);
  }

  char* text_binary = (char*)calloc(binary_size, sizeof(char));
  char* text_binary_pointer = text_binary;

  char buffer[9];
  text_index = 0;

  while (*text_pointer) {
    itoa(*text_pointer, buffer, 2);
    for (int i = 0; i < 8 - strlen(buffer); i++) {
      text_binary_pointer[text_index++] = '0';
    }
    for (int i = 0; i < strlen(buffer); i++) {
      text_binary_pointer[text_index++] = buffer[i];
    }
    ++text_pointer;
  }

  text_binary_pointer[text_index] = 0;

  png_byte byte_mask = 0b1;
  for (int i = 0; i < bitDepth - 1; i++) byte_mask = (byte_mask << 1) | 0b1;
  byte_mask = ~byte_mask;
  printf("byte_mask %d\n", byte_mask);

  uint64_t seed = seed_from_password(pwd);
  uint32_t* order = make_pixel_order(img->width * img->height, seed);

  for (size_t k = 0; k < binary_size; k++) {
    uint32_t p = order[k];
    uint32_t y = p / img->width;
    uint32_t x = p % img->width;
    png_bytep px = &img->row_pointers[y][x * 4];

    for (int color = 0; color < 3; color++) {
      if (!*text_binary_pointer) break;
      px[color] &= byte_mask;
      for (int bit = 0; bit < bitDepth; bit++) {
        *text_binary_pointer == '1' ? px[color] |= (0b1 << (bitDepth - bit - 1))
                                    : (px[color] |= 0b0);
        ++text_binary_pointer;
      }
    }
  }

  free(order);
  free(text);
  free(text_binary);
}

void decrypt_png_file(image_t* img, char* outFilename, int bitDepth,
                      char* pwd) {
  if (bitDepth > 8 || bitDepth < 1) {
    puts("Invalid bit depth size. Must be between 1 and 8.\n");
    abort();
  }

  int buffer_index = 0;

  char* buffer = (char*)malloc(img->height * img->width * 3 * bitDepth);

  uint64_t seed = seed_from_password(pwd);
  uint32_t* order = make_pixel_order(img->width * img->height, seed);

  for (size_t k = 0; k < img->width * img->height; k++) {
    uint32_t p = order[k];
    uint32_t y = p / img->width;
    uint32_t x = p % img->width;
    png_bytep px = &img->row_pointers[y][x * 4];

    for (int color = 0; color < 3; color++) {
      for (int bit = 0; bit < bitDepth; bit++) {
        buffer[buffer_index++] =
            (px[color] & (0b1 << (bitDepth - bit - 1))) >> (bitDepth - bit - 1);
      }
    }
  }
  free(order);

  int len = buffer_index;
  unsigned char byte = 0;
  int bits = 0;

  FILE* fp = fopen(outFilename, "w");

  for (int i = 0; i < len; ++i) {
    switch (buffer[i]) {
      case 1:
        byte |= 1;
        break;

      case 0:
        break;

      default:
        continue;
    }
    if (++bits < 8)
      byte <<= 1;
    else {
      fwrite(&byte, 1, 1, fp);
      bits = 0;
      byte = 0;
    }
  }

  if (bits) fwrite(&byte, 1, 1, fp);

  fclose(fp);
  free(buffer);
}
