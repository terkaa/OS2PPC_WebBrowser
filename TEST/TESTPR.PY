#!/usr/bin/env python3
import http.server, socketserver, subprocess, threading, tempfile, pathlib, sys
class H(http.server.BaseHTTPRequestHandler):
    protocol_version='HTTP/1.0'
    def log_message(self,*args): pass
    def do_GET(self):
        payload=(b'BEGIN\r\n'+bytes(range(256))*24+b'\r\nEND')
        self.send_response(200)
        self.send_header('Content-Length',str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)
class T(socketserver.ThreadingMixIn,http.server.HTTPServer): daemon_threads=True;allow_reuse_address=True
exe = sys.argv[1] if len(sys.argv)>1 else './TEST/M7PRH'
with T(('127.0.0.1',0),H) as s:
    t=threading.Thread(target=s.serve_forever,daemon=True);t.start()
    with tempfile.TemporaryDirectory() as out:
        for n in (1,2,3):
            dest=pathlib.Path(out)/f'{n}.bin'
            subprocess.run([exe,'127.0.0.1',str(s.server_port),'/real-m7',str(dest),str(n)],check=True,timeout=40)
            b=dest.read_bytes()
            assert b.startswith(b'HTTP/1.0 200'),b[:80]
            assert b.endswith(b'\r\nEND'),b[-80:]
            assert len(b)>6000,len(b)
            print(f'HOST REAL NSPR mode {n}: PASS ({len(b)} bytes first)')
        # Hostname path exercises newly integrated PR_GetHostByName.
        dest=pathlib.Path(out)/'host.bin'
        subprocess.run([exe,'localhost',str(s.server_port),'/real-m7',str(dest),'1'],check=True,timeout=40)
        assert dest.read_bytes().startswith(b'HTTP/1.0 200')
        print('HOST REAL NSPR hostname HTTP: PASS')
    s.shutdown()
