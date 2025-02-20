#include <locale.h>
#include <pam.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void black_and_white_to_unidots(tuple **tuplerows, int rows, int cols,
                                       sample maxval, int bytes_per_sample,
                                       double threshold, int inverse) {
  for (int row = 0; row < rows; row += 4) {
    if (row > 0)
      putchar('\n');
    for (int col = 0; col < cols; col += 2) {
      int b00 = 0;
      int b01 = 0;
      int b10 = 0;
      int b11 = 0;
      int b20 = 0;
      int b21 = 0;
      int b30 = 0;
      int b31 = 0;
      b00 =
          tuplerows[row][col][0] >= maxval * threshold ? 1 - inverse : inverse;
      if (col + 1 < cols) {
        b01 = tuplerows[row][col + 1][0] >= maxval * threshold ? 1 - inverse
                                                               : inverse;
      }
      if (row + 1 < rows) {
        b10 = tuplerows[row + 1][col][0] >= maxval * threshold ? 1 - inverse
                                                               : inverse;
        if (col + 1 < cols) {
          b11 = tuplerows[row + 1][col + 1][0] >= maxval * threshold
                    ? 1 - inverse
                    : inverse;
        }
      }
      if (row + 2 < rows) {
        b20 = tuplerows[row + 2][col][0] >= maxval * threshold ? 1 - inverse
                                                               : inverse;
        if (col + 1 < cols) {
          b21 = tuplerows[row + 2][col + 1][0] >= maxval * threshold
                    ? 1 - inverse
                    : inverse;
        }
      }
      if (row + 3 < rows) {
        b30 = tuplerows[row + 3][col][0] >= maxval * threshold ? 1 - inverse
                                                               : inverse;
        if (col + 1 < cols) {
          b31 = tuplerows[row + 3][col + 1][0] >= maxval * threshold
                    ? 1 - inverse
                    : inverse;
        }
      }
      int offset = b00 + (b10 << 1) + (b20 << 2) + (b01 << 3) + (b11 << 4) +
                   (b21 << 5) + (b30 << 6) + (b31 << 7);
      int codepoint = 0x2800 + offset;

      putchar(0xe0 | (codepoint >> 12));
      putchar(0x80 | ((codepoint >> 6) & 0x3f));
      putchar(0x80 | (codepoint & 0x3f));
    }
  }
}

static void gray_to_unidots_by_floyd(tuple **tuplerows, int rows, int cols,
                                     sample maxval, int bytes_per_sample,
                                     double threshold, int inverse) {
  for (int row = 0; row < rows; row++) {
    for (int col = 0; col < cols; col++) {
      long gray = tuplerows[row][col][0];
      long err = gray;
      if (gray < maxval * threshold) {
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
  black_and_white_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample,
                             threshold, inverse);
}

static void gray_to_unidots_by_edge_detect(tuple **tuplerows, int rows,
                                           int cols, sample maxval,
                                           int bytes_per_sample,
                                           double threshold, int inverse) {
  struct pam pam2 = {
      .width = cols,
      .height = rows,
      .depth = 1,
      .maxval = maxval,
      .tuple_type = PAM_PGM_TUPLETYPE,
      .file = stdout,
      .bytes_per_sample = bytes_per_sample,
  };
  tuple **tuplerows2 = pnm_allocpamarray(&pam2);
  double route_half = 0.7071067811865475;
  for (int row = 0; row < rows; row++) {
    for (int col = 0; col < cols; col++) {
      double nsamples = 0;
      double acc = 0;
      if (row > 0 && col > 0) {
        acc += tuplerows[row - 1][col - 1][0] * route_half;
        nsamples += 0.707;
      }
      if (row > 0) {
        acc += tuplerows[row - 1][col][0];
        nsamples++;
      }
      if (row > 0 && col + 1 < cols) {
        acc += tuplerows[row - 1][col + 1][0] * route_half;
        nsamples += route_half;
      }
      if (col > 0) {
        acc += tuplerows[row][col - 1][0];
        nsamples++;
      }
      if (col + 1 < cols) {
        acc += tuplerows[row][col + 1][0];
        nsamples++;
      }
      if (row + 1 < rows && col > 0) {
        acc += tuplerows[row + 1][col - 1][0] * route_half;
        nsamples += route_half;
      }
      if (row + 1 < rows) {
        acc += tuplerows[row + 1][col][0];
        nsamples++;
      }
      if (row + 1 < rows && col + 1 < cols) {
        acc += tuplerows[row + 1][col + 1][0] * route_half;
        nsamples += route_half;
      }
      double sample = tuplerows[row][col][0];
      double y = (maxval + sample - acc / nsamples) * 0.5;
      if (y <= 0) {
        tuplerows2[row][col][0] = 0;
      } else if (y >= maxval) {
        tuplerows2[row][col][0] = maxval;
      } else {
        tuplerows2[row][col][0] = y;
      }
    }
  }
  black_and_white_to_unidots(tuplerows2, rows, cols, maxval, bytes_per_sample,
                             threshold, inverse);
}

static void color_to_unidots(tuple **tuplerows, int rows, int cols,
                             sample maxval, int bytes_per_sample, int mode,
                             double threshold, int inverse) {
  for (int row = 0; row < rows; row++) {
    for (int col = 0; col < cols; col++) {
      long red = tuplerows[row][col][0];
      long green = tuplerows[row][col][1];
      long blue = tuplerows[row][col][2];
      tuplerows[row][col][0] = red * 0.299 + green * 0.587 + blue * 0.114 + 0.5;
    }
  }
  if (mode == 0)
    gray_to_unidots_by_floyd(tuplerows, rows, cols, maxval, bytes_per_sample,
                             threshold, inverse);
  else
    gray_to_unidots_by_edge_detect(tuplerows, rows, cols, maxval,
                                   bytes_per_sample, threshold, inverse);
}

int main(int argc, char **argv) {
  setlocale(LC_ALL, "");
  pm_proginit(&argc, (const char **)argv);
  int opt = 0;
  int mode = 0; // 0: floyd, 1: edge detect
  int nonewline = 0;
  double threshold = 0.5;
  int inverse = 0;
  char *p;
  while ((opt = getopt(argc, argv, "fent:i")) != -1) {
    switch (opt) {
    case 'f':
      mode = 0;
      break;
    case 'e':
      mode = 1;
      break;
    case 'n':
      nonewline = 1;
      break;
    case 't':
      threshold = strtod(optarg, &p);
      if (*p != '\0' || threshold < 0 || threshold > 1)
        pm_error("threshold must be a number between 0 and 1");
      break;
    case 'i':
      inverse = 1;
      break;
    default:
      pm_usage("[-f|-e|-n|-t threshold|-i] [pbmfile]");
    }
  }
  if (optind < argc - 1)
    pm_usage("[-f|-e|-n|-t threshould|-i] [pbmfile]");
  const char *filename = argv[optind];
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
    black_and_white_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample,
                               threshold, inverse);
  } else if (strcmp(inpam.tuple_type, PAM_PGM_TUPLETYPE) == 0) {
    if (mode == 0)
      gray_to_unidots_by_floyd(tuplerows, rows, cols, maxval, bytes_per_sample,
                               threshold, inverse);
    else
      gray_to_unidots_by_edge_detect(tuplerows, rows, cols, maxval,
                                     bytes_per_sample, threshold, inverse);
  } else if (strcmp(inpam.tuple_type, PAM_PPM_TUPLETYPE) == 0) {
    color_to_unidots(tuplerows, rows, cols, maxval, bytes_per_sample, mode,
                     threshold, inverse);
  } else {
    pm_error("input must be PBM, PGM, or PPM");
  }
  pm_close(fp);
  if (!nonewline)
    putchar('\n');
  exit(EXIT_SUCCESS);
}
