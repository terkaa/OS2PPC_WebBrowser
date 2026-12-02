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

/* Original M7 progressive PNG entry points, adapted for static PPC linking.
 * Use a live setjmp target on EVERY call into libpng; no delayed animation. */
#include "PNG.H"
#include "IF_S8A7D.H"
#include "NSIIA451.H"
#include "IF.H"
#include "IPNG.H"
#include "PNGDEC.H"
#include "MERRORS.H"

int il_png_init(il_container *ic)
{
    ipng_struct *p;
    NI_ColorSpace *cs;
    NI_RGBBits *rgb;
    if (!ic || !ic->src_header || !ic->src_header->color_space || ic->ds)
        return 0;
    p = PR_NEWZAP(ipng_struct);
    if (!p) return 0;
    p->ic = ic;
    p->red = p->green = p->blue = 255;
    if (ic->background_color) {
        p->red = ic->background_color->red;
        p->green = ic->background_color->green;
        p->blue = ic->background_color->blue;
    }
    ic->ds = p;
    cs = ic->src_header->color_space;
    cs->type = NI_TrueColor;
    cs->pixmap_depth = 24;
    rgb = &cs->bit_alloc.rgb;
    rgb->red_bits = 8; rgb->red_shift = 16;
    rgb->green_bits = 8; rgb->green_shift = 8;
    rgb->blue_bits = 8; rgb->blue_shift = 0;
    return 1;
}

int il_png_write(il_container *ic, const unsigned char *buf, int32 len)
{
    ipng_struct *p = ic ? (ipng_struct *)ic->ds : 0;
    if (!p || len < 0 || (!buf && len)) return MK_IMAGE_LOSSAGE;
    if (!len || p->end_seen) return 1;
    if ((unsigned long)len > M7_PNG_MAX_BYTES - p->bytes_seen) {
        il_png_abort(ic);
        return MK_IMAGE_LOSSAGE;
    }
    p->bytes_seen += (unsigned long)len;
    if (!p->pngs_p) {
        p->pngs_p = png_create_read_struct(PNG_LIBPNG_VER_STRING, 0, 0, 0);
        if (!p->pngs_p) { il_png_abort(ic); return MK_IMAGE_LOSSAGE; }
    }
    if (setjmp(p->pngs_p->jmpbuf)) {
        il_png_abort(ic);
        return MK_IMAGE_LOSSAGE;
    }
    if (!p->info_p) {
        p->info_p = png_create_info_struct(p->pngs_p);
        if (!p->info_p) { il_png_abort(ic); return MK_IMAGE_LOSSAGE; }
        png_set_progressive_read_fn(p->pngs_p, p, info_callback, row_callback, end_callback);
    }
    png_process_data(p->pngs_p, p->info_p, (png_bytep)buf, (png_size_t)len);
    return 1;
}

unsigned int il_png_write_ready(il_container *ic)
{
    /* The M7 stream driver uses a Boolean readiness result. */
    return 1;
}

void il_png_abort(il_container *ic)
{
    ipng_struct *p = ic ? (ipng_struct *)ic->ds : 0;
    if (!p) return;
    ic->ds = 0;
    if (p->pngs_p) png_destroy_read_struct(&p->pngs_p, &p->info_p, 0);
    PR_FREEIF(p->rows);
    PR_FREEIF(p->rgb);
    PR_FREEIF(p);
}

void il_png_complete(il_container *ic)
{
    ipng_struct *p = ic ? (ipng_struct *)ic->ds : 0;
    if (!p || !p->end_seen || !p->header_seen) {
        /* A truncated PNG is not a successful load. This also frees p. */
        if (ic) IL_StreamAbort(ic, MK_IMAGE_LOSSAGE);
        return;
    }
    il_png_abort(ic);
    /* The same completion sequence as the working M7 JPEG decoder. */
    ic->imgdcb->ImgDCBHaveImageAll();
    ic->imgdcb->ImgDCBHaveImageFrame();
}
