#include <ppm.h>
#include "utils.h"

int main(int argc, char *argv[]) {
    ppm_init(&argc, argv);
    
    FILE *fp = safe_open_file("/dev/fd/0", "r");
    if (!fp) {
        handle_error(ERROR_FILE_NOT_FOUND, "Failed to open input stream");
        return 1;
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
    
    for (int row = 0; row < rows; row++) {
        ppm_readppmrow(fp, pixelrow, cols, maxval, format);
        for (int col = 0; col < cols; col++) {
            printf("\033[48;2;%d;%d;%dm ", 
                   PPM_GETR(pixelrow[col]),
                   PPM_GETG(pixelrow[col]), 
                   PPM_GETB(pixelrow[col]));
        }
        printf("\033[49m");
        if (row < rows - 1) {
            printf("\n");
        }
    }
    
    ppm_freerow(pixelrow);
    safe_close_file(&fp);
    return 0;
}