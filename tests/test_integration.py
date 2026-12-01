import json, pathlib, subprocess, sys, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'host'))
import server
class Integration(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-pthread','-o',str(ROOT/'target/isochron-agent'),str(ROOT/'target/agent.c')],check=True)
    def run_agent(self,*args):
        p=subprocess.run([str(ROOT/'target/isochron-agent'),'--cycles','8',*args],capture_output=True,text=True,check=True,timeout=15)
        self.assertIn('host shim',p.stderr)
        return [json.loads(x) for x in p.stdout.splitlines()]
    def test_nominal(self):
        events=self.run_agent(); self.assertEqual(len(events),24)
        self.assertEqual(len({e['task'] for e in events}),3)
        self.assertTrue(all(e['source']=='host-shim' and e['ipc_ms'] is None and e['pulse_ms'] is None for e in events))
        self.assertTrue(all(abs(e['slack_ms']-(e['deadline_ms']-e['exec_ms']-e['jitter_ms']))<.02 for e in events))
    def test_overload_and_scenario(self):
        events=self.run_agent('--scenario','1','--overload')
        self.assertTrue(any(e['slack_ms']<0 and e['misses']>0 for e in events))
        self.assertIn('Motion control',{e['task'] for e in events})
    def test_ingest_rejects_bad_data(self):
        with server.lock: server.state['events'].clear()
        server.ingest('{bad'); server.ingest(json.dumps({'task':'x'}))
        self.assertEqual(len(server.state['events']),0)
        event=self.run_agent()[0]; event['pulse_ms']=-1
        server.ingest(json.dumps(event))
        self.assertEqual(len(server.state['events']),0)
if __name__=='__main__': unittest.main()
