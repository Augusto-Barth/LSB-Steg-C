#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"

int main(int argc, char* argv[]) {
  // Usage: ./steg cover.png stego.png message.txt stegoBitDepth
  // Usage: ./steg stego.png messageOut.txt stegoBitDepth
  // Usage: ./steg image.png bitPlane
  image_t* img = read_png_file(argv[1]);

  char* pwd = (char*)malloc(32 * sizeof(char));
  strcpy(pwd, "DontUseThisPasswordInProduction");

  if (argc == 3) {
    extract_bit_planes(img, argv[1], atoi(argv[2]));
  } else if (argc == 4) {
    decrypt_png_file(img, argv[2], atoi(argv[3]), pwd);
    free_image(img);
  } else if (argc == 5) {
    encrypt_png_file(img, argv[3], atoi(argv[4]), pwd);
    write_png_file(img, argv[2]);
  } else if (argc == 6) {
    encrypt_png_file(img, argv[3], atoi(argv[4]), pwd);
    write_png_file(img, argv[2]);
    extract_bit_planes(img, argv[2], atoi(argv[5]));
  } else {
    printf("Usage:\n%s cover.png stego.png message.txt stegoBitDepth", argv[0]);
    printf("\n%s stego.png messageOut.txt stegoBitDepth\n", argv[0]);
  }

  return 0;
}
