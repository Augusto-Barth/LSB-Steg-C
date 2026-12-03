#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"

#define DEFAULT_PASSWORD "DontUseThisPasswordInProduction"

static void usage(const char* prog) {
  fprintf(stderr,
          "Usage:\n"
          "  %s encode   <cover.png> <stego.png> <message> <depth>\n"
          "  %s decode   <stego.png> <out> <depth>\n"
          "  %s planes   <image.png> <bit>\n"
          "  %s capacity <image.png> [depth]\n"
          "\n"
          "depth and bit are 1-8. The password is read from the STEG_PASSWORD\n"
          "environment variable.\n",
          prog, prog, prog, prog);
}

// Parses an integer in [1, 8]. Returns 0 on failure.
static int parse_depth(const char* s, int* out) {
  char* end;
  long v = strtol(s, &end, 10);
  if (*s == '\0' || *end != '\0' || v < 1 || v > 8) {
    fprintf(stderr, "Invalid value '%s': must be an integer from 1 to 8\n", s);
    return 0;
  }
  *out = (int)v;
  return 1;
}

static const char* get_password(void) {
  const char* pwd = getenv("STEG_PASSWORD");
  if (pwd && *pwd) return pwd;
  fputs("warning: STEG_PASSWORD not set, using the built-in default\n", stderr);
  return DEFAULT_PASSWORD;
}

static image_t* open_image(char* path) {
  image_t* img = read_png_file(path);
  if (!img) fprintf(stderr, "Could not open %s\n", path);
  return img;
}

static int cmd_capacity(int argc, char* argv[]) {
  if (argc < 3 || argc > 4) return -1;

  int depth = 0;
  if (argc == 4 && !parse_depth(argv[3], &depth)) return 1;

  image_t* img = open_image(argv[2]);
  if (!img) return 1;

  printf("%s: %ux%u pixels\n", argv[2], img->width, img->height);
  if (depth) {
    printf("depth %d: %llu bytes\n", depth,
           (unsigned long long)image_capacity(img, depth));
  } else {
    for (int d = 1; d <= 8; d++) {
      printf("depth %d: %llu bytes\n", d,
             (unsigned long long)image_capacity(img, d));
    }
  }

  free_image(img);
  free(img);
  return 0;
}

static int cmd_encode(int argc, char* argv[]) {
  if (argc != 6) return -1;

  int depth;
  if (!parse_depth(argv[5], &depth)) return 1;

  image_t* img = open_image(argv[2]);
  if (!img) return 1;

  encrypt_png_file(img, argv[4], depth, (char*)get_password());
  write_png_file(img, argv[3]);

  free_image(img);
  free(img);
  return 0;
}

static int cmd_decode(int argc, char* argv[]) {
  if (argc != 5) return -1;

  int depth;
  if (!parse_depth(argv[4], &depth)) return 1;

  image_t* img = open_image(argv[2]);
  if (!img) return 1;

  decrypt_png_file(img, argv[3], depth, (char*)get_password());

  free_image(img);
  free(img);
  return 0;
}

static int cmd_planes(int argc, char* argv[]) {
  if (argc != 4) return -1;

  int bit;
  if (!parse_depth(argv[3], &bit)) return 1;

  image_t* img = open_image(argv[2]);
  if (!img) return 1;

  extract_bit_planes(img, argv[2], bit);

  free_image(img);
  free(img);
  return 0;
}

int main(int argc, char* argv[]) {
  int rc = -1;

  if (argc >= 2) {
    if (strcmp(argv[1], "encode") == 0)
      rc = cmd_encode(argc, argv);
    else if (strcmp(argv[1], "decode") == 0)
      rc = cmd_decode(argc, argv);
    else if (strcmp(argv[1], "planes") == 0)
      rc = cmd_planes(argc, argv);
    else if (strcmp(argv[1], "capacity") == 0)
      rc = cmd_capacity(argc, argv);
  }

  if (rc < 0) {
    usage(argv[0]);
    return 2;
  }
  return rc;
}
