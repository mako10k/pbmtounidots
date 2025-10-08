bin_PROGRAMS = pbmtounidots ppmtoterm24bitscolor ppmtoterm256color ppmtoterm256colorpallette buffer

# Common library for shared functionality
noinst_LTLIBRARIES = libcommon.la
libcommon_la_SOURCES = utils.c pixel_processing.c dithering.c output.c
libcommon_la_CFLAGS = @NETPBM_CFLAGS@

pbmtounidots_SOURCES = pbmtounidots.c
pbmtounidots_LDADD = libcommon.la @NETPBM_LIBS@
pbmtounidots_CFLAGS = @NETPBM_CFLAGS@

ppmtoterm24bitscolor_SOURCES = ppmtoterm24bitscolor.c
ppmtoterm24bitscolor_LDADD = libcommon.la @NETPBM_LIBS@
ppmtoterm24bitscolor_CFLAGS = @NETPBM_CFLAGS@

ppmtoterm256color_SOURCES = ppmtoterm256color.c
ppmtoterm256color_LDADD = libcommon.la @NETPBM_LIBS@
ppmtoterm256color_CFLAGS = @NETPBM_CFLAGS@

ppmtoterm256colorpallette_SOURCES = ppmtoterm256colorpallette.c
ppmtoterm256colorpallette_LDADD = libcommon.la @NETPBM_LIBS@
ppmtoterm256colorpallette_CFLAGS = @NETPBM_CFLAGS@

buffer_SOURCES = buffer.c

AM_CFLAGS = -Wall -O3 -I/usr/include/netpbm

man1_MANS = pbmtounidots.1

