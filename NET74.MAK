# Stage 74: original M7 header recovery; standalone source-object targets.
# Build only new targets by name.
!include NET73.MAK
nth74: NSNTH.OBJ
svc74: NSSVC.OBJ
net74src: nth74 svc74
