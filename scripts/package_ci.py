"""Create an unpaired public development bundle; never include private binaries."""
import hashlib, json, pathlib, re, zipfile, os
root=pathlib.Path(__file__).resolve().parents[1]
header=(root/'libraries/HVRH/src/Provisioning.h').read_text()
if not re.search(r'^#define HVRH_UPDATE_KEY ""$',header,re.M):
    raise SystemExit('Public packaging requires an empty OTA key')
version=re.search(r'VERSION\[\] = "([^\"]+)"', (root/'libraries/HVRH/src/Protocol.h').read_text())
if not version: raise SystemExit('Cannot read firmware version')
label=version.group(1).replace(' ','-')
commit=os.environ.get('GITHUB_SHA','local')
out=root/'release';out.mkdir(exist_ok=True)
files=[]
for name in ('firmware','libraries','server','scripts','tests','docs','design','dist','.github'):
    files.extend(p for p in (root/name).rglob('*') if p.is_file() and '__pycache__' not in p.parts and p.suffix not in ('.elf','.map','.pyc'))
files.extend([root/'README.md',root/'.gitignore'])
metadata=json.dumps({'version':version.group(1),'commit':commit,'ota_paired':False,'core':'3.3.8','ctrl_ts':'diagnostic only','motor_outputs':'inhibited'},indent=2)
with zipfile.ZipFile(out/(label+'-'+commit[:8]+'.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    sums=[]
    for p in sorted(files):
        relative=p.relative_to(root).as_posix();data=p.read_bytes();z.writestr(relative,data)
        sums.append(hashlib.sha256(data).hexdigest()+'  '+relative)
    z.writestr('BUILD.json',metadata)
    z.writestr('SHA256SUMS.txt','\n'.join(sums)+'\n')
print('Created public unpaired development package')
