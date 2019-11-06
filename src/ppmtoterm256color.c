#include <ppm.h>

// x+1, y+1
#define DIFPP 1
// x  , y+1
#define DIFZP 5
// x-1, y+1
#define DIFNP 3
// x+1, y
#define DIFPZ 7

int
main (int argc, char *argv[])
{
  ppm_init (&argc, argv);
  FILE *fp = pm_openr ("/dev/fd/0");
  int cols, rows, format;
  pixval maxval;
  ppm_readppminit (fp, &cols, &rows, &maxval, &format);
  pixel *pixelrow = ppm_allocrow (cols);
  char dither[cols][2][3];
  for (int row = 0; row < rows; row++)
    {
      ppm_readppmrow (fp, pixelrow, cols, maxval, format);
      dither[0][~row & 1][0] = 0;
      dither[0][~row & 1][1] = 0;
      dither[0][~row & 1][2] = 0;
      for (int col = 0; col < cols; col++)
	{
	  // Pixel Color
	  short r = PPM_GETR (pixelrow[col]);
	  short g = PPM_GETG (pixelrow[col]);
	  short b = PPM_GETB (pixelrow[col]);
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
	  printf ("\033[48;5;%dm ", c);
	  // Calculate Quantized Error
	  r -= qr * 256 / 6;
	  g -= qg * 256 / 6;
	  b -= qb * 256 / 6;
	  // Diffuse Quantized Error
	  if (row < rows - 1)
	    {
	      if (col < cols - 1)
		{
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

	      dither[col + 1][~row & 1][0] +=
		DIFZP * r / (DIFZP + DIFNP + DIFPZ);
	      dither[col + 1][~row & 1][1] +=
		DIFZP * g / (DIFZP + DIFNP + DIFPZ);
	      dither[col + 1][~row & 1][2] +=
		DIFZP * b / (DIFZP + DIFNP + DIFPZ);
	      r -= DIFZP * r / (DIFZP + DIFNP + DIFPZ);
	      g -= DIFZP * g / (DIFZP + DIFNP + DIFPZ);
	      b -= DIFZP * b / (DIFZP + DIFNP + DIFPZ);

	      if (col > 0)
		{
		  dither[col + 1][~row & 1][0] += DIFNP * r / (DIFNP + DIFPZ);
		  dither[col + 1][~row & 1][1] += DIFNP * g / (DIFNP + DIFPZ);
		  dither[col + 1][~row & 1][2] += DIFNP * b / (DIFNP + DIFPZ);
		  r -= DIFNP * r / (DIFNP + DIFPZ);
		  g -= DIFNP * g / (DIFNP + DIFPZ);
		  b -= DIFNP * b / (DIFNP + DIFPZ);
		}
	    }

	  if (col < cols - 1)
	    {
	      dither[col + 1][row & 1][0] = r;
	      dither[col + 1][row & 1][1] = g;
	      dither[col + 1][row & 1][2] = b;
	    }
	}
      printf ("\033[49m");
      if (row < rows - 1)
	printf ("\n");
    }
}
