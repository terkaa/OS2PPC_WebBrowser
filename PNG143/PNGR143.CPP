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

/* Original png_png.cpp progressive callback structure, adapted to the
 * opaque PM bitmap. libpng performs unpacking/expansion and Adam7 merging.
 * Alpha is flattened against the requested colour or white; no mask. */
#include "PNG.H"
#include "IF_S8A7D.H"
#include "NSIIA451.H"
#include "IPNG.H"

static ipng_struct *get_state(png_structp png_ptr)
{
    return (ipng_struct *)png_get_progressive_ptr(png_ptr);
}

void info_callback(png_structp png_ptr, png_infop info)
{
    ipng_struct *p = get_state(png_ptr);
    int depth, color, interlace, compression, filter;
    il_container *ic = p->ic;
    if (p->header_seen || !png_get_IHDR(png_ptr, info, &p->width, &p->height,
          &depth, &color, &interlace, &compression, &filter))
        png_error(png_ptr, "Missing or repeated PNG header");
    if (!p->width || !p->height || p->width > M7_PNG_MAX_DIM ||
        p->height > M7_PNG_MAX_DIM || p->width * p->height > M7_PNG_MAX_PIXELS)
        png_error(png_ptr, "PNG exceeds PPC image limit");
    if (color == PNG_COLOR_TYPE_PALETTE || (color == PNG_COLOR_TYPE_GRAY && depth < 8) ||
        png_get_valid(png_ptr, info, PNG_INFO_tRNS))
        png_set_expand(png_ptr);
    if (depth == 16) png_set_strip_16(png_ptr);
    if (color == PNG_COLOR_TYPE_GRAY || color == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png_ptr);
    p->interlaced = (interlace == PNG_INTERLACE_ADAM7);
    if (p->interlaced) png_set_interlace_handling(png_ptr);
    png_read_update_info(png_ptr, info);
    p->channels = png_get_channels(png_ptr, info);
    p->rowbytes = png_get_rowbytes(png_ptr, info);
    if ((p->channels != 3 && p->channels != 4) ||
        p->rowbytes != p->width * (png_uint_32)p->channels)
        png_error(png_ptr, "Unsupported expanded PNG row");
    if (p->channels == 4) {
        p->rgb = (png_bytep)PR_MALLOC(p->width * 3);
        if (!p->rgb) png_error(png_ptr, "PNG row memory");
    }
    if (p->interlaced) {
        p->rows = (png_bytep)PR_CALLOC(p->rowbytes * p->height);
        if (!p->rows) png_error(png_ptr, "PNG interlace memory");
    }
    ic->src_header->width = p->width;
    ic->src_header->height = p->height;
    if (ic->imgdcb->ImgDCBImageSize() != 0 || !ic->image || !ic->image->bits)
        png_error(png_ptr, "PNG bitmap allocation failed");
    ic->imgdcb->ImgDCBSetupColorspaceConverter();
    if (!ic->converter) png_error(png_ptr, "PNG colour converter failed");
    p->header_seen = 1;
}

static void emit_row(ipng_struct *p, png_bytep row, png_uint_32 n)
{
    png_bytep rgb = row;
    if (p->channels == 4) {
        png_uint_32 x;
        rgb = p->rgb;
        for (x = 0; x < p->width; ++x) {
            unsigned int a = row[3];
            unsigned int inv = 255 - a;
            rgb[3*x]   = (png_byte)((row[0]*a + p->red*inv + 127)/255);
            rgb[3*x+1] = (png_byte)((row[1]*a + p->green*inv + 127)/255);
            rgb[3*x+2] = (png_byte)((row[2]*a + p->blue*inv + 127)/255);
            row += 4;
        }
    }
    p->ic->imgdcb->ImgDCBHaveRow(0, rgb, 0, (int)p->width, (int)n, 1, ilErase, IL_FINAL_PASS);
}

void row_callback(png_structp png_ptr, png_bytep new_row, png_uint_32 row_num, int pass)
{
    ipng_struct *p = get_state(png_ptr);
    if (!p->header_seen || row_num >= p->height)
        png_error(png_ptr, "Invalid PNG row");
    if (!new_row) return;
    if (p->interlaced) {
        png_progressive_combine_row(png_ptr, p->rows + row_num*p->rowbytes, new_row);
    } else {
        if (row_num != p->rows_seen) png_error(png_ptr, "Unexpected PNG row order");
        emit_row(p, new_row, row_num);
        ++p->rows_seen;
    }
}

void end_callback(png_structp png_ptr, png_infop info)
{
    ipng_struct *p = get_state(png_ptr);
    png_uint_32 n;
    if (!p->header_seen || p->end_seen) png_error(png_ptr, "Invalid PNG end");
    if (p->interlaced) {
        for (n = 0; n < p->height; ++n)
            emit_row(p, p->rows + n*p->rowbytes, n);
    } else if (p->rows_seen != p->height) {
        png_error(png_ptr, "Incomplete PNG image");
    }
    p->ic->imgdcb->ImgDCBFlushImage();
    p->end_seen = 1;
}
