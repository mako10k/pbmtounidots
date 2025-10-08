#include "utils.h"
#include <string.h>
#include <errno.h>

/* Memory management functions */

void* safe_malloc(size_t size) {
    void* ptr = malloc(size);
    if (ptr == NULL) {
        handle_error(ERROR_MEMORY_ALLOCATION, "Failed to allocate memory");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

void* safe_realloc(void* ptr, size_t size) {
    void* new_ptr = realloc(ptr, size);
    if (new_ptr == NULL && size > 0) {
        handle_error(ERROR_MEMORY_ALLOCATION, "Failed to reallocate memory");
        exit(EXIT_FAILURE);
    }
    return new_ptr;
}

void safe_free(void** ptr) {
    if (ptr != NULL && *ptr != NULL) {
        free(*ptr);
        *ptr = NULL;
    }
}

/* Error handling functions */

const char* error_code_to_string(ErrorCode code) {
    switch (code) {
        case SUCCESS:
            return "Success";
        case ERROR_FILE_NOT_FOUND:
            return "File not found";
        case ERROR_INVALID_FORMAT:
            return "Invalid file format";
        case ERROR_MEMORY_ALLOCATION:
            return "Memory allocation error";
        case ERROR_INVALID_ARGUMENT:
            return "Invalid argument";
        case ERROR_IO_FAILURE:
            return "I/O operation failed";
        default:
            return "Unknown error";
    }
}

void handle_error(ErrorCode code, const char* message) {
    fprintf(stderr, "Error: %s", error_code_to_string(code));
    if (message != NULL) {
        fprintf(stderr, " - %s", message);
    }
    fprintf(stderr, "\n");
}

/* File I/O functions */

FILE* safe_open_file(const char* filename, const char* mode) {
    if (filename == NULL || strcmp(filename, "-") == 0 || strcmp(filename, "/dev/stdin") == 0) {
        return stdin;
    }
    
    FILE* fp = pm_openr(filename);
    if (fp == NULL) {
        handle_error(ERROR_FILE_NOT_FOUND, filename);
        exit(EXIT_FAILURE);
    }
    return fp;
}

void safe_close_file(FILE** fp) {
    if (fp != NULL && *fp != NULL && *fp != stdin && *fp != stdout) {
        pm_close(*fp);
        *fp = NULL;
    }
}

/* Image processing utility functions */

sample rgb_to_gray(sample r, sample g, sample b, sample maxval) {
    double gray = r * RGB_TO_GRAY_R + g * RGB_TO_GRAY_G + b * RGB_TO_GRAY_B;
    return (sample)(gray + 0.5);  /* Round to nearest integer */
}

int apply_threshold(sample value, sample maxval, double threshold, int inverse) {
    int result = (value >= maxval * threshold) ? 1 : 0;
    return inverse ? (1 - result) : result;
}

/* Braille output utilities */

void output_braille_char(int codepoint) {
    output_utf8_char(BRAILLE_BASE + codepoint);
}

void output_utf8_char(int codepoint) {
    if (codepoint <= 0x7F) {
        /* 1-byte UTF-8 */
        putchar(codepoint);
    } else if (codepoint <= 0x7FF) {
        /* 2-byte UTF-8 */
        putchar(0xC0 | (codepoint >> 6));
        putchar(0x80 | (codepoint & 0x3F));
    } else if (codepoint <= 0xFFFF) {
        /* 3-byte UTF-8 */
        putchar(0xE0 | (codepoint >> 12));
        putchar(0x80 | ((codepoint >> 6) & 0x3F));
        putchar(0x80 | (codepoint & 0x3F));
    } else {
        /* 4-byte UTF-8 */
        putchar(0xF0 | (codepoint >> 18));
        putchar(0x80 | ((codepoint >> 12) & 0x3F));
        putchar(0x80 | ((codepoint >> 6) & 0x3F));
        putchar(0x80 | (codepoint & 0x3F));
    }
}

/* Configuration utilities */

ErrorCode parse_threshold(const char* str, double* threshold) {
    if (str == NULL || threshold == NULL) {
        return ERROR_INVALID_ARGUMENT;
    }
    
    char* endptr;
    errno = 0;
    double value = strtod(str, &endptr);
    
    if (errno != 0 || *endptr != '\0' || value < 0.0 || value > 1.0) {
        return ERROR_INVALID_ARGUMENT;
    }
    
    *threshold = value;
    return SUCCESS;
}

void print_usage(const char* program_name, FILE* output) {
    fprintf(output, "Usage: %s [-f|-e|-n|-t threshold|-i] [pbmfile]\n", program_name);
    fprintf(output, "Convert PBM/PGM/PPM images to Unicode Braille patterns.\n\n");
    fprintf(output, "Options:\n");
    fprintf(output, "  -f              Use Floyd-Steinberg dithering (default)\n");
    fprintf(output, "  -e              Use edge detection\n");
    fprintf(output, "  -n              No newline at end\n");
    fprintf(output, "  -t threshold    Threshold value (0.0-1.0, default: 0.5)\n");
    fprintf(output, "  -i              Invert output\n");
    fprintf(output, "  -h              Show this help\n\n");
    fprintf(output, "If no file is specified, reads from standard input.\n");
}

/* Image context utilities */

ErrorCode load_image_context(ImageContext* ctx, FILE* fp) {
    if (ctx == NULL || fp == NULL) {
        return ERROR_INVALID_ARGUMENT;
    }
    
    init_image_context(ctx);
    
    struct pam inpam;
    memset(&inpam, 0, sizeof(struct pam));
    
    ctx->tuplerows = pnm_readpam(fp, &inpam, sizeof(struct pam));
    if (ctx->tuplerows == NULL) {
        return ERROR_INVALID_FORMAT;
    }
    
    ctx->rows = inpam.height;
    ctx->cols = inpam.width;
    ctx->maxval = inpam.maxval;
    ctx->bytes_per_sample = inpam.bytes_per_sample;
    strncpy(ctx->tuple_type, inpam.tuple_type, sizeof(ctx->tuple_type) - 1);
    ctx->tuple_type[sizeof(ctx->tuple_type) - 1] = '\0';
    
    return SUCCESS;
}

void cleanup_image_context(ImageContext* ctx) {
    if (ctx != NULL && ctx->tuplerows != NULL) {
        /* Note: NetPBM library handles cleanup of tuplerows internally */
        init_image_context(ctx);
    }
}

/* Print usage information for color tools */
void print_color_usage(FILE *fp, int argc, char *argv[], const char *tool_name) {
    fprintf(fp, "\n");
    fprintf(fp, "Usage:\n");
    fprintf(fp, "  %s [netpbm options] [options] [file]\n", argv[0]);
    fprintf(fp, "\n");
    fprintf(fp, "Options:\n");
    fprintf(fp, "\n");
    if (strcmp(tool_name, "ppmtoterm256color") == 0) {
        fprintf(fp, "  -i : init default 256 color\n");
        fprintf(fp, "  -n : no action\n");
        fprintf(fp, "\n");
    }
    fprintf(fp, "  -h : print this help\n");
    fprintf(fp, "\n");
}

/* Initialize default 216-color palette */
void init_default_216_color_palette(void) {
    for (int c = 0; c < 216; c++) {
        printf("\e]4;%d;#%02x%02x%02x\a", c + 16, 
               (c / 36) * 51, 
               (c / 6 % 6) * 51, 
               (c % 6) * 51);
    }
}