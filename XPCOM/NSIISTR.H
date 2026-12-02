/* nsIInputStream generated-interface equivalent from Mozilla M7
 * xpcom/io/nsIInputStream.idl (UUID and method order retained). */
#ifndef M7_NSIISTR_H
#define M7_NSIISTR_H
#include "NSIBSTR.H"
#define NS_IINPUTSTREAM_IID {0x022396f0,0x93b5,0x11d1,{0x89,0x5b,0x00,0x60,0x08,0x91,0x1b,0x81}}
class nsIInputStream : public nsIBaseStream {
public:
 NS_IMETHOD GetLength(PRUint32 *aLength) = 0;
 NS_IMETHOD Read(char *aBuf,PRUint32 aCount,PRUint32 *aReadCount) = 0;
};
#endif
