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


/*
 * This file should be included after xp_mcom.h
 *
 * All definitions for intermodule communications in the Netscape
 * client should be contained in this file
 */

#ifndef _CLIENT_H_
#define _CLIENT_H_

#define NEW_FE_CONTEXT_FUNCS

/* include header files needed for prototypes/etc */

#include "XP_MCOM.H"

#include "ntypes.h" /* typedefs for commonly used Netscape data structures */
#include "FE_PROTO.H" /* all the standard FE functions */
#include "PROTO.H" /* library functions */

/* global data structures */
#include "STRUCTS.H"
#include "MERRORS.H"

#ifndef XP_MAC /* don't include everything in the world */

/* --------------------------------------------------------------------- */
/* include other bits of the Netscape client library */
#include "LO_ELE.H"  /* Layout structures */
#include "net.h"
#include "GUI.H"
#include "SHIST.H"
#include "GLHIST.H"
#include "MIME.H"

#endif /* !XP_MAC */

#endif /* _CLIENT_H_ */

