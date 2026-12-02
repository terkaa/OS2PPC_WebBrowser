/* Stage 140 compiler sweep; do not replace the existing Mozilla executable. */
trace off
address CMD
fail=0
say 'Building ABI140.MAK'
'NMAKE /F ABI140.MAK > ABI140.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: ABI140.LOG'
  fail=fail+1
end
else say 'OK: ABI140.LOG'
say 'Building N14UTIL.MAK'
'NMAKE /F N14UTIL.MAK > N14UTIL.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14UTIL.LOG'
  fail=fail+1
end
else say 'OK: N14UTIL.LOG'
say 'Building N14FREE.MAK'
'NMAKE /F N14FREE.MAK > N14FREE.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14FREE.LOG'
  fail=fail+1
end
else say 'OK: N14FREE.LOG'
say 'Building N14BASE.MAK'
'NMAKE /F N14BASE.MAK > N14BASE.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14BASE.LOG'
  fail=fail+1
end
else say 'OK: N14BASE.LOG'
say 'Building N14DEV.MAK'
'NMAKE /F N14DEV.MAK > N14DEV.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14DEV.LOG'
  fail=fail+1
end
else say 'OK: N14DEV.LOG'
say 'Building N14PKI.MAK'
'NMAKE /F N14PKI.MAK > N14PKI.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKI.LOG'
  fail=fail+1
end
else say 'OK: N14PKI.LOG'
say 'Building N14CERT.MAK'
'NMAKE /F N14CERT.MAK > N14CERT.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14CERT.LOG'
  fail=fail+1
end
else say 'OK: N14CERT.LOG'
say 'Building N14CERTH.MAK'
'NMAKE /F N14CERTH.MAK > N14CERTH.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14CERTH.LOG'
  fail=fail+1
end
else say 'OK: N14CERTH.LOG'
say 'Building N14PK11.MAK'
'NMAKE /F N14PK11.MAK > N14PK11.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PK11.LOG'
  fail=fail+1
end
else say 'OK: N14PK11.LOG'
say 'Building N14CRYPT.MAK'
'NMAKE /F N14CRYPT.MAK > N14CRYPT.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14CRYPT.LOG'
  fail=fail+1
end
else say 'OK: N14CRYPT.LOG'
say 'Building N14NSS.MAK'
'NMAKE /F N14NSS.MAK > N14NSS.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14NSS.LOG'
  fail=fail+1
end
else say 'OK: N14NSS.LOG'
say 'Building N14SSL.MAK'
'NMAKE /F N14SSL.MAK > N14SSL.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14SSL.LOG'
  fail=fail+1
end
else say 'OK: N14SSL.LOG'
say 'Building N14SOFT.MAK'
'NMAKE /F N14SOFT.MAK > N14SOFT.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14SOFT.LOG'
  fail=fail+1
end
else say 'OK: N14SOFT.LOG'
say 'Building N14LEGDB.MAK'
'NMAKE /F N14LEGDB.MAK > N14LEGDB.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14LEGDB.LOG'
  fail=fail+1
end
else say 'OK: N14LEGDB.LOG'
say 'Building N14DBM.MAK'
'NMAKE /F N14DBM.MAK > N14DBM.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14DBM.LOG'
  fail=fail+1
end
else say 'OK: N14DBM.LOG'
say 'Building N14SQL.MAK'
'NMAKE /F N14SQL.MAK > N14SQL.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14SQL.LOG'
  fail=fail+1
end
else say 'OK: N14SQL.LOG'
say 'Building N14CKFW.MAK'
'NMAKE /F N14CKFW.MAK > N14CKFW.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14CKFW.LOG'
  fail=fail+1
end
else say 'OK: N14CKFW.LOG'
say 'Building N14ROOTS.MAK'
'NMAKE /F N14ROOTS.MAK > N14ROOTS.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14ROOTS.LOG'
  fail=fail+1
end
else say 'OK: N14ROOTS.LOG'
say 'Building N14PKX02.MAK'
'NMAKE /F N14PKX02.MAK > N14PKX02.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX02.LOG'
  fail=fail+1
end
else say 'OK: N14PKX02.LOG'
say 'Building N14PKX03.MAK'
'NMAKE /F N14PKX03.MAK > N14PKX03.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX03.LOG'
  fail=fail+1
end
else say 'OK: N14PKX03.LOG'
say 'Building N14PKX04.MAK'
'NMAKE /F N14PKX04.MAK > N14PKX04.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX04.LOG'
  fail=fail+1
end
else say 'OK: N14PKX04.LOG'
say 'Building N14PKX06.MAK'
'NMAKE /F N14PKX06.MAK > N14PKX06.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX06.LOG'
  fail=fail+1
end
else say 'OK: N14PKX06.LOG'
say 'Building N14PKX07.MAK'
'NMAKE /F N14PKX07.MAK > N14PKX07.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX07.LOG'
  fail=fail+1
end
else say 'OK: N14PKX07.LOG'
say 'Building N14PKX08.MAK'
'NMAKE /F N14PKX08.MAK > N14PKX08.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX08.LOG'
  fail=fail+1
end
else say 'OK: N14PKX08.LOG'
say 'Building N14PKX09.MAK'
'NMAKE /F N14PKX09.MAK > N14PKX09.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX09.LOG'
  fail=fail+1
end
else say 'OK: N14PKX09.LOG'
say 'Building N14PKX10.MAK'
'NMAKE /F N14PKX10.MAK > N14PKX10.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX10.LOG'
  fail=fail+1
end
else say 'OK: N14PKX10.LOG'
say 'Building N14PKX12.MAK'
'NMAKE /F N14PKX12.MAK > N14PKX12.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX12.LOG'
  fail=fail+1
end
else say 'OK: N14PKX12.LOG'
say 'Building N14PKX13.MAK'
'NMAKE /F N14PKX13.MAK > N14PKX13.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX13.LOG'
  fail=fail+1
end
else say 'OK: N14PKX13.LOG'
say 'Building N14PKX14.MAK'
'NMAKE /F N14PKX14.MAK > N14PKX14.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14PKX14.LOG'
  fail=fail+1
end
else say 'OK: N14PKX14.LOG'
say 'Building N14LOAD.MAK'
'NMAKE /F N14LOAD.MAK > N14LOAD.LOG 2>&1'
if rc <> 0 then do
  say 'FAILED: N14LOAD.LOG'
  fail=fail+1
end
else say 'OK: N14LOAD.LOG'
say 'Failed modules:' fail
exit fail
