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

/* -*- Mode: C; tab-width: 4 -*-
 *   gif.c --- GIF87 & GIF89 Image decoder
 */



/* 
The Graphics Interchange Format(c) is the copyright property of CompuServe
Incorporated. Only CompuServe Incorporated is authorized to define, redefine,
enhance, alter, modify or change in any way the definition of the format.

CompuServe Incorporated hereby grants a limited, non-exclusive, royalty-free
license for the use of the Graphics Interchange Format(sm) in computer
software; computer software utilizing GIF(sm) must acknowledge ownership of the
Graphics Interchange Format and its Service Mark by CompuServe Incorporated, in
User and Technical Documentation. Computer software utilizing GIF, which is
distributed or may be distributed without User or Technical Documentation must
display to the screen or printer a message acknowledging ownership of the
Graphics Interchange Format and the Service Mark by CompuServe Incorporated; in
this case, the acknowledgement may be displayed in an opening screen or leading
banner, or a closing screen or trailing banner. A message such as the following
may be used:

      "The Graphics Interchange Format(c) is the Copyright property of
      CompuServe Incorporated. GIF(sm) is a Service Mark property of
      CompuServe Incorporated."

For further information, please contact :

      CompuServe Incorporated
      Graphics Technology Department
      5000 Arlington Center Boulevard
      Columbus, Ohio  43220
      U. S. A.

CompuServe Incorporated maintains a mailing list with all those individuals and
organizations who wish to receive copies of this document when it is corrected
or revised. This service is offered free of charge; please provide us with your
mailing address.

*/

#include "IF_S8A7D.H"
#include "NSIIA451.H"
#include "IF.H"
#include "MERRORS.H"
#include "GIF.H"
#include <string.h>

/* M7 PPC static first-frame GIF adapter. No timers or native masks. */
#define M7_GIF_MAX_DIM 4096UL
#define M7_GIF_MAX_PIXELS 4194304UL
#define M7_GIF_MAX_BYTES 16777216UL

#define HOWMANY(x, r)     (((x) + ((r) - 1)) / (r))
#define ROUNDUP(x, r)     (HOWMANY(x, r) * (r))



#ifndef MAX
#    define MAX(x, y)	(((x) > (y)) ? (x) : (y))
#endif

PR_BEGIN_EXTERN_C
extern int MK_OUT_OF_MEMORY;
PR_END_EXTERN_C

#ifdef PROFILE
#    pragma profile on
#endif

/* List of possible parsing states */
typedef enum {
	gif_gather,
	gif_init,					/*1*/
	gif_type,
	gif_version,
	gif_global_header,
	gif_global_colormap,
	gif_image_start,			/*6*/
	gif_image_header,
	gif_image_colormap,
	gif_image_body,
	gif_lzw_start,
	gif_lzw,					/*11*/
	gif_sub_block,
	gif_extension,
	gif_control_extension,
	gif_consume_block,
	gif_skip_block,
	gif_done,					/*17*/
	gif_oom,
	gif_error,
    gif_comment_extension,
    gif_application_extension,
    gif_netscape_extension_block,
    gif_consume_netscape_extension,
    gif_consume_comment,
    gif_delay,
    gif_wait_for_buffer_full
} gstate;

/* "Disposal" method indicates how the image should be handled in the
   framebuffer before the subsequent image is displayed. */
typedef enum 
{
    DISPOSE_NOT_SPECIFIED      = 0,
    DISPOSE_KEEP               = 1, /* Leave it in the framebuffer */
    DISPOSE_OVERWRITE_BGCOLOR  = 2, /* Overwrite with background color */
    DISPOSE_OVERWRITE_PREVIOUS = 4  /* Save-under */
} gdispose;

#define MAX_HOLD 768		/* for now must be big enough for a cmap */

#define	MAX_LZW_BITS	      12
#define MAX_BITS            4097 /* 2^MAX_LZW_BITS+1 */
#define MINIMUM_DELAY_TIME    10


/* A GIF decoder */

typedef struct
gif_struct {
	/* Parsing state machine */
	gstate state;               /* Curent decoder master state */
    uint8 hold[768];            /* Largest gather is a 256-entry RGB palette */
    unsigned long bytes_seen;
    int32 hold_size;            /* Capacity, in bytes, of accumulation buffer */
    uint8 *gather_head;         /* Next byte to read in accumulation buffer */
    int32 gather_request_size;  /* Number of bytes to accumulate */
	int32 gathered;             /* bytes accumulated so far*/
	gstate post_gather_state;   /* State after requested bytes accumulated */
    int32 requested_buffer_fullness; /* For netscape application extension */

	/* LZW decoder state machine */
    uint8 *stack;               /* Base of decoder stack */
	uint8 *stackp;              /* Current stack pointer */
	uint16 *prefix;
	uint8 *suffix;
	int datasize;
    int codesize;
    int codemask;
	int clear_code;             /* Codeword used to trigger dictionary reset */
    int avail;                  /* Index of next available slot in dictionary */
    int oldcode;
	uint8 firstchar;
	int count;                  /* Remaining # bytes in sub-block */
    int bits;                   /* Number of unread bits in "datum" */
	int32 datum;                /* 32-bit input buffer */

    /* Output state machine */
	int ipass;                  /* Interlace pass; Ranges 1-4 if interlaced. */
    uint rows_remaining;        /* Rows remaining to be output */
	uint irow;                  /* Current output row, starting at zero */
	uint8 *rgbrow;              /* Temporary storage for dithering/mapping */
	uint8 *rowbuf;              /* Single scanline temporary buffer */
	uint8 *rowend;              /* Pointer to end of rowbuf */
	uint8 *rowp;                /* Current output pointer */

    /* Image parameters */
    uint x_offset, y_offset;    /* With respect to "screen" origin */
	uint height, width;
    uint last_x_offset, last_y_offset; /* With respect to "screen" origin */
	uint last_height, last_width;
	int interlaced;             /* TRUE, if scanlines arrive interlaced order */
	int tpixel;                 /* Index of transparent pixel */
    int is_transparent;         /* TRUE, if tpixel is valid */
    int control_extension;      /* TRUE, if image control extension present */
    int is_local_colormap_defined;
    gdispose disposal_method;   /* Restore to background, leave in place, etc.*/
    gdispose last_disposal_method;
    IL_RGB *local_colormap;     /* Per-image colormap */
    int local_colormap_size;    /* Size of local colormap array. */
    int progressive_display;    /* If TRUE, do Haeberli interlace hack */
    uint32 delay_time;          /* Display time, in milliseconds,
                                   for this image in a multi-image GIF */

    /* Global (multi-image) state */
    int screen_bgcolor;         /* Logical screen background color */
	int version;                /* Either 89 for GIF89 or 87 for GIF87 */
    uint screen_width;          /* Logical screen width & height */
    uint screen_height;
    IL_RGB *global_colormap;    /* Default colormap if local not supplied  */
    int global_colormap_size;   /* Size of global colormap array. */
    int images_decoded;         /* Counts images for multi-part GIFs */
	il_container *ic;           /* Back pointer to requesting image_container */
    void *delay_timeout;        /* Used to delay after displaying picture */
    int destroy_pending;        /* Stream has ended */
} gif_struct;

/* Gather n characters from the input stream and then enter state s. */
#define GETN(n,s)                                                             \
do {gs->state=gif_gather; gs->gather_request_size = (n);                      \
    gs->post_gather_state = s;} while (0)

/* Get a 16-bit value stored in little-endian format */
#define GETINT16(p)   ((p)[1]<<8|(p)[0])

/* Get a 32-bit value stored in little-endian format */
#define GETINT32(p)   (((p)[3]<<24) | ((p)[2]<<16) | ((p)[1]<<8) | ((p)[0]))


/* Send the data to the display front-end. */
static void
output_row(gif_struct *gs)
{
    unsigned int x;
    IL_RGB *map = gs->is_local_colormap_defined ? gs->local_colormap : gs->global_colormap;
    int colors = gs->is_local_colormap_defined ? gs->local_colormap_size : gs->global_colormap_size;
    uint8 *rgb = gs->rgbrow;
    for (x = 0; x < gs->width; ++x) {
        unsigned int index = gs->rowbuf[x];
        if (index >= (unsigned int)colors) { gs->state = gif_error; return; }
        if (gs->is_transparent && index == (unsigned int)gs->tpixel) {
            IL_IRGB *bg = gs->ic->background_color;
            *rgb++ = bg ? bg->red : 255;
            *rgb++ = bg ? bg->green : 255;
            *rgb++ = bg ? bg->blue : 255;
        } else {
            *rgb++ = map[index].red;
            *rgb++ = map[index].green;
            *rgb++ = map[index].blue;
        }
    }
    gs->ic->imgdcb->ImgDCBHaveRow(0, gs->rgbrow, (int)gs->x_offset,
        (int)gs->width, (int)(gs->y_offset + gs->irow), 1, ilErase, gs->ipass);

	gs->rowp = gs->rowbuf;

	if(!gs->interlaced)
	{
		gs->irow++;
	}
	else
	{
        do{
		    switch(gs->ipass)
		    {
			    case 1:
				    gs->irow += 8;
				    if(gs->irow >= gs->height)
				    {
					    gs->ipass++;
					    gs->irow = 4;
				    }
				    break;

			    case 2:
				    gs->irow += 8;
				    if(gs->irow >= gs->height)
				    {
					    gs->ipass++;
					    gs->irow = 2;
				    }
				    break;

			    case 3:
				    gs->irow += 4;
				    if(gs->irow >= gs->height)
				    {
					    gs->ipass++;
					    gs->irow = 1;
				    }
				    break;

			    case 4:
				    gs->irow += 2;
				    if(gs->irow >= gs->height){
					    gs->ipass++;
                        gs->irow = 0;
                    }
				    break;

			    default:
				    PR_ASSERT(0);
		    }
        }while(gs->irow > gs->height - 1);
	}
}

/* Perform Lempel-Ziv-Welch decoding */
static int 
do_lzw(gif_struct *gs, const uint8 *q)
{
    int code;
    int incode;
    const uint8 *ch;

    /* Copy all the decoder state variables into locals so the compiler
     * won't worry about them being aliased.  The locals will be homed
     * back into the GIF decoder structure when we exit.
     */
    int avail       = gs->avail;
    int bits        = gs->bits;
    int codesize    = gs->codesize;
    int codemask    = gs->codemask;
    int count       = gs->count;
    int oldcode     = gs->oldcode;
    int clear_code  = gs->clear_code;
    uint8 firstchar = gs->firstchar;
    int32 datum     = gs->datum;
    uint16 *prefix  = gs->prefix;
    uint8 *stackp   = gs->stackp;
    uint8 *suffix   = gs->suffix;
    uint8 *stack    = gs->stack;
    uint8 *rowp     = gs->rowp;
    uint8 *rowend   = gs->rowend;
    uint rows_remaining = gs->rows_remaining;


#define OUTPUT_ROW(gs)    													  \
    {																		  \
        output_row(gs); if (gs->state == gif_error) return -1;														  \
        rows_remaining--;													  \
        rowp = gs->rowp;													  \
        if (!rows_remaining)												  \
            goto END;														  \
    }

    for (ch=q; count-- > 0; ch++) 
    {
        /* Feed the next byte into the decoder's 32-bit input buffer. */
		datum += ((int32) *ch) << bits;
		bits += 8;
        
        /* Check for underflow of decoder's 32-bit input buffer. */
		while (bits >= codesize) 
		{
            /* Get the leading variable-length symbol from the data stream */
			code = datum & codemask;
			datum >>= codesize;
			bits -= codesize;

            /* Reset the dictionary to its original state, if requested */
			if (code == clear_code) 
			{
				codesize = gs->datasize + 1;
				codemask = (1 << codesize) - 1;
				avail = clear_code + 2;
				oldcode = -1;
				continue;
			}

            /* Check for explicit end-of-stream code */
			if (code == (clear_code + 1))
                return rows_remaining ? -1 : 0;

			if (oldcode == -1) 
			{
                if (code >= clear_code) return -1;
				*rowp++ = suffix[code];
				if (rowp == rowend) {
					OUTPUT_ROW(gs);
        }
                
				firstchar = oldcode = code;
				continue;
			}

            /* Check for a code not defined in the dictionary yet. */
			if (code > avail || code >= 4096) 
			{
				ILTRACE(3,("il:gif: code too large %d %d", code, avail));
				return -1;
			}

			incode = code;
			if (code == avail) 
			{	   
				/* the first code is always < avail */
				*stackp++ = firstchar;
				code = oldcode;
			}


			while(code > clear_code)
			{		
				if(code >= avail || prefix[code] >= code || stackp >= stack + MAX_BITS - 1)
					return -1;

				*stackp++ = suffix[code];
				code = prefix[code];
				
			}

            /* Define a new codeword in the dictionary. */
			*stackp++ = firstchar = suffix[code];
			if (avail < 4096) {
                prefix[avail] = oldcode;
                suffix[avail] = firstchar;
                avail++;
            }

            /* If we've used up all the codewords of a given length
             * increase the length of codewords by one bit, but don't
             * exceed the specified maximum codeword size of 12 bits.
             */
			if (((avail & codemask) == 0) && (avail < 4096)) 
			{
				codesize++;
				codemask += avail;
			}
			oldcode = incode;
            
            /* Copy the decoded data out to the scanline buffer. */
			do {
				*rowp++ = *--stackp;
				if (rowp == rowend) {
					OUTPUT_ROW(gs);
                }
			} while (stackp > stack);
		}
    }

  END:

    /* Home the local copies of the GIF decoder state variables */
    gs->avail = avail;
    gs->bits = bits;
    gs->codesize = codesize;
    gs->codemask = codemask;
    gs->count = count;
    gs->oldcode = oldcode;
    gs->firstchar = firstchar;
    gs->datum = datum;
    gs->stackp = stackp;
    gs->rowp = rowp;
    gs->rows_remaining = rows_remaining;

    return 0;
}

/*
 * setup an ic for gif decoding
 */
int
il_gif_init(il_container *ic)
{
    gif_struct *gs;
    NI_ColorSpace *cs;
    if (!ic || !ic->src_header || !ic->src_header->color_space || !ic->imgdcb || ic->ds)
        return 0;
    gs = PR_NEWZAP(gif_struct);
    if (!gs) return 0;
    ic->ds = gs;
    gs->state = gif_init;
    gs->post_gather_state = gif_error;
    gs->ic = ic;
    cs = ic->src_header->color_space;
    cs->type = NI_TrueColor;
    cs->pixmap_depth = 24;
    cs->bit_alloc.rgb.red_bits = cs->bit_alloc.rgb.green_bits = cs->bit_alloc.rgb.blue_bits = 8;
    cs->bit_alloc.rgb.red_shift = 16;
    cs->bit_alloc.rgb.green_shift = 8;
    cs->bit_alloc.rgb.blue_shift = 0;
    return 1;
}

unsigned int il_gif_write_ready(il_container *ic) { return 1; }

/* Fill uncovered logical-screen area with the requested page colour. */
static void gif_clear_screen(gif_struct *gs)
{
    unsigned int x, y;
    IL_IRGB *bg = gs->ic->background_color;
    if (!gs->x_offset && !gs->y_offset && gs->width == gs->screen_width && gs->height == gs->screen_height)
        return;
    for (x = 0; x < gs->screen_width; ++x) {
        gs->rgbrow[3*x] = bg ? bg->red : 255;
        gs->rgbrow[3*x+1] = bg ? bg->green : 255;
        gs->rgbrow[3*x+2] = bg ? bg->blue : 255;
    }
    for (y = 0; y < gs->screen_height; ++y)
        gs->ic->imgdcb->ImgDCBHaveRow(0, gs->rgbrow, 0, gs->screen_width, y, 1, ilErase, 0);
}

/*
 * process data arriving from the stream for the gif decoder
 */
 
int
il_gif_write(il_container *ic, const uint8 *buf, int32 len)
{
    gif_struct *gs = ic ? (gif_struct *)ic->ds : 0;
    NI_PixmapHeader *src_header;
    const uint8 *q = 0, *p, *ep;
    if (!gs || len < 0 || (!buf && len)) return MK_IMAGE_LOSSAGE;
    if (gs->state == gif_done || !len) return 0;
    if ((unsigned long)len > M7_GIF_MAX_BYTES - gs->bytes_seen) return MK_IMAGE_LOSSAGE;
    gs->bytes_seen += (unsigned long)len;
    src_header = ic->src_header;
    p = buf; ep = buf + len;
	while (p <= ep)
	{
		ILTRACE(9,("il:gif: state %d len %d buf %u p %u q %u ep %u",
                   gs->state,len,buf,p,q,ep));
		switch(gs->state)
		{
        case gif_lzw:
            if (gs->rows_remaining && do_lzw(gs, q) < 0)
            {
                gs->state=gif_error;
                break;
            }			
            GETN(1,gif_sub_block);
            break;
		
        case gif_lzw_start:
        {
            int i;

            if (!(gs->is_local_colormap_defined ? gs->local_colormap : gs->global_colormap))
                return MK_IMAGE_LOSSAGE;
            ic->imgdcb->ImgDCBSetupColorspaceConverter();
            if (!ic->converter) return MK_IMAGE_LOSSAGE;
            gif_clear_screen(gs);

            /* Initialize LZW parser/decoder */
            gs->datasize = *q;
            if(gs->datasize < 2 || gs->datasize > 8)
            {
                gs->state=gif_error;
                break;
            }

            gs->clear_code = 1 << gs->datasize;
            gs->avail = gs->clear_code + 2;
            gs->oldcode = -1;
            gs->codesize = gs->datasize + 1;
            gs->codemask = (1 << gs->codesize) - 1;

            gs->datum = gs->bits = 0;

			if (!gs->prefix)		
                gs->prefix = (uint16 *)PR_Calloc(sizeof(uint16), MAX_BITS);
            if (!gs->suffix)
                gs->suffix = ( uint8 *)PR_Calloc(sizeof(uint8),  MAX_BITS);
            if (!gs->stack)
                gs->stack  = ( uint8 *)PR_Calloc(sizeof(uint8),  MAX_BITS);
					
            if( !gs->prefix || !gs->suffix || !gs->stack)
            {
                /* complete from abort will free prefix & suffix */
                ILTRACE(0,("il:gif: MEM stack"));
                gs->state=gif_oom;
                break;
            }

            if(gs->clear_code >= MAX_BITS)
            {
                gs->state=gif_error;
                break;
            }

            /* init the tables */
            for (i=0; i < gs->clear_code; i++) 
                gs->suffix[i] = i;

            gs->stackp = gs->stack;

            GETN(1,gif_sub_block);
        }
        break;

        /* We're positioned at the very start of the file. */
        case gif_init:
        {
            GETN(3,gif_type);
            break;
        }

        /* All GIF files begin with "GIF87a" or "GIF89a" */
        case gif_type:
        {
            if (strncmp((char*)q,"GIF",3))
            {
                ILTRACE(2,("il:gif: not a GIF file"));
                gs->state=gif_error;
                break;
            }
            GETN(3,gif_version);
        }
        break;

        case gif_version:
        {
            if(!strncmp((char*)q,"89a",3))
            {
                gs->version=89;
            }
            else
            {
                if(!strncmp((char*)q,"87a",3))
                {
                    gs->version=87;
                }
                else
                {
                    ILTRACE(2,("il:gif: unrecognized GIF version number"));
                    gs->state=gif_error;
                    break;
                }
            }
            ILTRACE(2,("il:gif: %d gif", gs->version));
            GETN(7,gif_global_header);
        }
        break;

        case gif_global_header:
        {
            /* This is the height and width of the "screen" or
             * frame into which images are rendered.  The
             * individual images can be smaller than the
             * screen size and located with an origin anywhere
             * within the screen.
             */
                    
            gs->screen_width = GETINT16(q);	
            gs->screen_height = GETINT16(q+2);

            gs->screen_bgcolor = q[5];

            gs->global_colormap_size = 2<<(q[4]&0x07);

            /* A -ve value for cmap->num_colors indicates that the colors may
               be non-unique.*/
            if (!gs->screen_width || !gs->screen_height ||
                gs->screen_width > M7_GIF_MAX_DIM || gs->screen_height > M7_GIF_MAX_DIM ||
                (unsigned long)gs->screen_width * gs->screen_height > M7_GIF_MAX_PIXELS)
                return MK_IMAGE_LOSSAGE;

            if(q[6])
            {
                /* should assert gif89 */
                if(q[6] != 49)
                {
#ifdef DEBUG
                    float aspect = (float)((q[6] + 15) / 64.0);
#endif
                    ILTRACE(2, ("il:gif: %f aspect ratio", aspect));
                }
            }

            if( q[4] & 0x80 ) /* global map */
            {
                GETN(gs->global_colormap_size*3, gif_global_colormap);
            }
            else
            {
                GETN(1, gif_image_start);
            }
        }
        break;

        case gif_global_colormap:
        {
            IL_RGB* map;
            int i;

            if(!(map = (IL_RGB*)PR_Calloc(gs->global_colormap_size,
                                          sizeof(IL_RGB))))
            {
                ILTRACE(0,("il:gif: MEM map"));
                gs->state=gif_oom;
                break;
            }
           

            gs->global_colormap = map;

#ifndef M12N                    /* Fix me. */
#ifdef XP_MAC
            im->hasUniqueColormap = 1;
#endif
#endif /* M12N */
            for (i=0; i < gs->global_colormap_size; i++, map++) 
            {
                map->red = *q++;
                map->green = *q++;
                map->blue = *q++;
            }

            GETN(1,gif_image_start);
        }
        break;

        case gif_image_start:
        {
            if(*q==';') /* terminator */
            {
                return MK_IMAGE_LOSSAGE; /* no complete frame */
            }

            if(*q=='!') /* extension */
            {
                GETN(2,gif_extension);
                break;
            }
                        
            if(*q!=',') /* invalid start character */
            {
                ILTRACE(2,("il:gif: bogus start character 0x%02x",
                           (int)*q));
                gs->state=gif_error;
                break;
            }
            else
            {
                /* If this is a multi-part GIF, flush the last image */
                if (gs->images_decoded) {
                    ic->multi++;    /* Avoid progressive display */
                }
            
                GETN(9, gif_image_header);
            }
        }
        break;

        case gif_extension:
        {
            int n = q[1];
            if (*q == 0xf9) {
                if (n != 4) return MK_IMAGE_LOSSAGE;
                GETN(4, gif_control_extension);
            } else if (n) {
                GETN(n, gif_skip_block);
            } else {
                GETN(1, gif_image_start);
            }
        }
        break;
        case gif_control_extension:
            gs->is_transparent = (*q & 1) != 0;
            gs->tpixel = q[3];
            GETN(1, gif_consume_block);
            break;
        case gif_consume_block:
            if (*q) { GETN(*q, gif_skip_block); }
            else { GETN(1, gif_image_start); }
            break;
        case gif_skip_block:
            GETN(1, gif_consume_block);
            break;

        case gif_image_header:
        {
            gs->x_offset = GETINT16(q);
            gs->y_offset = GETINT16(q + 2);
            gs->width = GETINT16(q + 4);
            gs->height = GETINT16(q + 6);
            if (!gs->width || !gs->height ||
                (unsigned long)gs->x_offset + gs->width > gs->screen_width ||
                (unsigned long)gs->y_offset + gs->height > gs->screen_height)
                return MK_IMAGE_LOSSAGE;
            gs->rgbrow = (uint8*)PR_MALLOC(3 * gs->screen_width);
            gs->rowbuf = (uint8*)PR_MALLOC(gs->screen_width);
            if (!gs->rgbrow || !gs->rowbuf) return MK_OUT_OF_MEMORY;
            src_header->width = gs->screen_width;
            src_header->height = gs->screen_height;
            if (ic->imgdcb->ImgDCBImageSize() != 0 || !ic->image || !ic->image->bits)
                return MK_IMAGE_LOSSAGE;
            gs->interlaced = (*(q+8) & 0x40) != 0;
            gs->ipass = gs->interlaced ? 1 : 0;
            gs->irow = 0;
            gs->rows_remaining = gs->height;
            gs->rowend = gs->rowbuf + gs->width;
            gs->rowp = gs->rowbuf;
            if (*(q+8) & 0x80) {
                gs->is_local_colormap_defined = TRUE;
                gs->local_colormap_size = 2 << (*(q+8) & 7);
                GETN(gs->local_colormap_size * 3, gif_image_colormap);
            } else {
                GETN(1, gif_lzw_start);
            }
        }
        break;

        case gif_image_colormap:
        {
            IL_RGB* map;
            int i;

            ILTRACE(2,("il:gif: local colormap"));
                    
            map = gs->local_colormap;
            if (!map) 
            {
                map = gs->local_colormap = (IL_RGB*)PR_Calloc(
                    gs->local_colormap_size, sizeof(IL_RGB));

                if(!map)
                {
                    ILTRACE(0,("il:gif: MEM map"));
                    gs->state=gif_oom;
                    break;
                }
            }

#ifndef M12N                    /* Fix me */
#ifdef XP_MAC
            im->hasUniqueColormap = 1;
#endif
#endif /* M12N */

            for (i=0; i < gs->local_colormap_size; i++, map++) 
            {
                map->red   = *q++;
                map->green = *q++;
                map->blue  = *q++;
            }

            GETN(1,gif_lzw_start);
        }
        break;

        case gif_sub_block:
            if ((gs->count = *q) != 0) {
                GETN(gs->count, gif_lzw);
            } else {
                if (gs->rows_remaining) return MK_IMAGE_LOSSAGE;
                gs->images_decoded = 1;
                gs->state = gif_done; /* first complete frame only */
                ic->loop_count = 0;
                ic->imgdcb->ImgDCBFlushImage();
            }
            break;
        case gif_done:
            return 0;
        case gif_gather:
        {
            int32 remaining = gs->gather_request_size - gs->gathered;
            int32 n;
            if (remaining <= 0 || gs->gather_request_size > (int32)sizeof(gs->hold))
                return MK_IMAGE_LOSSAGE;
            n = (ep - p < remaining) ? (int32)(ep - p) : remaining;
            if (n) memcpy(gs->hold + gs->gathered, p, n);
            gs->gathered += n;
            p += n;
            if (gs->gathered != gs->gather_request_size) return 0;
            q = gs->hold;
            gs->gathered = 0;
            gs->state = gs->post_gather_state;
        }
        break;

        case gif_oom: 
            ILTRACE(1,("il:gif: reached oom state"));
            return MK_OUT_OF_MEMORY;
            break;

        case gif_error: 
            ILTRACE(2,("il:gif: reached error state"));
            return MK_IMAGE_LOSSAGE;
            break;

        default: 
            ILTRACE(0,("il:gif: unknown state"));
            return MK_IMAGE_LOSSAGE;
		}
	}

	return 0;
}

void il_gif_abort(il_container *ic)
{
    gif_struct *gs = ic ? (gif_struct*)ic->ds : 0;
    if (!gs) return;
    ic->ds = 0;
    PR_FREEIF(gs->rowbuf);
    PR_FREEIF(gs->rgbrow);
    PR_FREEIF(gs->prefix);
    PR_FREEIF(gs->suffix);
    PR_FREEIF(gs->stack);
    PR_FREEIF(gs->global_colormap);
    PR_FREEIF(gs->local_colormap);
    PR_FREEIF(gs);
}

void il_gif_complete(il_container *ic)
{
    gif_struct *gs = ic ? (gif_struct*)ic->ds : 0;
    if (!gs || !gs->images_decoded || gs->state != gif_done) {
        if (ic) IL_StreamAbort(ic, MK_IMAGE_LOSSAGE);
        return;
    }
    il_gif_abort(ic);
    ic->imgdcb->ImgDCBHaveImageAll();
    ic->imgdcb->ImgDCBHaveImageFrame();
}
