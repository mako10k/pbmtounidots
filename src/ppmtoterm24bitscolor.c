#include <ppm.h>

int
main (int argc, char *argv[])
{
  ppm_init (&argc, argv);
  FILE *fp = pm_openr ("/dev/fd/0");
  int cols, rows, format;
  pixval maxval;
  ppm_readppminit (fp, &cols, &rows, &maxval, &format);
  pixel *pixelrow = ppm_allocrow (cols);
  for (int row = 0; row < rows; row++)
    {
      ppm_readppmrow (fp, pixelrow, cols, maxval, format);
      for (int col = 0; col < cols; col++)
	printf ("\033[48;2;%d;%d;%dm ", PPM_GETR (pixelrow[col]),
		PPM_GETG (pixelrow[col]), PPM_GETB (pixelrow[col]));
      printf ("\033[49m");
      if (row < rows - 1)
	printf ("\n");
    }
}
