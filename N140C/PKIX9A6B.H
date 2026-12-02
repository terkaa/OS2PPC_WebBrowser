/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
/*
 * pkix_pl_common.h
 *
 * Common central header file included by all PL source files
 *
 */

#ifndef _PKIX_PL_COMMON_H
#define _PKIX_PL_COMMON_H

/* PKIX HEADERS */
#include "PKIXA481.H"

/* NSS headers */
#include "NSS.H"
#include "SECPORT.H"
#include "SECASN1.H"
#include "SECERR.H"
#include "BASE64.H"
#include "CERT.H"
#include "CERTDB.H"
#include "GENNAME.H"
#include "XCONST.H"
#include "KEYHI.H"
#include "OCSP.H"
#include "OCSPT.H"
#include "PK11PUB.H"
#include "PKCS11.H"
#include "PKCS11T.H"
#include "prio.h"

/* NSPR headers */
#include "nspr.h"

/* private PKIX_PL_NSS system headers */
#include "PKIX511F.H"
#include "PKIX019C.H"
#include "PKIX0415.H"
#include "PKIXF031.H"
#include "PKIX10DC.H"
#include "PKIXB853.H"
#include "PKIXACE8.H"
#include "PKIX065A.H"
#include "PKIXD40C.H"
#include "PKIX06D9.H"
#include "PKIXB651.H"
#include "PKIX4BEE.H"
#include "PKIX63DA.H"
#include "PKIX06D9.H"
#include "PKIXF975.H"
#include "PKIXA530.H"
#include "PKIXC527.H"
#include "PKIX40FA.H"
#include "PKIXB15D.H"
#include "PKIX9D8A.H"
#include "PKIXA884.H"
#include "PKIXAC21.H"
#include "PKIX11DC.H"
#include "PKIX14DC.H"
#include "PKIX210B.H"
#include "PKIX7628.H"
#include "PKIXB314.H"
#include "PKIX6AC0.H"
#include "PKIXFD0B.H"
#include "PKIXF7B2.H"
#include "PKIXDFB6.H"
#include "PKIX25FB.H"
#include "PKIXFFE9.H"
#include "PKIX8F5D.H"

#define MAX_DIGITS_32 (PKIX_UInt32) 10

#define PKIX_PL_NSSCALL(type, func, args)  \
        PKIX_ ## type ## _DEBUG_ARG("( Calling %s).\n", #func); \
        (func args)

#define PKIX_PL_NSSCALLRV(type, lvalue, func, args)  \
        PKIX_ ## type ## _DEBUG_ARG("( Calling %s).\n", #func); \
        lvalue = (func args)

/* see source file for function documentation */

PKIX_Error *
pkix_LockObject(
        PKIX_PL_Object *object,
        void *plContext);

PKIX_Error *
pkix_UnlockObject(
        PKIX_PL_Object *object,
        void *plContext);

PKIX_Boolean
pkix_pl_UInt32_Overflows(char *string);

PKIX_Error *
pkix_pl_helperBytes2Ascii(
        PKIX_UInt32 *tokens,
        PKIX_UInt32 numTokens,
        char **pAscii,
        void *plContext);

PKIX_Error *
pkix_pl_ipAddrBytes2Ascii(
        SECItem *secItem,
        char **pAscii,
        void *plContext);

PKIX_Error *
pkix_pl_oidBytes2Ascii(
        SECItem *secItem,
        char **pAscii,
        void *plContext);

/* --String-Encoding-Conversion-Functions------------------------ */

PKIX_Error *
pkix_UTF16_to_EscASCII(
        const void *utf16String,
        PKIX_UInt32 utf16Length,
        PKIX_Boolean debug,
        char **pDest,
        PKIX_UInt32 *pLength,
        void *plContext);

PKIX_Error *
pkix_EscASCII_to_UTF16(
        const char *escAsciiString,
        PKIX_UInt32 escAsciiLen,
        PKIX_Boolean debug,
        void **pDest,
        PKIX_UInt32 *pLength,
        void *plContext);

PKIX_Error *
pkix_UTF16_to_UTF8(
        const void *utf16String,
        PKIX_UInt32 utf16Length,
        PKIX_Boolean null_Term,
        void **pDest,
        PKIX_UInt32 *pLength,
        void *plContext);

PKIX_Error *
pkix_UTF8_to_UTF16(
        const void *utf8Source,
        PKIX_UInt32 utf8Length,
        void **pDest,
        PKIX_UInt32 *pLength,
        void *plContext);

#endif /* _PKIX_PL_COMMON_H */
