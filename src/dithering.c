#include "dithering.h"
#include <string.h>
#include <limits.h>

void floyd_steinberg_dither(ImageContext *ctx, double threshold) {
    if (ctx == NULL || ctx->tuplerows == NULL) {
        return;
    }
    
    for (int row = 0; row < ctx->rows; row++) {
        for (int col = 0; col < ctx->cols; col++) {
            long gray = ctx->tuplerows[row][col][0];
            long err = gray;
            
            /* Apply threshold */
            if (gray < ctx->maxval * threshold) {
                gray = 0;
            } else {
                gray = ctx->maxval;
                err -= ctx->maxval;
            }
            
            /* Distribute error using Floyd-Steinberg weights */
            long err_r = err * 7 / 16;      /* Right */
            long err_dl = err * 3 / 16;     /* Down-left */
            long err_d = err * 5 / 16;      /* Down */
            long err_dr = err - err_r - err_dl - err_d;  /* Down-right */
            
            /* Propagate error to neighboring pixels */
            if (col + 1 < ctx->cols) {
                ctx->tuplerows[row][col + 1][0] += err_r;
            }
            if (row + 1 < ctx->rows) {
                if (col > 0) {
                    ctx->tuplerows[row + 1][col - 1][0] += err_dl;
                }
                ctx->tuplerows[row + 1][col][0] += err_d;
                if (col + 1 < ctx->cols) {
                    ctx->tuplerows[row + 1][col + 1][0] += err_dr;
                }
            }
            
            ctx->tuplerows[row][col][0] = gray;
        }
    }
}

void apply_edge_detection(ImageContext *ctx, double threshold) {
    if (ctx == NULL || ctx->tuplerows == NULL) {
        return;
    }
    
    /* Create temporary buffer for processed image */
    struct pam temp_pam = {
        .width = ctx->cols,
        .height = ctx->rows,
        .depth = 1,
        .maxval = ctx->maxval,
        .tuple_type = PAM_PGM_TUPLETYPE,
        .file = stdout,
        .bytes_per_sample = ctx->bytes_per_sample,
    };
    tuple **temp_tuplerows = pnm_allocpamarray(&temp_pam);
    
    const double sqrt_half = 0.7071067811865475;  /* sqrt(2)/2 */
    
    for (int row = 0; row < ctx->rows; row++) {
        for (int col = 0; col < ctx->cols; col++) {
            double num_samples = 0;
            double acc = 0;
            
            /* Process 3x3 neighborhood with distance weighting */
            for (int dr = -1; dr <= 1; dr++) {
                for (int dc = -1; dc <= 1; dc++) {
                    int nr = row + dr;
                    int nc = col + dc;
                    
                    if (nr >= 0 && nr < ctx->rows && nc >= 0 && nc < ctx->cols) {
                        double weight = (dr == 0 || dc == 0) ? 1.0 : sqrt_half;
                        acc += ctx->tuplerows[nr][nc][0] * weight;
                        num_samples += weight;
                    }
                }
            }
            
            /* Calculate enhanced edge value */
            double sample_val = ctx->tuplerows[row][col][0];
            double avg = acc / num_samples;
            double enhanced = (ctx->maxval + sample_val - avg) * 0.5;
            
            /* Clamp to valid range */
            if (enhanced <= 0) {
                temp_tuplerows[row][col][0] = 0;
            } else if (enhanced >= ctx->maxval) {
                temp_tuplerows[row][col][0] = ctx->maxval;
            } else {
                temp_tuplerows[row][col][0] = (sample)enhanced;
            }
        }
    }
    
    /* Copy processed data back to original buffer */
    for (int row = 0; row < ctx->rows; row++) {
        for (int col = 0; col < ctx->cols; col++) {
            ctx->tuplerows[row][col][0] = temp_tuplerows[row][col][0];
        }
    }
    
    /* Clean up temporary buffer */
    pnm_freepamarray(temp_tuplerows, &temp_pam);
}

/* Initialize RGB dithering context */
ErrorCode init_rgb_dither_context(DitherContext *ctx, int cols) {
    if (!ctx) return ERROR_INVALID_ARGUMENT;
    
    ctx->cols = cols;
    ctx->current_row = 0;
    
    /* Allocate 3D array: [cols][2][3] */
    ctx->error_buffer = malloc(cols * sizeof(short**));
    if (!ctx->error_buffer) return ERROR_MEMORY_ALLOCATION;
    
    for (int col = 0; col < cols; col++) {
        ctx->error_buffer[col] = malloc(2 * sizeof(short*));
        if (!ctx->error_buffer[col]) {
            /* Cleanup on failure */
            for (int i = 0; i < col; i++) {
                for (int j = 0; j < 2; j++) {
                    free(ctx->error_buffer[i][j]);
                }
                free(ctx->error_buffer[i]);
            }
            free(ctx->error_buffer);
            return ERROR_MEMORY_ALLOCATION;
        }
        
        for (int row_buf = 0; row_buf < 2; row_buf++) {
            ctx->error_buffer[col][row_buf] = calloc(3, sizeof(short));
            if (!ctx->error_buffer[col][row_buf]) {
                /* Cleanup on failure */
                for (int i = 0; i <= col; i++) {
                    for (int j = 0; j < (i == col ? row_buf : 2); j++) {
                        free(ctx->error_buffer[i][j]);
                    }
                    free(ctx->error_buffer[i]);
                }
                free(ctx->error_buffer);
                return ERROR_MEMORY_ALLOCATION;
            }
        }
    }
    
    return SUCCESS;
}

/* Cleanup RGB dithering context */
void cleanup_rgb_dither_context(DitherContext *ctx) {
    if (!ctx || !ctx->error_buffer) return;
    
    for (int col = 0; col < ctx->cols; col++) {
        if (ctx->error_buffer[col]) {
            for (int row_buf = 0; row_buf < 2; row_buf++) {
                free(ctx->error_buffer[col][row_buf]);
            }
            free(ctx->error_buffer[col]);
        }
    }
    free(ctx->error_buffer);
    ctx->error_buffer = NULL;
}

/* Apply Floyd-Steinberg dithering to RGB color */
void apply_rgb_floyd_steinberg(DitherContext *ctx, int col, int row, RGBColor *color, RGBColor *quantized) {
    if (!ctx || !color || !quantized) return;
    
    int current_buf = row & 1;
    int next_buf = (~row) & 1;
    
    /* Add accumulated error */
    short r = color->r + ctx->error_buffer[col][current_buf][0];
    short g = color->g + ctx->error_buffer[col][current_buf][1];
    short b = color->b + ctx->error_buffer[col][current_buf][2];
    
    /* Store adjusted color */
    color->r = r;
    color->g = g;
    color->b = b;
    
    /* Calculate quantization error */
    short error_r = r - quantized->r;
    short error_g = g - quantized->g;
    short error_b = b - quantized->b;
    
    /* Diffuse error to neighboring pixels */
    if (col < ctx->cols - 1) {
        /* Right pixel (x+1, y) */
        ctx->error_buffer[col + 1][current_buf][0] = DITHER_COEF_RIGHT * error_r / DITHER_TOTAL;
        ctx->error_buffer[col + 1][current_buf][1] = DITHER_COEF_RIGHT * error_g / DITHER_TOTAL;
        ctx->error_buffer[col + 1][current_buf][2] = DITHER_COEF_RIGHT * error_b / DITHER_TOTAL;
    }
    
    /* Clear next row buffer for this column */
    ctx->error_buffer[col][next_buf][0] = 0;
    ctx->error_buffer[col][next_buf][1] = 0;
    ctx->error_buffer[col][next_buf][2] = 0;
    
    /* Below pixel (x, y+1) */
    ctx->error_buffer[col][next_buf][0] += DITHER_COEF_BELOW * error_r / DITHER_TOTAL;
    ctx->error_buffer[col][next_buf][1] += DITHER_COEF_BELOW * error_g / DITHER_TOTAL;
    ctx->error_buffer[col][next_buf][2] += DITHER_COEF_BELOW * error_b / DITHER_TOTAL;
    
    if (col > 0) {
        /* Below-left pixel (x-1, y+1) */
        ctx->error_buffer[col - 1][next_buf][0] += DITHER_COEF_BELOW_LEFT * error_r / DITHER_TOTAL;
        ctx->error_buffer[col - 1][next_buf][1] += DITHER_COEF_BELOW_LEFT * error_g / DITHER_TOTAL;
        ctx->error_buffer[col - 1][next_buf][2] += DITHER_COEF_BELOW_LEFT * error_b / DITHER_TOTAL;
    }
    
    if (col < ctx->cols - 1) {
        /* Below-right pixel (x+1, y+1) */
        ctx->error_buffer[col + 1][next_buf][0] += DITHER_COEF_BELOW_RIGHT * error_r / DITHER_TOTAL;
        ctx->error_buffer[col + 1][next_buf][1] += DITHER_COEF_BELOW_RIGHT * error_g / DITHER_TOTAL;
        ctx->error_buffer[col + 1][next_buf][2] += DITHER_COEF_BELOW_RIGHT * error_b / DITHER_TOTAL;
    }
}

/* Quantize RGB color to 216-color cube */
int quantize_rgb_to_216_cube(RGBColor *color) {
    if (!color) return 0;
    
    /* Quantize each component to 6 levels (0-5) */
    short qr = (color->r * COLOR_LEVELS) / 256;
    short qg = (color->g * COLOR_LEVELS) / 256;
    short qb = (color->b * COLOR_LEVELS) / 256;
    
    /* Clamp to valid range */
    if (qr < 0) qr = 0; else if (qr >= COLOR_LEVELS) qr = COLOR_LEVELS - 1;
    if (qg < 0) qg = 0; else if (qg >= COLOR_LEVELS) qg = COLOR_LEVELS - 1;
    if (qb < 0) qb = 0; else if (qb >= COLOR_LEVELS) qb = COLOR_LEVELS - 1;
    
    /* Calculate quantized color values */
    color->r = (qr * 256) / COLOR_LEVELS;
    color->g = (qg * 256) / COLOR_LEVELS;
    color->b = (qb * 256) / COLOR_LEVELS;
    
    /* Return 216-color index (16-231) */
    return COLOR_OFFSET + 36 * qr + 6 * qg + qb;
}

/* Find closest color in palette */
int find_closest_color_in_palette(RGBColor *color, pixel *palette, int palette_size) {
    if (!color || !palette || palette_size <= 0) return 0;
    
    long long min_distance = LLONG_MAX;
    int closest_index = 0;
    RGBColor closest_color = {0, 0, 0};
    
    for (int i = 0; i < palette_size; i++) {
        short pr = PPM_GETR(palette[i]);
        short pg = PPM_GETG(palette[i]);
        short pb = PPM_GETB(palette[i]);
        
        /* Calculate squared Euclidean distance */
        long long dr = color->r - pr;
        long long dg = color->g - pg;
        long long db = color->b - pb;
        long long distance = dr * dr + dg * dg + db * db;
        
        if (distance < min_distance) {
            min_distance = distance;
            closest_index = i;
            closest_color.r = pr;
            closest_color.g = pg;
            closest_color.b = pb;
            
            if (distance == 0) break; /* Exact match */
        }
    }
    
    /* Update color to quantized value */
    color->r = closest_color.r;
    color->g = closest_color.g;
    color->b = closest_color.b;
    
    return closest_index;
}