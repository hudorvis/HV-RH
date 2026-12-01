from pathlib import Path
import tempfile,json,hashlib,zipfile,unittest
from package_complete import validate_release
class PackageTests(unittest.TestCase):
 def fixture(self,base,corrupt=False):
  v='26.12.01.05';f=base/'FIRMWARE';f.mkdir();s=base/'SRVR';s.mkdir();images={};payloads={}
  for role in ('CTRL','RH'):
   data=b'\xe9'+f'HVRH_ROLE={role};BOARD=EDGEBOX-ESP100;HV RH v{v}'.encode()+bytes(300)
   name=role+'.bin';(f/name).write_bytes(data);payloads[name]=data
   images[role]={'file':name,'version':'HV RH v'+v,'board':'EDGEBOX-ESP100','sha256':hashlib.sha256(data).hexdigest()}
  manifest={'product':'HV RH','images':images};(f/'firmware_set.json').write_text(json.dumps(manifest))
  for platform in ('macOS Intel','macOS Apple Silicon','Windows x64'):
   prefix='firmware_bundle/' if platform=='Windows x64' else 'HV RH SRVR.app/Contents/Resources/firmware_bundle/'
   with zipfile.ZipFile(s/f'HV RH SRVR v{v} {platform}.zip','w') as z:
    z.writestr('HV RH SRVR.exe' if platform=='Windows x64' else 'HV RH SRVR.app/Contents/MacOS/HV RH SRVR',b'fixture, not executable')
    z.writestr(prefix+'firmware_set.json',json.dumps(manifest))
    for name,data in payloads.items():z.writestr(prefix+name,data+b'bad' if corrupt and platform=='Windows x64' else data)
  return v
 def test_matching_archives(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);v=self.fixture(p);self.assertEqual(set(validate_release(p,v)['images']),{'CTRL','RH'})
 def test_reject_changed_embedded_firmware(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);v=self.fixture(p,True)
   with self.assertRaises(ValueError):validate_release(p,v)
 def test_missing_platform(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);v=self.fixture(p);next((p/'SRVR').glob('*Intel*')).unlink()
   with self.assertRaises(ValueError):validate_release(p,v)
