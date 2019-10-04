#include <pbm.h>
#include <stdlib.h>

int
main (int argc, char *argv[])
{
  pbm_init (&argc, argv);
  int cols, rows;
  bit **bits = pbm_readpbm (stdin, &cols, &rows);
  if (bits == NULL)
    {
      pm_error (argv[0]);
      exit (EXIT_FAILURE);
    }
  for (int row = 0; row < rows; row += 4)
    {
      for (int col = 0; col < cols; col += 2)
	{
	  int val = 0;
	  static int weights[] = { 0, 1, 2, 6, 3, 4, 5, 7 };
	  for (int i = 0; i < 8; i++)
	    {
	      int r = row + (i & 3);
	      int c = col + (i >> 2);
	      if (r < rows && c < cols)
		val += (bits[r][c] == PBM_BLACK ? 1 : 0) << weights[i];
	    }
	  putchar (0xe2);
	  putchar (0xa0 + (val >> 6));
	  putchar (0x80 + (val & 63));
	}
      putchar (0x0a);
    }
  exit (EXIT_SUCCESS);
}
