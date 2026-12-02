#ifndef IMAGE_H
#define IMAGE_H

#include <png.h>
#include <stdint.h>

typedef struct image_s {
  uint32_t width;
  uint32_t height;
  png_byte color_type;
  png_byte bit_depth;
  png_bytep* row_pointers;
} image;

image* read_png_file(char* filename);
void write_png_file(image* img, char* filename);
void extract_bit_planes(image* img, char* filename, int bit);
void encrypt_png_file(image* img, char* filename, int bitDepth);
void decrypt_png_file(image* img, char* outFilename, int bitDepth);
void free_image(image* img);
void copy_image(image* dest, image* src);

#endif  // IMAGE_H
