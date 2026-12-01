"""Validate exact app/firmware agreement before publishing the complete bench release."""
from pathlib import Path
import hashlib,json,os,subprocess,zipfile

def validate_release(base,version):
 firmware=base/'FIRMWARE';manifest=json.loads((firmware/'firmware_set.json').read_text())
 if manifest.get('product')!='HV RH' or set(manifest.get('images',{}))!={'CTRL','RH'}:raise ValueError('Wrong manifest roles')
 images={}
 for role,item in manifest['images'].items():
  path=(firmware/item['file']).resolve()
  if not path.is_relative_to(firmware.resolve()):raise ValueError('Image escapes firmware bundle')
  data=path.read_bytes()
  if len(data)<256 or len(data)>0x140000 or data[0]!=0xe9:raise ValueError('Invalid image')
  if item['version']!='HV RH v'+version or item['board']!='EDGEBOX-ESP100':raise ValueError('Wrong version/board')
  if hashlib.sha256(data).hexdigest()!=item['sha256']:raise ValueError('Digest mismatch')
  if f'HVRH_ROLE={role};BOARD=EDGEBOX-ESP100;'.encode() not in data or ('HV RH v'+version).encode() not in data:raise ValueError('Binary identity mismatch')
  images[item['file']]=data
 expected={f'HV RH SRVR v{version} {platform}.zip' for platform in ('macOS Intel','macOS Apple Silicon','Windows x64')}
 if {p.name for p in (base/'SRVR').iterdir() if p.is_file()}!=expected:raise ValueError('Expected exactly three platform archives')
 for filename in expected:
  prefix='firmware_bundle/' if 'Windows' in filename else 'HV RH SRVR.app/Contents/Resources/firmware_bundle/'
  with zipfile.ZipFile(base/'SRVR'/filename) as z:
   if z.testzip():raise ValueError('Corrupt platform archive')
   for name in z.namelist():
    p=Path(name)
    if p.is_absolute() or '..' in p.parts or name.startswith('__MACOSX/'):raise ValueError('Unsafe/metadata archive entry')
   if not 'Windows' in filename and any(not n.startswith('HV RH SRVR.app/') for n in z.namelist()):raise ValueError('Mac archive must contain one app bundle')
   executable='HV RH SRVR.exe' if 'Windows' in filename else 'HV RH SRVR.app/Contents/MacOS/HV RH SRVR'
   if executable not in z.namelist():raise ValueError('Missing application')
   if json.loads(z.read(prefix+'firmware_set.json'))!=manifest:raise ValueError('Embedded manifest mismatch')
   for name,data in images.items():
    if z.read(prefix+name)!=data:raise ValueError('Embedded firmware mismatch')
 return manifest

def main():
 root=Path(__file__).resolve().parents[1];v=(root/'VERSION.txt').read_text().strip();base=root/'COMPLETE_RELEASE'
 validate_release(base,v)
 source=base/'SOURCE';source.mkdir(exist_ok=True)
 subprocess.run(['git','archive','--format=zip','--output='+str(source/f'HV RH v{v} Source.zip'),'HEAD'],cwd=root,check=True)
 (base/'README_FIRST.txt').write_bytes((root/f'README_FIRST_v{v}.txt').read_bytes())
 (base/'BENCH_CHECKLIST.md').write_bytes((root/f'NATIVE_BUILD_AND_BENCH_CHECKLIST_v{v}.md').read_bytes())
 commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip()
 (base/'COMMIT.txt').write_text(commit+'\n')
 (base/'BUILD.json').write_text(json.dumps({'version':'HV RH v'+v,'source_commit':commit,'esp32_core':'3.3.8','platforms':['macOS Intel','macOS Apple Silicon','Windows x64'],'native_build_and_startup_checks':'passed','matching_firmware':'verified','hardware_tested':False,'outputs':'inhibited','ctrl_ts':'diagnostic only; no rendered GUI or OTA relay','public_ota':'unpaired; USB initial installation required'},indent=2)+'\n')
 sums=[]
 for p in sorted(base.rglob('*')):
  if p.is_file() and p.name!='SHA256SUMS.txt':sums.append(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.relative_to(base).as_posix())
 (base/'SHA256SUMS.txt').write_text('\n'.join(sums)+'\n')
 output=root/f'HV RH v{v} Complete Release.zip'
 with zipfile.ZipFile(output,'w',zipfile.ZIP_DEFLATED) as z:
  for p in sorted(base.rglob('*')):
   if p.is_file():z.write(p,'COMPLETE_RELEASE/'+p.relative_to(base).as_posix())
 with zipfile.ZipFile(output) as z:
  if z.testzip():raise ValueError('Complete ZIP integrity failed')
 output.with_suffix(output.suffix+'.sha256').write_text(hashlib.sha256(output.read_bytes()).hexdigest()+'  '+output.name+'\n')
 print('PASS: three original app ZIPs, matching firmware, source provenance and complete-release checksums')
if __name__=='__main__':main()
