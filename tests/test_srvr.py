import importlib.util,pathlib,tempfile,json,hashlib,threading,unittest
from http.server import BaseHTTPRequestHandler,HTTPServer
src=pathlib.Path(__file__).resolve().parents[1]/'server/hv_rh_srvr.py'
spec=importlib.util.spec_from_file_location('srvr',src);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class ServerTest(unittest.TestCase):
 def test_auto_update_and_integrity(self):
  with tempfile.TemporaryDirectory() as directory:
   root=pathlib.Path(directory);data=b'\xe9'+b'HVRH_ROLE=CTRL;BOARD=EDGEBOX-ESP100;'+bytes(300);(root/'ctrl.bin').write_bytes(data)
   manifest={'product':'HV RH','images':{'CTRL':{'file':'ctrl.bin','sha256':hashlib.sha256(data).hexdigest(),'version':'new','board':'EDGEBOX-ESP100'}}};(root/'firmware_set.json').write_text(json.dumps(manifest))
   calls=[];key='x'*32
   class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args):pass
    def do_GET(self):
     body=json.dumps({'product':'HV RH','role':'CTRL','board':'EDGEBOX-ESP100','version':'new' if calls else 'old','idle':True,'motion_locked':True,'ota_ready':True}).encode();self.send_response(200);self.end_headers();self.wfile.write(body)
    def do_POST(self):
     self.server.test.assertEqual(self.headers['X-HVRH-Key'],key);body=self.rfile.read(int(self.headers['Content-Length']));self.server.test.assertIn(data,body);calls.append(1);self.send_response(200);self.end_headers();self.wfile.write(b'Verified')
   server=HTTPServer(('127.0.0.1',0),Handler);server.test=self
   # Updater validates numeric IP input; port patched only for loopback integration testing.
   engine=m.Updater(root,key,lambda _:None);opener=engine.opener
   class Rewrite:
    def open(self,request,**kwargs):
     if isinstance(request,str):request=request.replace('http://127.0.0.1/',f'http://127.0.0.1:{server.server_port}/')
     else:request.full_url=request.full_url.replace('http://127.0.0.1/',f'http://127.0.0.1:{server.server_port}/')
     return opener.open(request,**kwargs)
   engine.opener=Rewrite();thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
   try:engine.poll('CTRL','127.0.0.1');engine.poll('CTRL','127.0.0.1');self.assertEqual(len(calls),1)
   finally:server.shutdown();server.server_close();thread.join()
   (root/'ctrl.bin').write_bytes(data+b'corrupt')
   with self.assertRaises(ValueError):m.Updater(root,key)
 def test_traversal(self):
  with tempfile.TemporaryDirectory() as directory:
   root=pathlib.Path(directory);(root/'firmware_set.json').write_text(json.dumps({'product':'HV RH','images':{'CTRL':{'file':'../outside.bin'}}}))
   with self.assertRaises(ValueError):m.Updater(root)
if __name__=='__main__':unittest.main()
