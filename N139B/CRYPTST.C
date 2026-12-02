#include <stdio.h>
#include <string.h>
#include "BLAPI.H"
#include "PKCS11T.H"
static int fails;
static void check(const char *name, int ok) { printf("%s %s\n",ok?"PASS":"FAIL",name); if(!ok) fails++; }
static int match(const unsigned char *p, unsigned int n,const char *hex) { unsigned int i; const char *h="0123456789abcdef"; for(i=0;i<n;i++) if(h[p[i]>>4]!=hex[2*i] || h[p[i]&15]!=hex[2*i+1]) return 0; return hex[2*n]==0; }
static void unhex(unsigned char *p,const char *s) { unsigned int v; while(*s) { sscanf(s,"%2x",&v); *p++=(unsigned char)v; s+=2; } }
int main(void) {
 unsigned char out[128], back[128], key[32], plain[64], iv[16], msg[257];
 unsigned int n,m,i; AESContext *a; CK_AES_CTR_PARAMS ctr; CK_GCM_PARAMS gcm;
 for(i=0;i<sizeof(msg);i++) msg[i]=(unsigned char)i;
 check("SHA1 abc", SHA1_HashBuf(out,(const unsigned char *)"abc",3)==SECSuccess && match(out,20,"a9993e364706816aba3e25717850c26c9cd0d89d"));
 check("SHA1 empty", SHA1_HashBuf(out,msg,0)==SECSuccess && match(out,20,"da39a3ee5e6b4b0d3255bfef95601890afd80709"));
 check("SHA1 257 bytes", SHA1_HashBuf(out,msg,257)==SECSuccess && match(out,20,"89d6d7a79dfc4c2588e5ba3726d163faa67c4249"));
 check("SHA224 abc", SHA224_HashBuf(out,(const unsigned char *)"abc",3)==SECSuccess && match(out,28,"23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7"));
 check("SHA224 empty", SHA224_HashBuf(out,msg,0)==SECSuccess && match(out,28,"d14a028c2a3a2bc9476102bb288234c415a2b01f828ea62ac5b3e42f"));
 check("SHA224 257 bytes", SHA224_HashBuf(out,msg,257)==SECSuccess && match(out,28,"18e30b6ab754291770ae234bbd0832f0c5fcc29ec53f04451c11e7c3"));
 check("SHA256 abc", SHA256_HashBuf(out,(const unsigned char *)"abc",3)==SECSuccess && match(out,32,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
 check("SHA256 empty", SHA256_HashBuf(out,msg,0)==SECSuccess && match(out,32,"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
 check("SHA256 257 bytes", SHA256_HashBuf(out,msg,257)==SECSuccess && match(out,32,"54acfbfedc4d8da40f76f275e1a98f10af8ef1fb9fb39e5a67a00aabcbe6597c"));
 check("SHA384 abc", SHA384_HashBuf(out,(const unsigned char *)"abc",3)==SECSuccess && match(out,48,"cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7"));
 check("SHA384 empty", SHA384_HashBuf(out,msg,0)==SECSuccess && match(out,48,"38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da274edebfe76f65fbd51ad2f14898b95b"));
 check("SHA384 257 bytes", SHA384_HashBuf(out,msg,257)==SECSuccess && match(out,48,"601cf6212265e735247e224c5a4a323acfb6cf0fbf59b11bd4e7bcf3e5cba09489f9d0b1a5db70d3856864b22ecd180a"));
 check("SHA512 abc", SHA512_HashBuf(out,(const unsigned char *)"abc",3)==SECSuccess && match(out,64,"ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f"));
 check("SHA512 empty", SHA512_HashBuf(out,msg,0)==SECSuccess && match(out,64,"cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e"));
 check("SHA512 257 bytes", SHA512_HashBuf(out,msg,257)==SECSuccess && match(out,64,"b00ad21342988b64ec9a44cd800a8f022a3fbcc018b95b87d35d80134f7e47f6db8e69b2d79301121402b2cdb029e3e592a53128cb54a648e7dd240ac1162cb2"));
 unhex(key,"000102030405060708090a0b0c0d0e0f"); unhex(plain,"00112233445566778899aabbccddeeff");
 a=AES_CreateContext(key,0,NSS_AES,1,16,16); n=0;
 check("AES128 ECB encrypt",a && AES_Encrypt(a,out,&n,sizeof(out),plain,16)==SECSuccess && n==16 && match(out,n,"69c4e0d86a7b0430d8cdb78070b4c55a")); if(a) AES_DestroyContext(a,PR_TRUE);
 a=AES_CreateContext(key,0,NSS_AES,0,16,16); m=0;
 check("AES128 ECB decrypt",a && AES_Decrypt(a,back,&m,sizeof(back),out,16)==SECSuccess && m==16 && !memcmp(back,plain,16)); if(a) AES_DestroyContext(a,PR_TRUE);
 unhex(key,"2b7e151628aed2a6abf7158809cf4f3c"); unhex(plain,"6bc1bee22e409f96e93d7e117393172a");
 memset(&ctr,0,sizeof(ctr)); ctr.ulCounterBits=128; unhex(ctr.cb,"f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff");
 a=AES_CreateContext(key,(unsigned char *)&ctr,NSS_AES_CTR,1,16,16); n=0;
 check("AES128 CTR",a && AES_Encrypt(a,out,&n,sizeof(out),plain,16)==SECSuccess && n==16 && match(out,n,"874d6191b620e3261bef6864990db6ce")); if(a) AES_DestroyContext(a,PR_TRUE);
 memset(key,0,16); memset(iv,0,16); memset(plain,0,16); memset(&gcm,0,sizeof(gcm)); gcm.pIv=iv; gcm.ulIvLen=12; gcm.ulTagBits=128;
 a=AES_CreateContext(key,(unsigned char *)&gcm,NSS_AES_GCM,1,16,16); n=0;
 check("AES128 GCM encrypt and tag",a && AES_Encrypt(a,out,&n,sizeof(out),plain,16)==SECSuccess && n==32 && match(out,n,"0388dace60b6a392f328c2b971b2fe78ab6e47d42cec13bdf53a67b21257bddf")); if(a) AES_DestroyContext(a,PR_TRUE);
 a=AES_CreateContext(key,(unsigned char *)&gcm,NSS_AES_GCM,0,16,16); m=0;
 check("AES128 GCM decrypt",a && AES_Decrypt(a,back,&m,sizeof(back),out,32)==SECSuccess && m==16 && !memcmp(back,plain,16)); if(a) AES_DestroyContext(a,PR_TRUE);
 out[31]^=1; a=AES_CreateContext(key,(unsigned char *)&gcm,NSS_AES_GCM,0,16,16); m=0;
 check("AES128 GCM reject bad tag",a && AES_Decrypt(a,back,&m,sizeof(back),out,32)==SECFailure); if(a) AES_DestroyContext(a,PR_TRUE);
 printf("Failures: %d\n",fails); return fails?1:0; }
