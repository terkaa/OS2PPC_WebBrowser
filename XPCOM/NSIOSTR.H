/* nsIOutputStream generated-interface equivalent from Mozilla M7
 * xpcom/io/nsIOutputStream.idl (UUID and method order retained). */
#ifndef M7_NSIOSTR_H
#define M7_NSIOSTR_H
#include "NSIBSTR.H"
#define NS_IOUTPUTSTREAM_IID {0x7f13b870,0xe95f,0x11d1,{0xbe,0xae,0x00,0x80,0x5f,0x8a,0x66,0xdc}}
class nsIOutputStream : public nsIBaseStream {
public:
 NS_IMETHOD Write(const char *aBuf,PRUint32 aLen,PRUint32 *aWriteCount) = 0;
 NS_IMETHOD Flush(void) = 0;
};
#endif
