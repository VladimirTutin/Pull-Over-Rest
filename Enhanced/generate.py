"""Build the optional painted-space cache on the player's own machine."""
import argparse,gzip,hashlib,json,os,struct,tempfile,time,zlib
from pathlib import Path
from collections import defaultdict
from geometry import transforms,capture,decode,ordered_pairs,textures

def read(f,span):
    offset,size,expected=span
    f.seek(offset)
    data=zlib.decompress(f.read(size))
    if len(data)!=expected:raise ValueError("Unexpected map stream length")
    return data

def generate(game):
    with gzip.open(Path(__file__).with_name('offsets.json.gz'),'rt') as f:
        index=json.load(f)
    archive=game/'levels.rpf'
    with archive.open('rb') as f:
        f.seek(76151844864)
        if archive.stat().st_size!=index['size'] or hashlib.sha256(f.read(445010)).hexdigest()!=index['sha']:
            raise ValueError('Unsupported levels.rpf. Keep using standard mode.')
        models={int(k,16):v for k,v in index['models'].items()}
        origins=defaultdict(list)
        print('Reading model placements...',flush=True)
        for chunk in index['placements']:
            for h,t in transforms(read(f,chunk),models):
                origins[h].append(t)
        lines={}
        keys=[h.to_bytes(8,'little') for h in textures]
        for i,(h,spans) in enumerate(models.items()):
            if i%250==0:print('Reading painted geometry %d/%d'%(i,len(models)),flush=True)
            if h not in origins:continue
            sysdata=b''.join(read(f,s) for s in spans[:2])
            if not any(k in sysdata for k in keys):continue
            gpu=b''.join(read(f,s) for s in spans[2:])
            try:lines[h]=capture(h,decode(sysdata,gpu))
            except (ValueError,IndexError,KeyError,struct.error):continue
    print('Pairing stripes and filtering duplicates...',flush=True)
    cells=defaultdict(list)
    data=bytearray()
    for _,b,parallel in ordered_pairs(lines,origins):
        c=tuple((b[i]+b[i+5])/2 for i in range(3))
        x,y,z=key=tuple(int(v//2) for v in c)
        if any(sum((u-v)**2 for u,v in zip(c,p))<1.75**2 for p in cells[key]):continue
        for a in range(x-1,x+2):
            for j in range(y-1,y+2):
                for k in range(z-1,z+2):cells[a,j,k].append(c)
        data.extend(struct.pack('<10fI',*b,int(parallel)))
    return data

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('game',type=Path,help='Game folder containing levels.rpf')
    parser.add_argument('mods',type=Path,help='Folder containing PullOverRest.asi')
    args=parser.parse_args()
    if not (args.mods/'PullOverRest.asi').is_file():parser.error('Select the folder containing PullOverRest.asi')
    t=time.perf_counter()
    data=generate(args.game)
    count=len(data)//44
    if not 15000<=count<=40000:raise ValueError('Unexpected bay count. No cache written.')
    check=14695981039346656037
    for b in data:check=((check^b)*1099511628211)&0xffffffffffffffff
    dest=args.mods/'PullOverRestPaint.bin'
    with tempfile.NamedTemporaryFile(dir=args.mods,delete=False) as f:
        tmp=Path(f.name)
        f.write(struct.pack('<8sIIQ',b'CRPAINT1',0x6af783d4,count,check))
        f.write(data)
    try:os.replace(tmp,dest)
    finally:tmp.unlink(missing_ok=True)
    print('Saved %d painted bays in %.1f seconds to %s. Reload Pull Over & Rest.'%(count,time.perf_counter()-t,dest))
if __name__=='__main__':main()
