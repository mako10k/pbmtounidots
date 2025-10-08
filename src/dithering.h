#ifndef DITHERING_H
#define DITHERING_H

#include "common.h"

/* RGB color structure for dithering */
typedef struct {
    short r, g, b;
} RGBColor;

/* Dithering error buffer context */
typedef struct {
    short ***error_buffer;  /* [cols][2][3] for RGB */
    int cols;
    int current_row;
} DitherContext;

/* Apply Floyd-Steinberg dithering to grayscale image */
void floyd_steinberg_dither(ImageContext *ctx, double threshold);

/* Apply edge detection filter to grayscale image */
void apply_edge_detection(ImageContext *ctx, double threshold);

/* Initialize RGB dithering context */
ErrorCode init_rgb_dither_context(DitherContext *ctx, int cols);

/* Cleanup RGB dithering context */
void cleanup_rgb_dither_context(DitherContext *ctx);

/* Apply Floyd-Steinberg dithering to RGB color */
void apply_rgb_floyd_steinberg(DitherContext *ctx, int col, int row, RGBColor *color, RGBColor *quantized);

/* Quantize RGB color to 216-color cube */
int quantize_rgb_to_216_cube(RGBColor *color);

/* Find closest color in palette */
int find_closest_color_in_palette(RGBColor *color, pixel *palette, int palette_size);

#endif /* DITHERING_H */