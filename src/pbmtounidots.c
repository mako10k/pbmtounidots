#include <locale.h>
#include <pam.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void black_and_white_to_unidots(tuple **tuplerows, int rows, int cols,
                                       sample maxval, int bytes_per_sample) {
  for (int row = 0; row < rows; row += 4) {
    if (row > 0)
      putchar('\n');
    for (int col = 0; col < cols; col += 2) {
      int b00 = tuplerows[row][col][0] >= ((maxval + 1) / 2) ? 1 : 0;
      int b01 =
          col + 1 < cols && tuplerows[row][col + 1][0] >= ((maxval + 1) / 2)
              ? 1
              : 0;
      int b10 =
          row + 1 < rows && tuplerows[row + 1][col][0] >= ((maxval + 1) / 2)
              ? 1
              : 0;
      int b11 = row + 1 < rows && col + 1 < cols &&
                        tuplerows[row + 1][col + 1][0] >= ((maxval + 1) / 2)
                    ? 1
                    : 0;
      int b20 =
          row + 2 < rows && tuplerows[row + 2][col][0] >= ((maxval + 1) / 2)
              ? 1
              : 0;
      int b21 = row + 2 < rows && col + 1 < cols &&
                        tuplerows[row + 2][col + 1][0] >= ((maxval + 1) / 2)
                    ? 1
                    : 0;
      int b30 =
          row + 3 < rows && tuplerows[row + 3][col][0] >= ((maxval + 1) / 2)
              ? 1
              : 0;
      int b31 = row + 3 < rows && col + 1 < cols &&
                        tuplerows[row + 3][col + 1][0] >= ((maxval + 1) / 2)
                    ? 1
                    : 0;
      int codepoint = 0x2800 + b00 + (b10 << 1) + (b20 << 2) + (b01 << 3) +
                      (b11 << 4) + (b21 << 5) + (b30 << 6) + (b31 << 7);

      putchar(0xe0 | (codepoint >> 12));
      putchar(0x80 | ((codepoint >> 6) & 0x3f));
      putchar(0x80 | (codepoint & 0x3f));
    }
  }
}

static void gray_to_unidots(tuple **tuplerows, int rows, int cols,
                            sample maxval, int bytes_per_sample) {
  for (int row = 0; row < rows; row++) {
    for (int col = 0; col < cols; col++) {
      long gray = tuplerows[row][col][0];
      long err = gray;
      if (gray < (long)((maxval + 1) / 2)) {
        gray = 0;
      } else {
        gray = maxval;
        err -= maxval;
      }
      long err_r = err * 7 / 16;
      long err_dl = err * 3 / 16;
      long err_d = err * 5 / 16;
      long err_dr = err - err_r - err_dl - err_d;
      if (col + 1 < cols) {
        tuplerows[row][col + 1][0] += err_r;
      }
      if (row + 1 < rows) {
        if (col > 0) {
          tuplerows[row + 1][col - 1][0] += err_dl;
        }
        tuplerows[row + 1][col][0] += err_d;
        if (col + 1 < cols) {
          tuplerows[row + 1][col + 1][0] += err_dr;
        }
      }
      tuplerows[row][col][0] = gray;
    }
  }
  black_and_white_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample);
}

static void color_to_unidots(tuple **tuplerows, int rows, int cols,
                             sample maxval, int bytes_per_sample) {
  for (int row = 0; row < rows; row++) {
    for (int col = 0; col < cols; col++) {
      long red = tuplerows[row][col][0];
      long green = tuplerows[row][col][1];
      long blue = tuplerows[row][col][2];
      tuplerows[row][col][0] = red * 0.299 + green * 0.587 + blue * 0.114 + 0.5;
    }
  }
  gray_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample);
}

int main(int argc, const char **argv) {
  setlocale(LC_ALL, "");
  pm_proginit(&argc, argv);
  if (argc > 2)
    pm_usage("[options] [pbmfile]");
  const char *filename = argv[1];
  if (filename == NULL)
    filename = "/dev/stdin";
  FILE *fp = pm_openr(filename);
  if (fp == NULL)
    pm_error("%s", filename);
  struct pam inpam;
  memset(&inpam, 0, sizeof(struct pam));
  tuple **tuplerows = pnm_readpam(fp, &inpam, sizeof(struct pam));
  int rows = inpam.height;
  int cols = inpam.width;
  sample maxval = inpam.maxval;
  int bytes_per_sample = inpam.bytes_per_sample;
  if (strcmp(inpam.tuple_type, PAM_PBM_TUPLETYPE) == 0) {
    black_and_white_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample);
    exit(EXIT_SUCCESS);
  } else if (strcmp(inpam.tuple_type, PAM_PGM_TUPLETYPE) == 0) {
    gray_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample);
    exit(EXIT_SUCCESS);
  } else if (strcmp(inpam.tuple_type, PAM_PPM_TUPLETYPE) == 0) {
    color_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample);
    exit(EXIT_SUCCESS);
  } else {
    pm_error("input must be PBM, PGM, or PPM");
  }
  pm_close(fp);
  exit(EXIT_SUCCESS);
}
