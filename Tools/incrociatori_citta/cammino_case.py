# cammino_case.py <cartella dati> <R|O|V> <cartella Saved con Casa_*.bin> [cerca]
# Una persona (2x2, alta 4, sale un gradino, cade di tre) parte da fuori, con le case messe come le mette il gioco (StampShips): dove arriva? In quante case entra?
# Casa_<stile>_<tipo>.bin li scrive il gioco con -EyeNave=... -EyeNaveCase. Con "cerca" prova piccoli spostamenti per le case dove non si entra.
import sys,struct,zlib,math,numpy as np,time
S,F,CB=sys.argv[1:4]; cerca=len(sys.argv)>4; t0=time.time()
def dati(n): d=open(S+'/'+n,'rb').read(); return zlib.decompress(d[8:])
b=dati('NaveB_%s.eye'%F); X0,Y0,Z0,NX,NY,NZ,_=struct.unpack('<7i',b[:28]); buf=memoryview(b); at=28; ZT=230
G=np.zeros((NX,NY,ZT+6),np.bool_); G[:,:,:2]=True       # z del gioco + 2: 0-1 = terra
for i in range(NX*NY):
    n=buf[at]; at+=1
    for _ in range(n):
        z=buf[at]+256*buf[at+1]+Z0; l=buf[at+2]; at+=4; a=max(0,z); e=min(ZT,z+l)
        if e>a: G[i%NX,i//NX,a+2:e+2]=True
c=dati('Nave_%s.eye'%F); at=0; b=c
def g(f):
    global at
    r=struct.unpack_from('<'+f,b,at); at+=struct.calcsize('<'+f); return r if len(r)>1 else r[0]
for _ in range(g('i')): n=g('i'); at+=n
nodes=[g('hBhh') for _ in range(g('i'))]; tr=[]
for _ in range(g('i')): n=g('i'); tr.append([(g('H')/65535,g('3f'),np.array(g('4h'))/32767,g('3f')) for _ in range(n)])
[g('hhBf3f4f3f') for _ in range(g('i'))]
def qr(q,v): u=np.array(q[:3]); w=q[3]; v=np.array(v,float); return v+2*np.cross(u,np.cross(u,v)+w*v)
def su(i,v):
    v=np.array(v,float)
    while i>=0: p,al,m,f=nodes[i]; k=tr[m][-1]; v=qr(k[2],v*np.array(k[3]))+np.array(k[1]); i=p
    return v
CASE=[]
for _ in range(g('i')):
    r=g('hBb3f4ffi'); node,st,K=r[:3]; P_=np.array(r[3:6]); q=r[6:10]; s=r[10]; o=su(node,P_)/50; CASE.append((st,K,o,np.stack([su(node,P_+qr(q,np.eye(3)[k]*100*s))/50-o for k in range(3)],1)/2))      # colonne: gli assi della casa, un blocco l'uno
FORME={}
def forma(st,K):
    if (st,K) not in FORME: d=open(CB+'/Casa_%d_%d.bin'%(min(st,2),K),'rb').read(); N,H=struct.unpack('<2i',d[:8]); FORME[st,K]=np.pad(np.frombuffer(d[8:],np.uint8).reshape(H,N,N)>0,1)
    return FORME[st,K]
def timbra(st,K,o,A,lo,hi):
    """I blocchi della casa nel riquadro lo..hi (del gioco), come StampShips: pieno se lo sono almeno 4 degli 8 ottavi."""
    B=forma(st,K); N=B.shape[1]-2; H=B.shape[0]-2; I=np.linalg.inv(A); p=np.stack(np.meshgrid(*[np.arange(l,h)+.5 for l,h in zip(lo,hi)],indexing='ij'),-1).reshape(-1,3)-o; n=np.zeros(len(p),np.int8)
    for k in range(8): e=np.array([.25 if k&1 else -.25,.25 if k&2 else -.25,.25 if k&4 else -.25]); w=np.floor((p+e)@I.T+np.array([N/2,N/2,0])).astype(int)+1; w=np.stack([np.clip(w[:,0],0,N+1),np.clip(w[:,1],0,N+1),np.clip(w[:,2],0,H+1)],1); n+=B[w[:,2],w[:,1],w[:,0]]
    return (n>=4).reshape([h-l for l,h in zip(lo,hi)])
def riquadro(st,K,o,A):
    B=forma(st,K); R=(B.shape[1]-2)/2; H=B.shape[0]-2; q=np.array([o+A@np.array([x,y,z]) for x in (-R,R) for y in (-R,R) for z in (0,H)]); lo=np.maximum(np.floor(q.min(0)).astype(int),[X0,Y0,0]); return lo,np.minimum(np.ceil(q.max(0)).astype(int)+1,[X0+NX,Y0+NY,ZT])
def posa(G,h,o=None):
    st,K,o_,A=h; o=o_ if o is None else o; lo,hi=riquadro(st,K,o,A); G[lo[0]-X0:hi[0]-X0,lo[1]-Y0:hi[1]-Y0,lo[2]+2:hi[2]+2]|=timbra(st,K,o,A,lo,hi)
nave=G.copy() if cerca else None
for h in CASE: posa(G,h)
def liberi(G):
    fr=~G; b4=fr[:,:,:-3]&fr[:,:,1:-2]&fr[:,:,2:-1]&fr[:,:,3:]; b4=b4[:-1]&b4[1:]; b4=b4[:,:-1]&b4[:,1:]; s=G[:-1]|G[1:]; s=s[:,:-1]|s[:,1:]; z=b4.copy(); z[:,:,1:]&=s[:,:,:b4.shape[2]-1]; z[:,:,0]=False; z[:1]=z[:,:1]=False; z[-2:]=False; z[:,-2:]=False; return z
def corri(f,vis,q,A,W):
    k=0
    while k<len(q):
        i=q[k]; k+=1
        for d in (1,-1,W,-W):
            for dz in (A,0,-A,-2*A,-3*A):
                j=i+d+dz
                if 0<=j<len(f) and f[j]:
                    if not vis[j]: vis[j]=1; q.append(j)
                    break
Fz=liberi(G); W,H,D=Fz.shape; f=bytearray(Fz.transpose(2,1,0).tobytes()); A_=W*H; vis=bytearray(len(f)); ix=lambda x,y,z: z*A_+y*W+x
q=[i for i in [ix(x,y,2) for x in range(1,W-2) for y in (1,H-3)]+[ix(x,y,2) for y in range(1,H-2) for x in (1,W-3)] if f[i]]
for i in q: vis[i]=1
corri(f,vis,q,A_,W)
def vicino(x,y,z,visti):
    x,y,z=round(x)-X0-1,round(y)-Y0-1,round(z)+2
    for r in range(5):
        for dz in (0,1,-1,2,-2):
            for a in range(-r,r+1):
                for bb in range(-r,r+1):
                    X,Y,Z=x+a,y+bb,z+dz
                    if 0<=X<W and 0<=Y<H and 0<=Z<D and f[ix(X,Y,Z)] and (not visti or vis[ix(X,Y,Z)]): return ix(X,Y,Z)
    return -1
P=[]; n=1
while n<200:
    e=len(c)-n*17
    if e>=4 and struct.unpack_from('<i',c,e-4)[0]==n and all(c[e+j*17]<8 for j in range(n)): P=[struct.unpack_from('<B4f',c,e+j*17) for j in range(n)]; break
    n+=1
nomi=['plancia',"ascensore giu'",'ascensore su','caserma','officina','cuore','rinascita','porta']; giu=[p for p in P if p[0]==1]; su_=[p for p in P if p[0]==2]; fatto=set()
while True:
    nuovo=False
    for i,(a_,s_) in enumerate(zip(giu,su_)):
        if i in fatto: continue
        a=vicino(*[v/50 for v in a_[1:4]],True); s=vicino(*[v/50 for v in s_[1:4]],False)
        if a>=0 and s>=0: fatto.add(i); nuovo=True; vis[s]=1; corri(f,vis,[s],A_,W)
    if not nuovo: break
print(F,'ascensori: %d su %d'%(len(fatto),len(giu)),'; posti a piedi:',sum(vis),'in',round(time.time()-t0),'s'); male=[(nomi[k],round(x/50),round(y/50),round(z/50)) for k,x,y,z,_ in P if k!=5 and X0+3<x/50<X0+NX-3 and Y0+3<y/50<Y0+NY-3 and vicino(x/50,y/50,z/50,True)<0]; print('posti non raggiunti:',male or 'nessuno')
V=np.frombuffer(vis,np.uint8).reshape(D,H,W).transpose(2,1,0)>0
def dentro(V,G,h,o,org):
    st,K,_,A=h; s=np.linalg.norm(A[:,0]); r=int(round((26 if K<0 else 6)*s)); c_=np.floor(o[:2]).astype(int)-org; z=int(round(o[2]))+2; a0,b0=max(0,c_[0]-r),max(0,c_[1]-r); w=V[a0:c_[0]+r+1,b0:c_[1]+r+1,z-1:z+int(round(20*s))]
    if K>=0: return int(w.sum()),12
    t=np.flip(np.maximum.accumulate(np.flip(G,2),2),2)[a0:c_[0]+r+1,b0:c_[1]+r+1,z+3:z+4+int(round(20*s))]; return int((w&t[:w.shape[0],:w.shape[1],:w.shape[2]]).sum()),150
no=[]
for n,h in enumerate(CASE):
    d,v=dentro(V,G,h,h[2],np.array([X0,Y0]))
    if d<v: no.append(n)
print('case in cui si entra: %d su %d'%(len(CASE)-len(no),len(CASE)))
for n in no:
    st,K,o,A=CASE[n]; ang=math.degrees(math.atan2(A[1,0],A[0,0])); print('  no: n%d tipo %d a (%.1f %.1f %.1f) girata %.0f scala %.2f'%(n,K,*o,ang,np.linalg.norm(A[:,0])),end=' ')
    if not cerca: print(); continue
    lo,hi=riquadro(st,K,o,A); lo=np.maximum(lo-[6,6,0],[X0,Y0,0]); hi=np.minimum(hi+[6,6,0],[X0+NX,Y0+NY,ZT]); sl=(slice(lo[0]-X0,hi[0]-X0),slice(lo[1]-Y0,hi[1]-Y0)); base=nave[sl].copy()
    for m,h in enumerate(CASE):
        if m!=n and np.hypot(*(h[2]-o)[:2])<90:
            l2,h2=riquadro(*h); l2=np.maximum(l2,lo); h2=np.minimum(h2,[hi[0],hi[1],ZT])
            if (h2>l2).all(): base[l2[0]-lo[0]:h2[0]-lo[0],l2[1]-lo[1]:h2[1]-lo[1],l2[2]+2:h2[2]+2]|=timbra(*h,l2,h2)
    buone=[]
    for dz in (0,.25,.5,-.25,.75):
        for du in (0,.25,-.25,.5,-.5,.75,-.75,1,-1,1.5,2,-1.5,-2):
            for dv in (0,.25,-.25,.5,-.5):
                u=A[:,0]/np.linalg.norm(A[:,0]); v=A[:,1]/np.linalg.norm(A[:,1]); o2=o+u*du+v*dv+np.array([0,0,dz]); g2=base.copy(); l2,h2=riquadro(st,K,o2,A); h2=np.minimum(h2,[hi[0],hi[1],ZT]); l2=np.maximum(l2,lo); g2[l2[0]-lo[0]:h2[0]-lo[0],l2[1]-lo[1]:h2[1]-lo[1],l2[2]+2:h2[2]+2]|=timbra(st,K,o2,A,l2,h2)
                z=liberi(g2); w,hh,d=z.shape; f2=bytearray(z.transpose(2,1,0).tobytes()); v2=bytearray(len(f2)); vv=V[sl][:w,:hh]&z; orlo=np.ones((w,hh),bool); orlo[5:-5,5:-5]=False; q2=[int(k*w*hh+j*w+i) for i,j,k in np.argwhere(vv&orlo[...,None])]
                for i in q2: v2[i]=1
                corri(f2,v2,q2,w*hh,w); d_,v_=dentro(np.frombuffer(v2,np.uint8).reshape(d,hh,w).transpose(2,1,0)>0,g2,CASE[n],o2,lo[:2])
                if d_>=v_: buone.append((abs(dz)+abs(du)+abs(dv),du,dv,dz,d_))
            if len(buone)>3: break
        if len(buone)>3: break
    print('spostamenti buoni (avanti, di lato, su, quanto):',sorted(buone)[:4] or 'NESSUNO')
if F=='V' and len(sys.argv)>5:      # le strade del nido: dove si interrompono
    v=np.load(sys.argv[5])['vie']
    for n in np.unique(v[:,3]):
        w=v[v[:,3]==n]; r=[]
        for x,y,z,_ in w:
            i,j,k=int(x)-X0,int(y)-Y0,int(round(z))+2; r.append('o' if V[max(0,i-3):i+3,max(0,j-3):j+3,max(1,k-2):k+3].any() else '-')
        r=''.join(r)
        if '-' in r: print('via',int(n),r,'da',w[0,:3].round(),'a',w[-1,:3].round()); m=r.index('-') if r[-1]!='-' else len(r)-1; [print('   ',w[q,:3].round(1),r[q]) for q in range(max(0,r.rfind('-')-2),min(len(r),r.rfind('-')+4))]
