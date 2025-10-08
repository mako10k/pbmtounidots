#ifndef PIXEL_PROCESSING_H
#define PIXEL_PROCESSING_H

#include "common.h"

/* Pixel bit extraction for braille patterns */
int get_pixel_bit(tuple **tuplerows, int row, int col, int rows, int cols,
                  sample maxval, double threshold, int inverse);

/* Calculate braille pattern offset from 8 bits */
int calculate_braille_offset(int bits[8]);

/* Process a 2x4 pixel block into braille character */
void process_braille_block(tuple **tuplerows, int start_row, int start_col,
                          int rows, int cols, sample maxval, double threshold, int inverse);

/* Convert RGB pixels to grayscale in-place */
void convert_rgb_to_gray(ImageContext *ctx);

#endif /* PIXEL_PROCESSING_H */