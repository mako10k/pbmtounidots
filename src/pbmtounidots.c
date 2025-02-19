#include <locale.h>
#include <pbm.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, const char **argv) {
  setlocale(LC_ALL, "");
  pm_proginit(&argc, argv);
  int cols, rows, format;
  if (argc > 2)
    pm_usage("[options] [pbmfile]");
  const char *filename = argv[1];
  if (filename == NULL)
    filename = "/dev/stdin";
  FILE *fp = pm_openr(filename);
  if (fp == NULL)
    pm_error("%s", filename);
  pbm_readpbminit(fp, &cols, &rows, &format);
  unsigned char bits[4][pbm_packed_bytes(cols)];
  for (int row = 0; row < rows; row += 4) {
    if (row > 0)
      putchar(0x0a);
    for (int i = 0; i < 4 && row + i < rows; i++)
      pbm_readpbmrow_packed(fp, bits[i], cols, format);

    for (int col = 0; col < cols; col += 2) {
      int val = 0;
      static int weights[] = {0, 1, 2, 6, 3, 4, 5, 7};
      for (int i = 0; i < 8; i++) {
        int r = i & 3;
        int c = col + (i >> 2);
        if (row + r < rows && c < cols)
          val += (!!(bits[r][c >> 3] & (128 >> (c & 7)))) << weights[i];
      }
      putchar(0xe2);
      putchar(0xa0 + (val >> 6));
      putchar(0x80 + (val & 63));
    }
  }
  pm_close(fp);
  exit(EXIT_SUCCESS);
}
