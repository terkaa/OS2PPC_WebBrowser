#ifndef M7COMP_H
#define M7COMP_H
#include "prtypes.h"
#include "pratom.h"
#include "plhash.h"
PR_EXTERN(void *) PL_HashTableLookupConst(PLHashTable *ht, const void *key);
#ifndef PR_ATOMIC_INCREMENT
#define PR_ATOMIC_INCREMENT(p) PR_AtomicIncrement(p)
#define PR_ATOMIC_DECREMENT(p) PR_AtomicDecrement(p)
#define PR_ATOMIC_SET(p,v) PR_AtomicSet(p,v)
#define PR_ATOMIC_ADD(p,v) PR_AtomicAdd(p,v)
#endif
#ifndef PR_ROTATE_LEFT32
#define PR_ROTATE_LEFT32(x,n) ((PRUint32)(((PRUint32)(x) << (n)) | ((PRUint32)(x) >> (32-(n)))))
#endif
#ifndef PR_STATIC_ASSERT
#define M7SA2(x,y) x##y
#define M7SA1(x,y) M7SA2(x,y)
#define PR_STATIC_ASSERT(e) typedef char M7SA1(m7_static_assert_,__LINE__)[(e)?1:-1]
#endif
#endif
