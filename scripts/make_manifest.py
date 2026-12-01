import hashlib,json,pathlib
root=pathlib.Path(__file__).resolve().parents[1];images={}
for role in ('CTRL','RH'):
 p=root/'dist'/role/(role+'.ino.bin');data=p.read_bytes()
 assert f'HVRH_ROLE={role};BOARD=EDGEBOX-ESP100;'.encode() in data
 images[role]={'file':str(p.relative_to(root/'dist')),'sha256':hashlib.sha256(data).hexdigest(),'board':'EDGEBOX-ESP100','version':'HV RH v26.12.01.04'}
(root/'dist/firmware_set.json').write_text(json.dumps({'product':'HV RH','images':images},indent=2)+'\n')
