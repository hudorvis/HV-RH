"""Check the P2P-style layout, version identity, shared copies and unpaired build."""
from pathlib import Path
import re,datetime
root=Path(__file__).resolve().parents[1]
v=(root/'VERSION.txt').read_text().strip()
assert re.fullmatch(r'\d{2}\.\d{2}\.\d{2}\.\d{2,}',v)
datetime.datetime.strptime(v[:8],'%y.%m.%d')
assert int(v.split('.')[-1])>0
shared=root/'tools/firmware_shared'
assert f'"HV RH v{v}"' in (shared/'Protocol.h').read_text()
assert '#define HVRH_UPDATE_KEY ""' in (shared/'Provisioning.h').read_text()
for label in ('CTRL_EDGEBOX','RH_EDGEBOX','CTRL_TS'):
 folder=root/f'HV_RH_{label}_v{v}'
 assert (folder/(folder.name+'.ino')).is_file(),folder
 expected={'Protocol.h','BoardConfig.h','FrameParser.h','HmiLink.h','HmiLink.cpp'} if label=='CTRL_TS' else {p.name for p in shared.iterdir() if p.is_file()}
 for name in expected:assert (folder/name).read_bytes()==(shared/name).read_bytes(),f'Shared source drift: {folder.name}/{name}'
assert (root/f'SRVR_GitHub_v{v}/CMakeLists.txt').is_file()
w=(root/'.github/workflows/complete-build.yml').read_text()
assert f'run-name: HV RH v{v}' in w
assert len(list((root/'.github/workflows').glob('*.yml')))==1
for obsolete in ('firmware','libraries','scripts','server','design','docs','tests'):
 assert not (root/obsolete).exists(),f'Obsolete root: {obsolete}'
print('PASS release version, P2P-style layout, canonical shared copies, OTA lock and workflow')
