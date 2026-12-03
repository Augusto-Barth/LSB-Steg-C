#ifndef IMAGE_H
#define IMAGE_H

#include <png.h>
#include <stdint.h>

typedef struct image {
  uint32_t width;
  uint32_t height;
  png_byte color_type;
  png_byte bit_depth;
  png_bytep* row_pointers;
} image_t;

image_t* read_png_file(char* filename);
void write_png_file(image_t* img, char* filename);
void extract_bit_planes(image_t* img, char* filename, int bit);
void encrypt_png_file(image_t* img, char* filename, int bitDepth, char* pwd);
void decrypt_png_file(image_t* img, char* outFilename, int bitDepth, char* pwd);
uint64_t image_capacity(const image_t* img, int bitDepth);
void free_image(image_t* img);
void copy_image(image_t* dest, image_t* src);

#endif  // IMAGE_H
