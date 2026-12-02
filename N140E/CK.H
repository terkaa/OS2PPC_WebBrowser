/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef CK_H
#define CK_H

/*
 * ck.h
 *
 * This header file consolidates all header files needed by the source
 * files implementing the NSS Cryptoki Framework.  This makes managing
 * the source files a bit easier.
 */

/* Types */

#ifndef NSSBASET_H
#include "NSSBASET.H"
#endif /* NSSBASET_H */

#ifndef NSSCKT_H
#include "NSSCKT.H"
#endif /* NSSCKT_H */

#ifndef NSSCKFT_H
#include "NSSCKFT.H"
#endif /* NSSCKFT_H */

#ifndef NSSCKEPV_H
#include "NSSCKEPV.H"
#endif /* NSSCKEPV_H */

#ifndef NSSCKFWT_H
#include "NSSCKFWT.H"
#endif /* NSSCKFWT_H */

#ifndef NSSCKMDT_H
#include "NSSCKMDT.H"
#endif /* NSSCKMDT_H */

#ifndef CKT_H
#include "CKT.H"
#endif /* CKT_H */

#ifndef CKFWTM_H
#include "CKFWTM.H"
#endif /* CKFWTM_H */

/* Prototypes */

#ifndef NSSBASE_H
#include "NSSBASE.H"
#endif /* NSSBASE_H */

#ifndef NSSCKG_H
#include "NSSCKG.H"
#endif /* NSSCKG_H */

#ifndef NSSCKFW_H
#include "NSSCKFW.H"
#endif /* NSSCKFW_H */

#ifndef NSSCKFWC_H
#include "NSSCKFWC.H"
#endif /* NSSCKFWC_H */

#ifndef CKFW_H
#include "CKFW.H"
#endif /* CKFW_H */

#ifndef CKFWM_H
#include "CKFWM.H"
#endif /* CKFWM_H */

#ifndef CKMD_H
#include "CKMD.H"
#endif /* CKMD_H */

/* NSS-private */

/* nss_ZNEW and the like.  We might want to publish the memory APIs.. */

#ifndef BASE_H
#include "BASE.H"
#endif /* BASE_H */

#endif /* CK_H */
