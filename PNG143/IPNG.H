/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 2 -*-
 *
 * The contents of this file are subject to the Netscape Public License
 * Version 1.0 (the "NPL"); you may not use this file except in
 * compliance with the NPL.  You may obtain a copy of the NPL at
 * http://www.mozilla.org/NPL/
 *
 * Software distributed under the NPL is distributed on an "AS IS" basis,
 * WITHOUT WARRANTY OF ANY KIND, either express or implied. See the NPL
 * for the specific language governing rights and limitations under the
 * NPL.
 *
 * The Initial Developer of this code under the NPL is Netscape
 * Communications Corporation.  Portions created by Netscape are
 * Copyright (C) 1998 Netscape Communications Corporation.  All Rights
 * Reserved.
 */

/* Stage 143: adapted from original ipng.h, using one decoder per container.
 * The current PM backend is opaque 24-bit RGB. */
#ifndef M7_IPNG143_H
#define M7_IPNG143_H
#define M7_PNG_MAX_BYTES 16777216UL
#define M7_PNG_MAX_PIXELS 4194304UL
#define M7_PNG_MAX_DIM 4096UL

typedef struct ipng_str {
    png_structp pngs_p;
    png_infop info_p;
    il_container *ic;
    png_uint_32 width, height, rowbytes;
    png_uint_32 rows_seen;
    unsigned long bytes_seen;
    int channels, interlaced, header_seen, end_seen;
    png_bytep rows;       /* only Adam7 needs a retained image buffer */
    png_bytep rgb;        /* one opaque RGB output scanline */
    unsigned int red, green, blue;
} ipng_struct, *ipng_structp;

void info_callback(png_structp, png_infop);
void row_callback(png_structp, png_bytep, png_uint_32, int);
void end_callback(png_structp, png_infop);
#endif
