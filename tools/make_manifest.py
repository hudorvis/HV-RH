import hashlib,json,pathlib
root=pathlib.Path(__file__).resolve().parents[1];version=root.joinpath('VERSION.txt').read_text().strip();images={}
for role in ('CTRL','RH'):
 p=root/'dist'/role/f'HV_RH_{role}_EDGEBOX_v{version}.ino.bin';data=p.read_bytes()
 assert f'HVRH_ROLE={role};BOARD=EDGEBOX-ESP100;'.encode() in data
 assert ('HV RH v'+version).encode() in data
 images[role]={'file':p.relative_to(root/'dist').as_posix(),'sha256':hashlib.sha256(data).hexdigest(),'board':'EDGEBOX-ESP100','version':'HV RH v'+version}
(root/'dist/firmware_set.json').write_text(json.dumps({'product':'HV RH','images':images},indent=2)+'\n')
