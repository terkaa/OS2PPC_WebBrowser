# Stage 72: OS/2 PPC monitored PLEvent dispatcher and netlib worker adaptation.
# Run NMAKE /F NET72.MAK from project root.
# Build net72 before attempting full M7 networking.
net72: net71 PLEVENT.OBJ
!include NET71.MAK

# These source-level targets require further original Mozilla M7 headers and
# netlib dependencies; see BUILD72.TXT before invoking them.
net72src: NSNTH.OBJ NSSVC.OBJ
NSNTH.OBJ: NET\NSNTH.CPP NET\NSNTHRD.H NET72.MAK
	$(CC) $(NCF) -DNETLIB_THREAD -c -o NSNTH.OBJ NET\NSNTH.CPP
NSSVC.OBJ: NET\NSSVC.CPP NET\NSSVC.H NET72.MAK
	$(CC) $(NCF) -DNETLIB_THREAD -c -o NSSVC.OBJ NET\NSSVC.CPP
