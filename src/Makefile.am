AM_CFLAGS = -Wall -Wextra

bin_PROGRAMS = gpxfilter gpxinfo gpxrewrite

common = include.h mem_str.c mem_str.h waypoint.c waypoint.h
settings = ini_settings.c ini_settings.h

gpxfilter_SOURCES = gpxfilter.c $(settings) $(common)
gpxinfo_SOURCES = gpxinfo.c $(common)
gpxrewrite_SOURCES = gpxrewrite.c $(settings) $(common)
