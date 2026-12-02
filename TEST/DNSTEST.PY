#!/usr/bin/env python3
"""LEGACY M7NSPR14 client-side DNS test, obsolete in M7NSPR15.
Use DNSHOST.SH instead; the resolver now lives in TCPSTACK."""
import os, socket, struct, subprocess, threading
s=socket.socket(socket.AF_INET,socket.SOCK_STREAM)
s.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
s.bind(('127.0.0.1',0));s.listen(1)
s.settimeout(10)
port=s.getsockname()[1]
def recv_exact(c,n):
    out=b''
    while len(out)<n:
        v=c.recv(n-len(out))
        if not v:raise RuntimeError('eof')
        out+=v
    return out
errors=[]
def server():
    try:
        c,a=s.accept()
        with c:
            length=struct.unpack('!H',recv_exact(c,2))[0]
            q=recv_exact(c,length)
            assert q[4:6]==b'\x00\x01'
            assert b'\x02xk\x04test\x00' in q
            # Keep the first question and add two valid A answers.
            ans=(b'\xc0\x0c'+struct.pack('!HHIH',1,1,30,4)+bytes([10,10,20,30]) +
                 b'\xc0\x0c'+struct.pack('!HHIH',1,1,30,4)+bytes([10,10,20,31]))
            out=q[:2]+b'\x81\x80'+struct.pack('!HHHH',1,2,0,0)+q[12:]+ans
            c.sendall(struct.pack('!H',len(out))+out)
    except Exception as e: errors.append(str(e))
    finally: s.close()
t=threading.Thread(target=server,daemon=True);t.start()
e=os.environ.copy();e['XK_DNS_SERVER']=f'127.0.0.1:{port}'
p=subprocess.run(['./TEST/M7RTHH','xk.test'],env=e,capture_output=True,text=True,timeout=20)
t.join(10)
print(p.stdout)
if p.stderr:print(p.stderr)
assert not errors,errors
assert p.returncode==0,p.returncode
assert 'ip=10.10.20.30' in p.stdout
assert 'ip=10.10.20.31' in p.stdout
print('DNS TCP TEST PASS (two A records via XKSOCK-compatible connection)')
