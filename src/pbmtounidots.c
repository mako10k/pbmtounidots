#include <locale.h>
#include <pam.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, const char **argv) {
  setlocale(LC_ALL, "");
  pm_proginit(&argc, argv);
  struct pam inpam;
  if (argc > 2)
    pm_usage("[options] [pbmfile]");
  const char *filename = argv[1];
  if (filename == NULL)
    filename = "/dev/stdin";
  FILE *fp = pm_openr(filename);
  if (fp == NULL)
    pm_error("%s", filename);
  pnm_readpaminit(fp, &inpam, PAM_STRUCT_SIZE(tuple_type));
  if (strcmp(inpam.tuple_type, PAM_PBM_TUPLETYPE) != 0)
    pm_error("input must be PBM or PAM with tuple type %s", PAM_PBM_TUPLETYPE);
  int rows = inpam.height;
  int cols = inpam.width;
  sample maxval = inpam.maxval;
  int bytes_per_sample = inpam.bytes_per_sample;
  if (maxval != 1)
    pm_error("maxval must be 1");
  if (bytes_per_sample != 1)
    pm_error("bytes_per_sample must be 1");
  tuple *tuplerow[4];
  tuplerow[0] = pnm_allocpamrow(&inpam);
  tuplerow[1] = pnm_allocpamrow(&inpam);
  tuplerow[2] = pnm_allocpamrow(&inpam);
  tuplerow[3] = pnm_allocpamrow(&inpam);
  for (int row = 0; row < rows; row += 4) {
    if (row > 0)
      putchar(0x0a);
    for (int i = 0; i < 4 && row + i < rows; i++)
      pnm_readpamrow(&inpam, tuplerow[i]);

    for (int col = 0; col < cols; col += 2) {
      int val = 0;
      static int weights[] = {0, 1, 2, 6, 3, 4, 5, 7};
      for (int i = 0; i < 8; i++) {
        int r = i & 3;
        int c = col + (i >> 2);
        if (row + r < rows && c < cols)
          val += tuplerow[r][c][0] << weights[i];
      }
      putchar(0xe2);
      putchar(0xa0 + (val >> 6));
      putchar(0x80 + (val & 63));
    }
  }
  pm_close(fp);
  exit(EXIT_SUCCESS);
}
