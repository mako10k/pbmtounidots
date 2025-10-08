#include <locale.h>
#include <pam.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "common.h"
#include "utils.h"
#include "pixel_processing.h"
#include "dithering.h"
#include "output.h"

/* Processing pipeline functions */
static void process_pbm_image(ImageContext *ctx, ProcessingConfig *config);
static void process_pgm_image(ImageContext *ctx, ProcessingConfig *config);
static void process_ppm_image(ImageContext *ctx, ProcessingConfig *config);

/* Argument parsing */
static ErrorCode parse_arguments(int argc, char **argv, ProcessingConfig *config, 
                                const char **filename);

int main(int argc, char **argv) {
    setlocale(LC_ALL, "");
    pm_proginit(&argc, (const char **)argv);
    
    ProcessingConfig config;
    const char *filename = NULL;
    
    init_default_config(&config);
    
    ErrorCode result = parse_arguments(argc, argv, &config, &filename);
    if (result != SUCCESS) {
        return EXIT_FAILURE;
    }
    
    FILE *fp = safe_open_file(filename, "r");
    if (fp == NULL) {
        return EXIT_FAILURE;
    }
    
    ImageContext ctx;
    result = load_image_context(&ctx, fp);
    if (result != SUCCESS) {
        safe_close_file(&fp);
        handle_error(result, "Failed to load image");
        return EXIT_FAILURE;
    }
    
    safe_close_file(&fp);
    
    /* Process image based on type */
    if (strcmp(ctx.tuple_type, PAM_PBM_TUPLETYPE) == 0) {
        process_pbm_image(&ctx, &config);
    } else if (strcmp(ctx.tuple_type, PAM_PGM_TUPLETYPE) == 0) {
        process_pgm_image(&ctx, &config);
    } else if (strcmp(ctx.tuple_type, PAM_PPM_TUPLETYPE) == 0) {
        process_ppm_image(&ctx, &config);
    } else {
        handle_error(ERROR_INVALID_FORMAT, "Input must be PBM, PGM, or PPM");
        cleanup_image_context(&ctx);
        return EXIT_FAILURE;
    }
    
    output_braille_pattern(&ctx, &config);
    
    if (!config.no_newline) {
        putchar('\n');
    }
    
    cleanup_image_context(&ctx);
    return EXIT_SUCCESS;
}

static void process_pbm_image(ImageContext *ctx, ProcessingConfig *config) {
    /* PBM images are already binary, no additional processing needed */
    (void)ctx;    /* Unused parameter */
    (void)config; /* Unused parameter */
}

static void process_pgm_image(ImageContext *ctx, ProcessingConfig *config) {
    if (config->mode == MODE_FLOYD_STEINBERG) {
        floyd_steinberg_dither(ctx, config->threshold);
    } else {
        apply_edge_detection(ctx, config->threshold);
    }
}

static void process_ppm_image(ImageContext *ctx, ProcessingConfig *config) {
    /* Convert RGB to grayscale first */
    convert_rgb_to_gray(ctx);
    
    /* Then apply the same processing as PGM */
    process_pgm_image(ctx, config);
}

static ErrorCode parse_arguments(int argc, char **argv, ProcessingConfig *config, 
                                const char **filename) {
    int opt;
    
    while ((opt = getopt(argc, argv, "fent:ih")) != -1) {
        switch (opt) {
            case 'f':
                config->mode = MODE_FLOYD_STEINBERG;
                break;
            case 'e':
                config->mode = MODE_EDGE_DETECTION;
                break;
            case 'n':
                config->no_newline = 1;
                break;
            case 't':
                if (parse_threshold(optarg, &config->threshold) != SUCCESS) {
                    handle_error(ERROR_INVALID_ARGUMENT, 
                                "threshold must be a number between 0 and 1");
                    return ERROR_INVALID_ARGUMENT;
                }
                break;
            case 'i':
                config->inverse = 1;
                break;
            case 'h':
                print_usage(argv[0], stdout);
                exit(EXIT_SUCCESS);
            default:
                print_usage(argv[0], stderr);
                return ERROR_INVALID_ARGUMENT;
        }
    }
    
    if (optind < argc - 1) {
        handle_error(ERROR_INVALID_ARGUMENT, "too many arguments");
        print_usage(argv[0], stderr);
        return ERROR_INVALID_ARGUMENT;
    }
    
    *filename = (optind < argc) ? argv[optind] : NULL;
    return SUCCESS;
}