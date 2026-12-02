#include <stdio.h>
#include <string.h>
#include "BLAPI.H"
#include "VECTORS.H"
static int failures;
static void check(const char *name, int ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}
static int hexmatch(const unsigned char *p, const char *hex, unsigned int n) {
    unsigned int i, x;
    for(i=0;i<n;i++) { if(sscanf(hex+2*i,"%2x",&x)!=1 || p[i]!=x) return 0; }
    return 1;
}
static void hm(HASH_HashType type, const char *name, const char *want, unsigned int len, unsigned int keylen) {
    unsigned char key[131], out[64]; unsigned int got=0;
    HMACContext *cx;
    const char *msg=keylen==20 ? "Hi There" : "Test Using Larger Than Block-Size Key - Hash Key First";
    memset(key,keylen==20 ? 0x0b : 0xaa,keylen);
    cx=HMAC_Create(HASH_GetRawHashObject(type),key,keylen,PR_FALSE);
    if(!cx) { check(name,0); return; }
    HMAC_Begin(cx); HMAC_Update(cx,(const unsigned char *)msg,strlen(msg));
    check(name,HMAC_Finish(cx,out,&got,sizeof out)==SECSuccess && got==len && hexmatch(out,want,len));
    HMAC_Destroy(cx,PR_TRUE);
}
int main(void) {
    unsigned char out[256], lead[257]; SECItem s={siBuffer,secret,sizeof secret}, t={siBuffer,seed,sizeof seed}, r={siBuffer,out,100}; RSAPublicKey k;
    hm(HASH_AlgSHA1,"HMAC SHA1","b617318655057264e28bc0b6fb378c8ef146be00",20,20);
    hm(HASH_AlgSHA256,"HMAC SHA256","b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7",32,20);
    hm(HASH_AlgSHA256,"HMAC SHA256 long key","60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54",32,131);
    check("TLS12 PRF SHA256",TLS_P_hash(HASH_AlgSHA256,&s,"test label",&t,&r,PR_FALSE)==SECSuccess && !memcmp(out,prf256,100));
    check("TLS12 PRF SHA384",TLS_P_hash(HASH_AlgSHA384,&s,"test label",&t,&r,PR_FALSE)==SECSuccess && !memcmp(out,prf384,100));
    check("TLS legacy PRF",TLS_PRF(&s,"test label",&t,&r,PR_FALSE)==SECSuccess && !memcmp(out,prflegacy,100));
    memset(&k,0,sizeof k); k.modulus.data=modulus; k.modulus.len=sizeof modulus; k.publicExponent.data=exponent; k.publicExponent.len=sizeof exponent;
    check("RSA2048 public operation",RSA_PublicKeyOp(&k,out,signature)==SECSuccess && !memcmp(out,rsawant,256));
    lead[0]=0; memcpy(lead+1,modulus,256); k.modulus.data=lead; k.modulus.len=257;
    check("RSA2048 leading zero",RSA_PublicKeyOp(&k,out,signature)==SECSuccess && !memcmp(out,rsawant,256));
    check("RSA reject input equal modulus",RSA_PublicKeyOp(&k,out,modulus)==SECFailure);
    printf("Failures: %d\n",failures); return failures ? 1 : 0;
}
