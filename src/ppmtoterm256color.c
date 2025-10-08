#include <ppm.h>
#include <string.h>
#include <unistd.h>
#include "common.h"
#include "utils.h"
#include "dithering.h"

int main(int argc, char *argv[]) {
    ppm_init(&argc, argv);
    
    int opt;
    int opt_initcolor = 0;
    int opt_noaction = 0;
    char *arg_infile = "/dev/fd/0";
    
    while ((opt = getopt(argc, argv, "inh")) != -1) {
        switch (opt) {
        case 'i':
            opt_initcolor = 1;
            break;
        case 'n':
            opt_noaction = 1;
            break;
        case 'h':
            print_color_usage(stdout, argc, argv, "ppmtoterm256color");
            return 0;
        default:
            print_color_usage(stderr, argc, argv, "ppmtoterm256color");
            return 1;
        }
    }
    
    if (optind + 1 < argc) {
        fprintf(stderr, "too many arguments\n");
        print_color_usage(stderr, argc, argv, "ppmtoterm256color");
        return 1;
    } else if (optind < argc && strcmp("-", argv[optind]) != 0) {
        arg_infile = argv[optind++];
    }
    
    if (opt_initcolor) {
        init_default_216_color_palette();
    }
    
    FILE *fp = safe_open_file(arg_infile, "r");
    if (!fp) {
        handle_error(ERROR_FILE_NOT_FOUND, "Failed to open input file");
        return 1;
    }
    
    if (opt_noaction) {
        safe_close_file(&fp);
        return 0;
    }
    
    int cols, rows, format;
    pixval maxval;
    ppm_readppminit(fp, &cols, &rows, &maxval, &format);
    
    pixel *pixelrow = ppm_allocrow(cols);
    if (!pixelrow) {
        handle_error(ERROR_MEMORY_ALLOCATION, "Failed to allocate pixel row");
        safe_close_file(&fp);
        return 1;
    }
    
    DitherContext dither_ctx;
    if (init_rgb_dither_context(&dither_ctx, cols) != SUCCESS) {
        handle_error(ERROR_MEMORY_ALLOCATION, "Failed to initialize dithering context");
        ppm_freerow(pixelrow);
        safe_close_file(&fp);
        return 1;
    }
    
    int prev_color = -1;
    
    for (int row = 0; row < rows; row++) {
        ppm_readppmrow(fp, pixelrow, cols, maxval, format);
        
        for (int col = 0; col < cols; col++) {
            RGBColor color = {
                .r = PPM_GETR(pixelrow[col]),
                .g = PPM_GETG(pixelrow[col]),
                .b = PPM_GETB(pixelrow[col])
            };
            
            /* Quantize to 216-color cube and get quantized values */
            RGBColor quantized = color;
            int color_index = quantize_rgb_to_216_cube(&quantized);
            
            /* Apply Floyd-Steinberg dithering */
            apply_rgb_floyd_steinberg(&dither_ctx, col, row, &color, &quantized);
            
            /* Output color escape sequence only if changed */
            if (prev_color != color_index) {
                printf("\033[48;5;%dm", color_index);
                prev_color = color_index;
            }
            
            putchar(' ');
        }
        
        if (row < rows - 1) {
            printf("\n");
        }
    }
    
    printf("\033[49m");
    
    cleanup_rgb_dither_context(&dither_ctx);
    ppm_freerow(pixelrow);
    safe_close_file(&fp);
    
    return 0;
}