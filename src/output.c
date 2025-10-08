#include "output.h"
#include "pixel_processing.h"
#include <stdio.h>
#include <limits.h>

void output_braille_pattern(ImageContext *ctx, ProcessingConfig *config) {
    if (ctx == NULL || ctx->tuplerows == NULL || config == NULL) {
        return;
    }
    
    for (int row = 0; row < ctx->rows; row += 4) {
        if (row > 0) {
            putchar('\n');
        }
        
        for (int col = 0; col < ctx->cols; col += 2) {
            process_braille_block(ctx->tuplerows, row, col, ctx->rows, ctx->cols,
                                 ctx->maxval, config->threshold, config->inverse);
        }
    }
}

void output_braille_row(tuple **tuplerows, int start_row, int rows, int cols,
                       sample maxval, double threshold, int inverse) {
    for (int col = 0; col < cols; col += 2) {
        process_braille_block(tuplerows, start_row, col, rows, cols, 
                             maxval, threshold, inverse);
    }
}