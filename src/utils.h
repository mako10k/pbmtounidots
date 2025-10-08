#ifndef UTILS_H
#define UTILS_H

#include "common.h"
#include <pam.h>
#include <stdio.h>
#include <stdlib.h>

/* Memory management */
void* safe_malloc(size_t size);
void* safe_realloc(void* ptr, size_t size);
void safe_free(void** ptr);

/* Error handling */
void handle_error(ErrorCode code, const char* message);
const char* error_code_to_string(ErrorCode code);

/* File I/O */
FILE* safe_open_file(const char* filename, const char* mode);
void safe_close_file(FILE** fp);

/* Image processing utilities */
sample rgb_to_gray(sample r, sample g, sample b, sample maxval);
int apply_threshold(sample value, sample maxval, double threshold, int inverse);

/* Braille output utilities */
void output_braille_char(int codepoint);
void output_utf8_char(int codepoint);

/* Configuration utilities */
ErrorCode parse_threshold(const char* str, double* threshold);
void print_usage(const char* program_name, FILE* output);

/* Image context utilities */
ErrorCode load_image_context(ImageContext* ctx, FILE* fp);
void cleanup_image_context(ImageContext* ctx);

/* Color tool utilities */
void print_color_usage(FILE *fp, int argc, char *argv[], const char *tool_name);
void init_default_216_color_palette(void);

/* Image format detection and conversion */
typedef enum {
    FORMAT_UNKNOWN = 0,
    FORMAT_PBM,
    FORMAT_PGM, 
    FORMAT_PPM,
    FORMAT_PAM,
    FORMAT_JPEG,
    FORMAT_PNG,
    FORMAT_GIF,
    FORMAT_BMP,
    FORMAT_TIFF,
    FORMAT_WEBP
} ImageFormat;

ImageFormat detect_image_format(const char *filename);
ErrorCode convert_to_pnm_format(const char *input_filename, ImageFormat format, 
                                char **temp_filename);
void cleanup_temp_file(char **temp_filename);

#endif /* UTILS_H */