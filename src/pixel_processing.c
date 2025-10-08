#include "pixel_processing.h"
#include "utils.h"

int get_pixel_bit(tuple **tuplerows, int row, int col, int rows, int cols,
                  sample maxval, double threshold, int inverse) {
    if (row >= rows || col >= cols) {
        return inverse;  /* Return background value for out-of-bounds */
    }
    
    sample value = tuplerows[row][col][0];
    return apply_threshold(value, maxval, threshold, inverse);
}

int calculate_braille_offset(int bits[8]) {
    /* Braille pattern bit mapping:
     * bits[0] = top-left      (bit 0)
     * bits[1] = middle-left   (bit 1) 
     * bits[2] = bottom-left   (bit 2)
     * bits[3] = top-right     (bit 3)
     * bits[4] = middle-right  (bit 4)
     * bits[5] = bottom-right  (bit 5)
     * bits[6] = bottom-left-2 (bit 6)
     * bits[7] = bottom-right-2(bit 7)
     */
    return bits[0] + (bits[1] << 1) + (bits[2] << 2) + (bits[3] << 3) +
           (bits[4] << 4) + (bits[5] << 5) + (bits[6] << 6) + (bits[7] << 7);
}

void process_braille_block(tuple **tuplerows, int start_row, int start_col,
                          int rows, int cols, sample maxval, double threshold, int inverse) {
    int bits[8];
    
    /* Extract bits for 2x4 braille pattern */
    bits[0] = get_pixel_bit(tuplerows, start_row,     start_col,     rows, cols, maxval, threshold, inverse);
    bits[1] = get_pixel_bit(tuplerows, start_row + 1, start_col,     rows, cols, maxval, threshold, inverse);
    bits[2] = get_pixel_bit(tuplerows, start_row + 2, start_col,     rows, cols, maxval, threshold, inverse);
    bits[3] = get_pixel_bit(tuplerows, start_row,     start_col + 1, rows, cols, maxval, threshold, inverse);
    bits[4] = get_pixel_bit(tuplerows, start_row + 1, start_col + 1, rows, cols, maxval, threshold, inverse);
    bits[5] = get_pixel_bit(tuplerows, start_row + 2, start_col + 1, rows, cols, maxval, threshold, inverse);
    bits[6] = get_pixel_bit(tuplerows, start_row + 3, start_col,     rows, cols, maxval, threshold, inverse);
    bits[7] = get_pixel_bit(tuplerows, start_row + 3, start_col + 1, rows, cols, maxval, threshold, inverse);
    
    int offset = calculate_braille_offset(bits);
    output_braille_char(offset);
}

void convert_rgb_to_gray(ImageContext *ctx) {
    if (ctx == NULL || ctx->tuplerows == NULL) {
        return;
    }
    
    for (int row = 0; row < ctx->rows; row++) {
        for (int col = 0; col < ctx->cols; col++) {
            sample red = ctx->tuplerows[row][col][0];
            sample green = ctx->tuplerows[row][col][1];
            sample blue = ctx->tuplerows[row][col][2];
            
            sample gray = rgb_to_gray(red, green, blue, ctx->maxval);
            ctx->tuplerows[row][col][0] = gray;
        }
    }
}