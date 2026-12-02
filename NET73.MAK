# Stage 73: original Mozilla network-service dependency probes.
# Stage 72 default build is verified by user; do not force absent M7 headers.
# NMAKE /F NET73.MAK net73          -- preserve Stage 72 default
# NMAKE /F NET73.MAK nth73          -- compile nsNetThread (needs original headers)
# NMAKE /F NET73.MAK svc73          -- compile nsNetlibService (needs original headers)
# NMAKE /F NET73.MAK net73src       -- attempt both source objects
net73: net72
!include NET72.MAK

nth73: NSNTH.OBJ
svc73: NSSVC.OBJ
net73src: nth73 svc73
