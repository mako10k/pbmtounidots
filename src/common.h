#ifndef COMMON_H
#define COMMON_H

#include <pam.h>
#include <stdio.h>
#include <stdlib.h>

/* RGB to Grayscale conversion coefficients (ITU-R BT.601) */
#define RGB_TO_GRAY_R 0.299
#define RGB_TO_GRAY_G 0.587
#define RGB_TO_GRAY_B 0.114

/* Floyd-Steinberg dithering diffusion coefficients */
#define DITHER_COEF_RIGHT 7      /* x+1, y   (DIFPZ) */
#define DITHER_COEF_BELOW_LEFT 3 /* x-1, y+1 (DIFNP) */
#define DITHER_COEF_BELOW 5      /* x,   y+1 (DIFZP) */
#define DITHER_COEF_BELOW_RIGHT 1 /* x+1, y+1 (DIFPP) */
#define DITHER_TOTAL (DITHER_COEF_RIGHT + DITHER_COEF_BELOW_LEFT + DITHER_COEF_BELOW + DITHER_COEF_BELOW_RIGHT)

/* Color quantization for 216-color cube */
#define COLOR_LEVELS 6
#define COLOR_OFFSET 16

/* Braille Unicode range */
#define BRAILLE_BASE 0x2800

/* Default processing parameters */
#define DEFAULT_THRESHOLD 0.5
#define DEFAULT_MODE_FLOYD 0
#define DEFAULT_MODE_EDGE 1

/* Error codes */
typedef enum {
    SUCCESS = 0,
    ERROR_FILE_NOT_FOUND,
    ERROR_INVALID_FORMAT,
    ERROR_MEMORY_ALLOCATION,
    ERROR_INVALID_ARGUMENT,
    ERROR_IO_FAILURE
} ErrorCode;

/* Processing modes */
typedef enum {
    MODE_FLOYD_STEINBERG = 0,
    MODE_EDGE_DETECTION = 1
} ProcessingMode;

/* Processing configuration */
typedef struct {
    double threshold;        /* Threshold for binary conversion (0.0-1.0) */
    ProcessingMode mode;     /* Processing algorithm to use */
    int inverse;            /* Invert output (0=normal, 1=inverted) */
    int no_newline;         /* Suppress final newline (0=add newline, 1=no newline) */
} ProcessingConfig;

/* Image processing context */
typedef struct {
    tuple **tuplerows;      /* Image data */
    int rows;               /* Image height */
    int cols;               /* Image width */
    sample maxval;          /* Maximum sample value */
    int bytes_per_sample;   /* Bytes per sample */
    char tuple_type[32];    /* Image type (PBM/PGM/PPM) */
} ImageContext;

/* Processing pipeline stage */
typedef struct {
    void (*process)(ImageContext *ctx, ProcessingConfig *config);
    const char *name;
    const char *description;
} ProcessingStage;

/* Initialize default processing configuration */
static inline void init_default_config(ProcessingConfig *config) {
    config->threshold = DEFAULT_THRESHOLD;
    config->mode = MODE_FLOYD_STEINBERG;
    config->inverse = 0;
    config->no_newline = 0;
}

/* Initialize image context */
static inline void init_image_context(ImageContext *ctx) {
    ctx->tuplerows = NULL;
    ctx->rows = 0;
    ctx->cols = 0;
    ctx->maxval = 0;
    ctx->bytes_per_sample = 0;
    ctx->tuple_type[0] = '\0';
}

#endif /* COMMON_H */