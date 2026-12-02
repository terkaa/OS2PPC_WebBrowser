# Mozilla M7 for OS/2 PowerPC

Stage 144 source snapshot (December 2026).

An experimental native Presentation Manager port of Mozilla M7 (June 1999) for OS/2 PowerPC and Motorola PowerStack. Uses original Mozilla HTML, CSS, layout and ImageLib components with OS/2 platform adaptations. This is not a modern Firefox port.

## Status

- Stage 144 (`M7N144.EXE`) was reported working on the PowerStack, including GIF rendering. JPEG and PNG rendering were confirmed at earlier stages.
- Native PM window, address field, Go/Home/Reload, scrolling, proportional fonts, HTML tables and hyperlinks; HTTP and experimental TLS 1.2 HTTPS through XKTCPSTACK and NSS.
- JPEG, PNG and static GIF images. Animated GIFs show the first frame; PNG/GIF transparency is flattened against the background or white.
- JavaScript, SVG, Java applets, plugins and multimedia are intentionally absent or not implemented. Some modern HTML/CSS and image repainting/clipping issues remain unresolved.

## Requirements

- OS/2 PowerPC, little-endian 32-bit target; Motorola PowerStack was used for development.
- MetaWare High C/C++ HCOPPC R2.6h, NMAKE, LDPPC and compatible OS/2 PPC SDK/import libraries. These proprietary tools are not included.
- A working XKTCPSTACK instance and Ethernet driver. TCP49 and DEC114 were used during development; TCPSTACK RX queue overflow remains an open issue. XK50 is a separate candidate and is not required by this release. HTTPS requires the stack's NTP/time RPC support. These external components are not included in this browser source archive.
- Extract the archive into a single build directory, preserving relative paths. Use default NMAKE targets.

## Fresh build

Extract the entire archive with directory structure intact. From the source root, run:

```cmd
NMAKE /F FULL144.MAK > LOKI144 2>&1
```

This produces `M7N144.EXE`. The consolidated makefile contains all 567 object rules from the final response file and main object, preserving the original per-object compile commands. The clean-build makefile is statically checked, not tested with HCOPPC; the incremental Stage 144 build is user-confirmed working. No patch sequence is needed. The historical makefiles and source are retained for reference. On an existing Stage 143 build, `RES144.MAK` is the original incremental build.

## Running

Start the compatible TCP stack and Ethernet driver first. For an HTTP-only test:

```cmd
M7N144.EXE http://www.os2site.com/sw/
```

For HTTPS, configure the stack's trusted time source, a compatible legacy NSS DBM trust store and a fresh private seed. Example (adjust paths to local installation):

```cmd
SET M7_CERTDB=CERT140
SET M7_RNGFILE=SEED140.BIN
M7N144.EXE https://example.com/
```

The trust store is not bundled. Provision your own trusted NSS DBM database (not the modern SQL database format) and review its CA content. `ROOTS140.TXT` records the historical development trust snapshot; it is not a current trust recommendation.

On a trusted Windows host, `SEED140.PS1` generates a 4096-byte cryptographically random seed. Alternatively use Python on a trusted host:

```sh
python -c "import secrets; open('SEED140.BIN','wb').write(secrets.token_bytes(4096))"
```

Transfer privately (not via plaintext FTP). Never publish seeds or share them between machines. Stage 144 inherits the Stage 141B seed renewal implementation, which attempts to renew the seed using NSS at startup. Its first startup still needs a trusted seed; it cannot securely bootstrap from clock noise. Do not run simultaneous copies sharing a seed or launch older seed-consuming builds against the persistent seed. See `READ141B.TXT` for crash recovery and failure behavior.

Keep normal mode for HTTPS. On the PowerStack, verbose diagnostics can slow the TLS handshake enough to cause failure.

## Image tests

Serve `GIFTST/INDEX.HTM` or `PNGTST/INDEX.HTM` over local HTTP to test the supported formats. See `READ142.TXT`, `READ143.TXT`, `READ144.TXT` and `MAP144.TXT` for the development notes and object source map.

## Security limitations

This is historical software intended for retrocomputing and controlled testing. NSS 3.15.2 and the historical JPEG, PNG, GIF and zlib code are obsolete, and the original browser engine has not received modern security fixes. Certificate/hostname checks and TLS 1.2 are implemented, but do not make this browser suitable for sensitive information, authentication, financial transactions or general secure browsing. Modern sites may fail because of protocol, cipher, CA, HTML or JavaScript requirements. Native entropy collection has not been validated. Do not disable certificate checks to make a site work.

## Source and credits

Based on original Netscape/Mozilla M7 and adapted with reference to early Warpzilla / IBM Web Browser OS/2 implementations. Includes original NSS 3.15.2 components and NSPR port/reference code, M7 ImageLib and GIF/JPEG/PNG decoders, and zlib 1.2.5. See `JPG142/README`, `PNG143/PNGREADM.TXT`, `PNG143/ZLIB.H` and the decoder source headers for image library terms and attribution. Platform adaptations implement native OS/2 PM and the XKTCPSTACK interface. See source headers, `LICENSE`, `LEGAL`, `NSSLIC.TXT`, `NSPRLIC.TXT`, `NSSCOPY.TXT`, `LICNOTE.TXT`, source maps and historical `READ*.TXT` files for attributions and terms.

This is a consolidated source snapshot, not an official Mozilla or IBM release. Before public distribution, review third-party notices and confirm the redistribution terms for locally developed and IBM-derived files. No blanket relicensing of third-party code is intended.

## Publication and licensing review

This candidate adds the historical MPL 1.1 and NPL 1.1 texts, upstream notices and a source inventory. See `LICNOTE.TXT`, `NOTICE.TXT`, `MOD144.TXT`, `LICSCAN.TSV` and `LICOPEN.TXT`. The source and build inputs are unchanged. Public redistribution remains subject to confirming contributor rights and resolving the outstanding source-level notice and provenance checks. Do not select a blanket repository licence.
