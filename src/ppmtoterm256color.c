#include <ppm.h>
#include <string.h>
#include <unistd.h>

// x+1, y+1
#define DIFPP 1
// x  , y+1
#define DIFZP 5
// x-1, y+1
#define DIFNP 3
// x+1, y
#define DIFPZ 7

static void print_usage(FILE *fp, int argc, char *argv[]) {
  fprintf(fp, "\n");
  fprintf(fp, "Usage:\n");
  fprintf(fp, "  %s [netpbm options] [options] [file]\n", argv[0]);
  fprintf(fp, "\n");
  fprintf(fp, "Options:\n");
  fprintf(fp, "\n");
  fprintf(fp, "  -i : init default 256 color\n");
  fprintf(fp, "  -n : no action\n");
  fprintf(fp, "\n");
  fprintf(fp, "  -h : print this help\n");
  fprintf(fp, "\n");
}

int main(int argc, char *argv[]) {
  ppm_init(&argc, argv);
  int opt;
  int opt_initcolor = 0;
  int opt_noaction = 0;
  char *arg_infile = "/dev/fd/0";
  while ((opt = getopt(argc, argv, "inh")) != -1) {
    switch (opt) {
    case 'i':
      opt_initcolor = 1;
      break;
    case 'n':
      opt_noaction = 1;
      break;
    case 'h':
      print_usage(stdout, argc, argv);
      return 0;
    }
  }
  if (optind + 1 < argc) {
    fprintf(stderr, "too many arguments\n");
    print_usage(stderr, argc, argv);
    return 1;
  } else if (optind < argc && strcmp("-", argv[optind]) == 0) {
    arg_infile = argv[optind++];
  }
  if (opt_initcolor)
    for (int c = 0; c < 216; c++)
      printf("\e]4;%d;#%02x%02x%02x\a", c + 16, c / 36 * 51, c / 6 % 6 * 51,
             c % 6 * 51);
  FILE *fp = pm_openr(arg_infile);
  if (opt_noaction) {
    pm_closer(fp);
    return 0;
  }
  int cols, rows, format;
  pixval maxval;
  ppm_readppminit(fp, &cols, &rows, &maxval, &format);
  pixel *pixelrow = ppm_allocrow(cols);
  char dither[cols][2][3];
  int pc = 0;
  for (int row = 0; row < rows; row++) {
    ppm_readppmrow(fp, pixelrow, cols, maxval, format);
    dither[0][~row & 1][0] = 0;
    dither[0][~row & 1][1] = 0;
    dither[0][~row & 1][2] = 0;
    for (int col = 0; col < cols; col++) {
      // Pixel Color
      short r = PPM_GETR(pixelrow[col]);
      short g = PPM_GETG(pixelrow[col]);
      short b = PPM_GETB(pixelrow[col]);
      // Add Dithering Diffusion Error
      r += dither[col][row & 1][0];
      g += dither[col][row & 1][1];
      b += dither[col][row & 1][2];
      // Quantize Color
      short qr = r * 6 / 256;
      short qg = g * 6 / 256;
      short qb = b * 6 / 256;
      // Crop Min/Max Bounding
      if (qr < 0)
        qr = 0;
      if (qr > 5)
        qr = 5;
      if (qg < 0)
        qg = 0;
      if (qg > 5)
        qg = 5;
      if (qb < 0)
        qb = 0;
      if (qb > 5)
        qb = 5;
      // Render Color
      int c = 16 + 36 * qr + 6 * qg + qb;
      if (pc != c)
        printf("\033[48;5;%dm", c);
      putchar(' ');
      pc = c;
      // Calculate Quantized Error
      r -= qr * 256 / 6;
      g -= qg * 256 / 6;
      b -= qb * 256 / 6;
      // Diffuse Quantized Error
      if (row < rows - 1) {
        if (col < cols - 1) {
          dither[col + 1][~row & 1][0] =
              DIFPP * r / (DIFPP + DIFZP + DIFNP + DIFPZ);
          dither[col + 1][~row & 1][1] =
              DIFPP * g / (DIFPP + DIFZP + DIFNP + DIFPZ);
          dither[col + 1][~row & 1][2] =
              DIFPP * b / (DIFPP + DIFZP + DIFNP + DIFPZ);
          r -= DIFPP * r / (DIFPP + DIFZP + DIFNP + DIFPZ);
          g -= DIFPP * g / (DIFPP + DIFZP + DIFNP + DIFPZ);
          b -= DIFPP * b / (DIFPP + DIFZP + DIFNP + DIFPZ);
        }

        dither[col + 1][~row & 1][0] += DIFZP * r / (DIFZP + DIFNP + DIFPZ);
        dither[col + 1][~row & 1][1] += DIFZP * g / (DIFZP + DIFNP + DIFPZ);
        dither[col + 1][~row & 1][2] += DIFZP * b / (DIFZP + DIFNP + DIFPZ);
        r -= DIFZP * r / (DIFZP + DIFNP + DIFPZ);
        g -= DIFZP * g / (DIFZP + DIFNP + DIFPZ);
        b -= DIFZP * b / (DIFZP + DIFNP + DIFPZ);

        if (col > 0) {
          dither[col + 1][~row & 1][0] += DIFNP * r / (DIFNP + DIFPZ);
          dither[col + 1][~row & 1][1] += DIFNP * g / (DIFNP + DIFPZ);
          dither[col + 1][~row & 1][2] += DIFNP * b / (DIFNP + DIFPZ);
          r -= DIFNP * r / (DIFNP + DIFPZ);
          g -= DIFNP * g / (DIFNP + DIFPZ);
          b -= DIFNP * b / (DIFNP + DIFPZ);
        }
      }

      if (col < cols - 1) {
        dither[col + 1][row & 1][0] = r;
        dither[col + 1][row & 1][1] = g;
        dither[col + 1][row & 1][2] = b;
      }
    }
    if (row < rows - 1)
      printf("\n");
  }
  printf("\033[49m");
}
