#!/usr/bin/env python3
"""Local console; JSONL ingestion is deliberately bound to loopback by default."""
import collections, http.server, json, os, pathlib, socketserver, subprocess, threading, time
ROOT = pathlib.Path(__file__).resolve().parent
AGENT = ROOT.parent / 'target' / 'isochron-agent'
lock = threading.RLock()
state = {'scenario': 0, 'overload': False, 'events': collections.deque(maxlen=350), 'last': 0, 'generation': 0}
proc = None
EXTERNAL = os.environ.get('ISOCHRON_EXTERNAL') == '1'

def ingest(line):
    try:
        e = json.loads(line)
        required = ('task','period_ms','deadline_ms','exec_ms','slack_ms','jitter_ms','priority','misses','seq','monotonic_ms','source')
        if not isinstance(e, dict) or any(k not in e for k in required): return
        if e['source'] not in ('qnx','host-shim'): return
        for k in ('period_ms','deadline_ms','exec_ms','slack_ms','jitter_ms','priority','misses','seq','monotonic_ms'):
            if isinstance(e[k], bool) or not isinstance(e[k], (int,float)) or not (-1e15 < e[k] < 1e15): return
        if not isinstance(e['task'], str) or len(e['task']) > 100: return
        for k in ('ipc_ms', 'pulse_ms'):
            if e.get(k) is not None and (isinstance(e[k], bool) or not isinstance(e[k], (int,float)) or not 0 <= e[k] < 1e9): return
        with lock:
            state['events'].append(e); state['last'] = time.time()
    except (ValueError, TypeError): pass

def start_agent():
    global proc
    with lock:
        state['generation'] += 1; gen = state['generation']
        if proc: proc.terminate(); proc.wait(timeout=3)
        state['events'].clear(); state['last'] = 0
        args = [str(AGENT),'--scenario',str(state['scenario'])]
        if state['overload']: args.append('--overload')
        proc = subprocess.Popen(args, stdout=subprocess.PIPE, text=True, bufsize=1)
        p = proc
    def read():
        for line in p.stdout:
            with lock:
                if gen != state['generation']: break
                ingest(line)
    threading.Thread(target=read, daemon=True).start()

class TCP(socketserver.StreamRequestHandler):
    def handle(self):
        for raw in self.rfile:
            if len(raw) > 8192: break
            ingest(raw)
class ThreadTCP(socketserver.ThreadingTCPServer): allow_reuse_address = True
class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self,*a,**k): super().__init__(*a,directory=str(ROOT),**k)
    def do_GET(self):
        if self.path == '/api/state':
            with lock:
                data = json.dumps({'scenario':state['scenario'],'overload':state['overload'],'events':list(state['events']),'age':time.time()-state['last'] if state['last'] else None,'external':EXTERNAL}).encode()
            self.send_response(200); self.send_header('Content-Type','application/json'); self.send_header('Cache-Control','no-store'); self.send_header('Content-Length',str(len(data))); self.end_headers(); self.wfile.write(data)
        else: super().do_GET()
    def do_POST(self):
        if self.path != '/api/control': self.send_error(404); return
        if EXTERNAL: self.send_error(409, 'External agent controls its own workload'); return
        try:
            size=int(self.headers.get('Content-Length','0'))
            if size > 1024: raise ValueError()
            d=json.loads(self.rfile.read(size))
            if type(d.get('scenario')) is not int or d['scenario'] not in (0,1,2) or type(d.get('overload')) is not bool: raise ValueError()
            with lock: state['scenario']=d['scenario']; state['overload']=d['overload']
            start_agent(); self.send_response(204); self.end_headers()
        except (ValueError,TypeError,KeyError): self.send_error(400)
if __name__ == '__main__':
    if not EXTERNAL: start_agent()
    tcp=ThreadTCP(('127.0.0.1',8766),TCP); threading.Thread(target=tcp.serve_forever,daemon=True).start()
    print('Isochron console: http://127.0.0.1:8765 (JSONL ingest: 127.0.0.1:8766)',flush=True)
    http.server.ThreadingHTTPServer(('127.0.0.1',8765),Handler).serve_forever()
