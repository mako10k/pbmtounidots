#include <limits.h>
#include <ppm.h>
#include "common.h"
#include "utils.h"
#include "dithering.h"

static ErrorCode load_colormap(const char *filename, pixel **palette, int *colors) {
    if (!filename || !palette || !colors) {
        return ERROR_INVALID_ARGUMENT;
    }
    
    FILE *fp = safe_open_file(filename, "r");
    if (!fp) {
        return ERROR_FILE_NOT_FOUND;
    }
    
    int cols, rows, format;
    pixval maxval;
    ppm_readppminit(fp, &cols, &rows, &maxval, &format);
    
    int max_colors = *colors;
    int total_pixels = cols * rows;
    
    if (total_pixels > max_colors) {
        fprintf(stderr, "using first %d colors from colormap file\n", max_colors);
        *colors = max_colors;
    } else {
        *colors = total_pixels;
    }
    
    *palette = safe_malloc(*colors * sizeof(pixel));
    if (!*palette) {
        safe_close_file(&fp);
        return ERROR_MEMORY_ALLOCATION;
    }
    
    int color_count = 0;
    for (int row = 0; row < rows && color_count < *colors; row++) {
        pixel *pixelrow = ppm_allocrow(cols);
        if (!pixelrow) {
            safe_free((void**)palette);
            safe_close_file(&fp);
            return ERROR_MEMORY_ALLOCATION;
        }
        
        ppm_readppmrow(fp, pixelrow, cols, maxval, format);
        
        for (int col = 0; col < cols && color_count < *colors; col++) {
            (*palette)[color_count++] = pixelrow[col];
        }
        
        ppm_freerow(pixelrow);
    }
    
    safe_close_file(&fp);
    
    /* Output color palette to terminal */
    for (int c = 0; c < *colors; c++) {
        printf("\e]4;%d;#%02x%02x%02x\a", 16 + c, 
               PPM_GETR((*palette)[c]),
               PPM_GETG((*palette)[c]), 
               PPM_GETB((*palette)[c]));
    }
    
    return SUCCESS;
}

int main(int argc, char *argv[]) {
    ppm_init(&argc, argv);
    
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <colormap_file>\n", argv[0]);
        return 1;
    }
    
    int colors = 240;
    pixel *palette = NULL;
    
    ErrorCode result = load_colormap(argv[1], &palette, &colors);
    if (result != SUCCESS) {
        handle_error(result, "Failed to load colormap");
        return 1;
    }
    
    FILE *fp = safe_open_file("/dev/fd/0", "r");
    if (!fp) {
        handle_error(ERROR_FILE_NOT_FOUND, "Failed to open input stream");
        safe_free((void**)&palette);
        return 1;
    }
    
    int cols, rows, format;
    pixval maxval;
    ppm_readppminit(fp, &cols, &rows, &maxval, &format);
    
    pixel *pixelrow = ppm_allocrow(cols);
    if (!pixelrow) {
        handle_error(ERROR_MEMORY_ALLOCATION, "Failed to allocate pixel row");
        safe_free((void**)&palette);
        safe_close_file(&fp);
        return 1;
    }
    
    DitherContext dither_ctx;
    if (init_rgb_dither_context(&dither_ctx, cols) != SUCCESS) {
        handle_error(ERROR_MEMORY_ALLOCATION, "Failed to initialize dithering context");
        ppm_freerow(pixelrow);
        safe_free((void**)&palette);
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
            
            /* Find closest color in palette */
            RGBColor quantized = color;
            int color_index = find_closest_color_in_palette(&quantized, palette, colors);
            
            /* Apply Floyd-Steinberg dithering */
            apply_rgb_floyd_steinberg(&dither_ctx, col, row, &color, &quantized);
            
            /* Output color escape sequence only if changed */
            if (prev_color != color_index) {
                printf("\e[48;5;%dm", color_index + 16);
                prev_color = color_index;
            }
            
            putchar(' ');
        }
        
        if (row < rows - 1) {
            printf("\n");
        }
    }
    
    printf("\e[49m");
    
    cleanup_rgb_dither_context(&dither_ctx);
    ppm_freerow(pixelrow);
    safe_free((void**)&palette);
    safe_close_file(&fp);
    
    return 0;
}