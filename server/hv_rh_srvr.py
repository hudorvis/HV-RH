#!/usr/bin/env python3
"""HV RH SRVR: firmware-only updater. No motion commands or server dependency."""
import argparse, hashlib, ipaddress, json, os, pathlib, queue, threading, time
import urllib.request, urllib.error
VERSION = 'HV RH v26.12.01.01'
class Updater:
    def __init__(self, root, key='', notify=print, automatic=True):
        self.root=pathlib.Path(root).resolve(); self.key=key; self.notify=notify; self.automatic=automatic
        self.opener=urllib.request.build_opener(urllib.request.ProxyHandler({}));self.last={};self.retry={}
        self.manifest=json.loads((self.root/'firmware_set.json').read_text())
        if self.manifest.get('product')!='HV RH':raise ValueError('Wrong firmware package')
        self.images={}
        for role,item in self.manifest['images'].items():
            if role not in ('CTRL','RH'):raise ValueError('This revision supports direct CTRL/RH OTA only')
            path=(self.root/item['file']).resolve()
            if not path.is_relative_to(self.root):raise ValueError('Image outside package')
            data=path.read_bytes()
            if not 256<=len(data)<=0x140000 or data[0]!=0xe9:raise ValueError('Invalid ESP application image')
            if hashlib.sha256(data).hexdigest()!=item['sha256']:raise ValueError('Image checksum mismatch')
            if f'HVRH_ROLE={role};BOARD=EDGEBOX-ESP100;'.encode() not in data:raise ValueError('Image role/board mismatch')
            if item['board']!='EDGEBOX-ESP100':raise ValueError('Wrong board')
            self.images[role]=(item,data)
    def event(self,role,status):
        if self.last.get(role)!=status:self.notify(f'{role}: {status}');self.last[role]=status
    def info(self,host):
        ipaddress.ip_address(host)
        with self.opener.open(f'http://{host}/api/info',timeout=2) as response:
            raw=response.read(4097)
            if len(raw)>4096:raise ValueError('Oversized response')
            return json.loads(raw)
    def poll(self,role,host):
        try:
            info=self.info(host)
            if info.get('product')!='HV RH' or info.get('role')!=role:raise ValueError('Unexpected device identity')
            if info.get('board')!='EDGEBOX-ESP100':raise ValueError('Unexpected board')
            item,data=self.images[role]
            if info.get('version')==item['version']:self.event(role,f'Online — {item["version"]}');return
            if not self.automatic:self.event(role,'Online — update available');return
            if info.get('idle') is not True or info.get('motion_locked') is not True:self.event(role,'Update waiting — not safely inhibited');return
            if not info.get('ota_ready') or len(self.key)<24:self.event(role,'Update waiting — pairing key not provisioned');return
            if time.monotonic()<self.retry.get(role,0):return
            self.retry[role]=time.monotonic()+30
            self.event(role,'Uploading verified firmware')
            boundary='HVRH_'+hashlib.sha256(data).hexdigest()[:24]
            body=(f'--{boundary}\r\nContent-Disposition: form-data; name="firmware"; filename="{role}.bin"\r\nContent-Type: application/octet-stream\r\n\r\n'.encode()+data+f'\r\n--{boundary}--\r\n'.encode())
            request=urllib.request.Request(f'http://{host}/api/update',data=body,method='POST',headers={
                'Content-Type':f'multipart/form-data; boundary={boundary}','X-HVRH-Key':self.key,
                'X-HVRH-Role':role,'X-HVRH-SHA256':item['sha256'],'X-HVRH-Size':str(len(data))})
            with self.opener.open(request,timeout=30) as response:
                if response.status!=200:raise ValueError('Update rejected')
                response.read(2048)
            self.event(role,'Upload accepted — waiting for reboot/version verification')
        except (OSError,ValueError,KeyError,urllib.error.URLError) as exc:
            # Never log the secret or request headers.
            self.event(role,f'Offline or update failed ({type(exc).__name__})')
    def run(self,targets,stop,once=False):
        self.notify('HV RH SRVR — firmware updates only; closing this program does not stop normal node operation.')
        self.notify('CTRL-TS update relay is not implemented in this revision; no HMI image will be pushed.')
        while not stop.is_set():
            for role,host in targets.items():
                if stop.is_set():break
                self.poll(role,host)
            if once:break
            stop.wait(3)
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package',default=str(pathlib.Path(__file__).resolve().parents[1]/'dist'))
    parser.add_argument('--ctrl',default='172.20.1.101');parser.add_argument('--rh',default='172.20.1.102')
    parser.add_argument('--once',action='store_true');parser.add_argument('--no-auto',action='store_true');parser.add_argument('--gui',action='store_true')
    args=parser.parse_args();stop=threading.Event();messages=queue.Queue()
    keyfile=pathlib.Path(args.package).resolve().parent/'secrets/update_key.txt'
    pairing=os.environ.get('HV_RH_UPDATE_KEY') or (keyfile.read_text().strip() if keyfile.exists() else '')
    updater=Updater(args.package,pairing,messages.put if args.gui else print,not args.no_auto)
    targets={'CTRL':args.ctrl,'RH':args.rh}
    if not args.gui:
        try:updater.run(targets,stop,args.once)
        except KeyboardInterrupt:stop.set()
        return
    import tkinter as tk
    root=tk.Tk();root.title('HV RH SRVR');root.geometry('700x380');root.configure(bg='#0f1316')
    tk.Label(root,text='HV RH  |  SRVR',fg='#26d5ff',bg='#0f1316',font=('Arial',16)).pack(pady=15)
    tk.Label(root,text='Automatic firmware updates',fg='#aeb4b1',bg='#0f1316').pack()
    text=tk.Text(root,bg='#171c20',fg='#f0f2f1',wrap='word',font=('Arial',11));text.pack(fill='both',expand=True,padx=14,pady=14)
    def drain():
        while not messages.empty():text.insert('end',messages.get()+'\n');text.see('end')
        root.after(200,drain)
    def close():stop.set();root.destroy()
    root.protocol('WM_DELETE_WINDOW',close)
    threading.Thread(target=updater.run,args=(targets,stop),daemon=True).start();drain();root.mainloop()
if __name__=='__main__':main()
