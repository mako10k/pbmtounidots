#include <limits.h>
#include <ppm.h>

// x+1, y+1
#define DIFPP 1
// x  , y+1
#define DIFZP 5
// x-1, y+1
#define DIFNP 3
// x+1, y
#define DIFPZ 7

static void set_colormap(char file[], pixel pixelrowmap[], int *colorsP) {
  int cols, rows, format;
  pixval maxval;
  FILE *fp = pm_openr(file);
  ppm_readppminit(fp, &cols, &rows, &maxval, &format);
  int colors = *colorsP;
  if (cols * rows > colors)
    fprintf(stderr, "use colors first %d colors from colormap file\n", colors);
  else
    colors = cols * rows;
  for (int row = 0; row < (colors + cols - 1) / cols; row++) {
    pixel pixelrow[cols];
    ppm_readppmrow(fp, pixelrow, cols, maxval, format);
    for (int c = 0; c < cols && c < colors - row * cols; c++)
      pixelrowmap[row * cols + c] = pixelrow[c];
  }
  pm_closer(fp);
  for (int c = 0; c < colors; c++)
    printf("\e]4;%d;#%02x%02x%02x\a", 16 + c, PPM_GETR(pixelrowmap[c]),
           PPM_GETG(pixelrowmap[c]), PPM_GETB(pixelrowmap[c]));
  *colorsP = colors;
}

int main(int argc, char *argv[]) {
  ppm_init(&argc, argv);
  int colors = 240;
  pixel pixelrowmap[colors];
  set_colormap(argv[1], pixelrowmap, &colors);
  FILE *fp = pm_openr("/dev/fd/0");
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
      int r = PPM_GETR(pixelrow[col]);
      int g = PPM_GETG(pixelrow[col]);
      int b = PPM_GETB(pixelrow[col]);
      // Add Dithering Diffusion Error
      r += dither[col][row & 1][0];
      g += dither[col][row & 1][1];
      b += dither[col][row & 1][2];
      // find color
      long long d = LLONG_MAX;
      int c = 0;
      int qr = 0, qg = 0, qb = 0;
      for (int cc = 0; cc < colors; cc++) {
        pixel pixelmap = pixelrowmap[cc];
        int qrr = PPM_GETR(pixelmap);
        int qgg = PPM_GETG(pixelmap);
        int qbb = PPM_GETB(pixelmap);
        int rr = r - qrr;
        int gg = g - qgg;
        int bb = b - qbb;
        long long dd = rr * rr + gg * gg + bb * bb;
        if (dd < d) {
          d = dd;
          c = cc;
          qr = qrr;
          qg = qgg;
          qb = qbb;
        }
        if (d == 0)
          break;
      }
      if (pc != c)
        printf("\e[48;5;%dm", c + 16);
      putchar(' ');
      pc = c;
      // Calculate Quantized Error
      r -= qr;
      g -= qg;
      b -= qb;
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
    printf("\e[49m");
  }
}
