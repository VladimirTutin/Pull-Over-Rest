import struct,math
from collections import defaultdict
import numpy as np
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation

def transforms(d,names):
    if b'\x83\x14\x50\xce' not in d or len(d)<92:
        return
    r = np.frombuffer(d,dtype='<u4',count=len(d)//4)
    # Entity transform has a zero word preceding xyz, scale XY
    # and scale Z are positive floats after the archetype flags.
    j = np.flatnonzero((r[13:-9]==0)&(r[17:-5]!=0)&
                      (r[21:-1]>=0x3a800000)&(r[21:-1]<=0x43000000)&
                      (r[22:]>=0x3a800000)&(r[22:]<=0x43000000)&
                      (r[:-22]==0)&(r[1:-21]==0))
    for k in j.tolist():
        i = 4*(k+14)
        x,y,z,h = struct.unpack_from('<3fI',d,i)
        if h not in names or not all(abs(v)<1e6 for v in (x,y,z)):
            continue
        q = struct.unpack_from('<4f',d,i-40)
        if not .995<sum(v*v for v in q)<1.005:
            continue
        scale = struct.unpack_from('<ff',d,i+28)
        yield h,([x,y,z],q,scale)

textures={0xa2594ec001c3da2a,0x848929acdcb471ab,0x165e4f9c913503c0}
def decode(s,g):
    def ptr(i):
        n=struct.unpack_from('<I',s,i)[0]
        if not 0x50000000<=n<0x50000000+len(s):raise ValueError('bad pointer')
        return n-0x50000000
    def gpu(i):
        n=struct.unpack_from('<I',s,i)[0]-0x60000000
        if not 0<=n<len(g):raise ValueError('bad GPU offset')
        return n
    def u16(i):return struct.unpack_from('<H',s,i)[0]
    grp=ptr(16)
    mats=ptr(grp+16)
    sel=set()
    for j in range(u16(grp+24)):
        sh=ptr(mats+8*j)
        try: params=ptr(sh+16)
        except ValueError:continue
        for k in range(16):
            try:
                tex=ptr(params+8*k)
                h=struct.unpack_from('<Q',s,ptr(tex+48)+8)[0]
            except (ValueError,struct.error):continue
            if h in textures:
                sel.add(j)
                break
    lod=ptr(80)
    for m in range(u16(lod+8)):
        model=ptr(ptr(lod)+8*m)
        geoms=ptr(model+8)
        ids=ptr(model+32)
        for j in range(u16(model+16)):
            if u16(ids+j*2) not in sel:continue
            geom=ptr(geoms+8*j)
            vb=gpu(ptr(geom+8)+24)
            ib=gpu(ptr(ptr(geom+64))+24)
            count,n,remap=struct.unpack_from('<III',g,ib)
            count&=0x7fffffff
            if not 0<count<=n<=1000000:continue
            start=ib+12+count*16
            ids0=np.frombuffer(g,'<u4',n,start)
            idx=(ids0[:,None]>>np.array([0,7,14]))&127
            starts=np.ndarray((count,2),'<u2',g,ib+16,strides=(16,2)).astype(int)
            idx+=np.repeat(starts[:,0],np.diff(np.r_[starts[:,1],n]))[:,None]
            idx=np.frombuffer(g,'<u2',remap,start+n*4)[idx]
            if g[vb:vb+2]!=b'\x42\x40':continue
            p=np.frombuffer(g,'u1',(int(idx.max())+1)*8,vb+128).reshape(-1,8).astype(np.int32)
            q=p[:,[0,1,6]]+256*p[:,[2,4,7]]
            q[:,:2]+=65536*p[:,[3,5]]
            a=np.frombuffer(g,'<f4',3,vb+96)
            b=np.frombuffer(g,'<f4',3,vb+112)
            yield (a+q*b)[idx]

def components(tri):
    # Weld duplicate UV seams but keep point contacts separate.
    owner={}
    groups={}
    for i,(a,b,c) in enumerate(np.round(tri,3).tolist()):
        a,b,c=sorted((tuple(a),tuple(b),tuple(c)))
        if a==b or b==c:continue
        edges=((a,b),(b,c),(a,c))
        ids={owner[k] for k in edges if k in owner}
        if not ids:
            j=i
            groups[j]=set()
        else:
            j=max(ids,key=lambda k:len(groups[k]))
            for old in ids-{j}:
                other=groups.pop(old)
                groups[j].update(other)
                for k in other:owner[k]=j
        for k in edges:owner[k]=j
        groups[j].update(edges)
    for edges in groups.values():
        if len(edges)>=5:yield np.array(sorted({p for edge in edges for p in edge}))

def fit(v):
    xy=v[:,:2]
    c=xy.mean(0)
    a=np.linalg.svd(xy-c,full_matrices=False)[2][0]
    b=np.array([-a[1],a[0]])
    d=(xy-c)@a
    h=(xy-c)@b
    c+=a*(d.min()+d.max())*.5+b*(h.min()+h.max())*.5
    return c,a,np.ptp(d),np.ptp(h),v[:,2].mean()

def capture(name,arrays):
    local=[]
    for tri in arrays:
        for pts in components(tri):
            if len(pts)>150 or np.ptp(pts[:,2])>.75:continue
            c,a,l,w,z=fit(pts)
            if .07<=w<=.58 and (2.05<=l<=2.9 or 4.85<=l<=7.35):
                local.append([*c,z,*(a*l*.5),w])
    return local

def placed(lines,origins):
    for n,bars in sorted(lines.items()):
        if not bars:continue
        m=np.array(bars)
        for pos,q,(scale,height) in origins[n]:
            if not (.85<scale<1.15 and .85<height<1.15):continue
            rot=Rotation.from_quat(q).inv().as_matrix()
            if rot[2,2]<.99:continue
            centers=(m[:,:3]*[scale,scale,height])@rot.T+pos
            axes=m[:,3:5]@rot[:2,:2].T*scale
            for center,a,w in zip(centers,axes,m[:,5]):
                yield n,center,a,w

def pair(bars):
    points=np.array([b[1] for b in bars])
    axes=np.array([b[2] for b in bars])
    length=np.linalg.norm(axes,axis=1)*2
    unit=axes*2/length[:,None]
    tree=cKDTree(points)
    links=defaultdict(list)
    for i,j in tree.query_pairs(8.4,output_type='ndarray'):
        if abs(length[i]-length[j])>.78:continue
        dx,dy,dz=points[j]-points[i]
        if abs(dz)>.46:continue
        a=unit[i]
        if abs(a@unit[j])<.995:continue
        span=abs(dx*a[1]-dy*a[0])
        shear=abs(dx*a[0]+dy*a[1])
        curb=length[i]<3
        if curb:
            if not (6.1<span<8.3 and shear<.38 and abs(dz)<.35):continue
        elif not (2.55<span<3.96 and shear<4.2):continue
        links[i].append(j)
        links[j].append(i)
    for i,neigh in links.items():
        for j in neigh:
            if i>=j:continue
            # Require a third stripe at the next pitch on the same deck.
            if not any(np.linalg.norm(points[k]+points[b]-2*points[a])<.62
                       for a,b in ((i,j),(j,i)) for k in links[a] if k!=b):continue
            if length[i]<3 and any(abs((points[k,:2]-points[i,:2])@unit[i])<.4 and
                abs(points[k,2]-points[i,2])<.4 for k in tree.query_ball_point((points[i]+points[j])/2,2.8)):continue
            sign=1 if axes[i]@axes[j]>0 else -1
            yield bars[i][0],[*points[i],*axes[i],*points[j],*(axes[j]*sign)],length[i]<3

def ordered_pairs(lines,origins):
    # Keep previously validated geometry and IDs stable. Adding new bars
    # changes KD-tree ordering, including which overlapping candidate wins.
    base={n:[b for b in bars if 2*math.hypot(b[3],b[4])>=2.15]
          for n,bars in lines.items()}
    yield from pair(list(placed(base,origins)))
    for rec in pair(list(placed(lines,origins))):
        if rec[2]:yield rec

