#ifndef OUTPUT_H
#define OUTPUT_H

#include "common.h"

/* Output braille pattern for entire image */
void output_braille_pattern(ImageContext *ctx, ProcessingConfig *config);

/* Output single row of braille characters */
void output_braille_row(tuple **tuplerows, int start_row, int rows, int cols,
                       sample maxval, double threshold, int inverse);

#endif /* OUTPUT_H */