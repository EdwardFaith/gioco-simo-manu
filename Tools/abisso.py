"""Finiture per i modelli vicini. Coordinate in cm rispetto ai pivot originali."""
from modelli_lib import V, Mat, Pezzo, ball, tube, cyl, box, rot
from math import sin, cos, pi

iron = Mat((.045,.055,.072),.32,.82,edge=(.37,.38,.42),var=.28)
ox = Mat((.24,.083,.045),.6,.6,edge=(.57,.29,.12),var=.44)
red = Mat((.36,.015,.022),.30,.72,edge=(.65,.21,.15))
blood = Mat((.105,.004,.014),.2,.12)
ruby = Mat((1,.013,.008),.15,.18,glow=.67)
ivory = Mat((.76,.64,.41),.38,.26,edge=(.92,.86,.72))
brass = Mat((.68,.37,.09),.24,.91,edge=(1,.76,.35))
amber = Mat((1,.39,.044),.2,.08,glow=.58)
cold = Mat((.25,.84,1),.18,.1,glow=.68)
jade = Mat((.014,.078,.059),.21,.56,edge=(.21,.33,.13))
acid = Mat((.34,1,.055),.16,.03,glow=.57)
rag = Mat((.105,.077,.068),.86,0,var=.5)
sides=(-1,1)

def cord(p,m,points,r,t=None,ribs=0):
    tube(p,m,[V(*v) for v in points],r,r if t is None else t,seg=7,n=12,ridges=ribs,depth=.17)

def lens(p,x,y,z,r,m):
    cyl(p,iron,(x-r,y,z),(x,y,z),1.25*r,r,12)
    cyl(p,brass,(x-.1,y,z),(x+.18,y,z),.87*r,.82*r,12)
    ball(p,m,(x+.12,y,z),(.32*r,.7*r,.7*r),seg=12,ring=6)

def decorate(p,k):
    if k=='R_Testa':
        # Diadema biforcuto, ottica a tre fuochi e tubi di ricircolo.
        for s in sides:
            cord(p,iron,[(2,s*10,20),(-3,s*12,32),(-11,s*14,40),(-19,s*15,43)],3.3,.12,4)
            cord(p,red,[(3,s*12,21),(-3,s*14,32),(-14,s*15,41)],1.42,.09)
            cord(p,iron,[(17,s*10,5),(13,s*15,-1),(-3,s*15,-3),(-9,s*7,9)],1.95,1.35,8)
            cord(p,ruby,[(17,s*10,6),(13,s*16.8,-1),(-3,s*16.5,-3),(-10,s*7,9)],.31)
            for i in range(3):
                box(p,iron,(13-i*1.6,s*(9+i*1.6),13-i*.85),(5,1.2,3.8),rot(22,-s*27),.18)
        for i in range(3):
            lens(p,16-i*1.6,0,25+i*3,1.75-i*.3,ruby)
    elif k=='R_Busto':
        for s in sides:
            for j in range(4):
                z=45-5*j
                cord(p,red if j%2==0 else iron,[(6,s*(21-j),z+7),(13,s*15,z+3),(16,s*8,z),(15,s*2,z-3)],2.3,.52)
            cord(p,blood,[(10,s*17,41),(13,s*18,23),(15,s*11,15),(10,s*7,4)],1.7,1.1,7)
            cord(p,ruby,[(11,s*17,41),(14,s*19,23),(16,s*11,15),(11,s*7,4)],.32)
        lens(p,18,0,42,4.2,ruby)
        for j in range(8):
            box(p,iron,(-21,0,49-5*j),(6,7,3.8),rot(-8),.32)
            box(p,ruby,(-24.1,0,49-5*j),(1,3.7,.65))
    elif k in ('R_AlaD','R_AlaS'):
        s=1 if k.endswith('D') else -1
        for i in range(3):
            cord(p,red,[(-13,40*s,46),(-16,(44+4*i)*s,58),(-29,(47+i*9)*s,80-i*5)],3.3,.12)
        lens(p,-7,40*s,46,3.6,ruby)
    elif k=='P_Testa':
        # Maschera con lenti asimmetriche e tubo corrugato.
        for s in sides:
            lens(p,13,s*4.5,23,3.85 if s<0 else 3.2,amber if s<0 else cold)
            cyl(p,ox,(8,s*4,15),(15,s*9,11),3,3.9,14)
            for j in range(4):
                box(p,iron,(15.4,s*9,9+j*1.23),(1.2,5.6,.68),rot(0,32*s))
        cord(p,iron,[(13,-9,10),(10,-14,2),(-5,-15,3),(-7,-6,16)],1.95,1.7,9)
        box(p,ox,(-2,10,19),(5,4,8),bev=.35)
        cord(p,iron,[(-2,10,21),(-4,11,30),(-10,11,41)],.66,.25)
        ball(p,amber,(-10,11,41),(.56,.56,.67),seg=8,ring=4)
    elif k=='P_Busto':
        for j in range(3):
            box(p,ox if j==1 else iron,(9,-21-j,54-j*4),(15,12,4),rot(-18,10,13),.44)
            for side in sides: lens(p,17,-21-j+side*3,54-j*4,.81,amber)
        for j in range(6):
            y=(j-2.5)*5
            cord(p,rag,[(-9,y,14),(-14,y*1.1,-1),(-16,y*1.25,-8-(j*7)%13)],3.55,.25)
        for s in sides:
            cyl(p,ox,(-13,s*8,15),(-13,s*8,47),5,5,12)
            for z in (21,40): cyl(p,iron,(-13,s*8,z),(-13,s*8,z+2),5.5,5.5,12)
    elif k=='V_Testa':
        for s in sides:
            cord(p,jade,[(4,s*10,6),(7,s*24,9),(20,s*24,-5),(32,s*12,-13)],4,.06,5)
            cord(p,ivory,[(19,s*23,-4),(24,s*21,-10),(32,s*12,-13)],1.85,.08)
            cord(p,jade,[(1,s*8,8),(-8,s*21,28),(-26,s*25,32)],1.43,.1,5)
            for i in range(4):
                ball(p,acid,(8+3*i,s*24,9-i*3.5),(1,1.2,1.3),seg=8,ring=5)
    elif k in ('V_Corpo','V_Addome'):
        for s in sides:
            for j in range(4):
                x=12-9*j if k=='V_Corpo' else -16-10*j
                z=10 if k=='V_Corpo' else 24
                cord(p,jade,[(x,s*10,z-3),(x-4,s*18,z+7),(x-13,s*23,z+16-j)],3.55,.08,4)
                cord(p,acid,[(x+2,s*12,z),(x-2,s*19,z+7),(x-12,s*23,z+15-j)],.69,.06)
    elif k=='O_Nucleo':
        # Corona a raggi intorno alla pupilla.
        for j in range(24):
            a=j*pi/12
            def pos(r,x): return (x,r*cos(a),r*sin(a))
            cord(p,brass,[pos(15,9),pos(23,13),pos(31+7*(j%3==0),7)],1.42,.04)
            if j%3==0: lens(p,*pos(24,14),2.3,cold)
    elif k=='O_Cerchio':
        for i in range(32):
            a=2*pi*(i+.5)/32
            s=(-1)**i
            def pt(r,h): return (r*cos(a),r*sin(a),h*s)
            cyl(p,brass,pt(59,6),pt(61,14+4*(i%4==0)),1.6,.06,6)
            ball(p,cold,pt(61.3,6.5),(.75,.75,.75),seg=6,ring=4)
    elif k.startswith(('AN_','AO_','AV_')):
        m,g={'N':(iron,ruby),'O':(brass,cold),'V':(jade,acid)}[k[1]]
        if k.endswith(('Pistola','Razzo')):
            for s in sides: lens(p,4,s*2.35,6,.86,g)
            return
        for s in sides:
            for j in range(5):
                box(p,m,(9+j*2.35,s*3,6),(1.4,1.36,5),rot(-20),.22)
                box(p,g,(9+j*2.35,s*3.75,7),(.64,.42,2),rot(-20))
            cord(p,m,[(1,s*2,4),(8,s*4,1),(18,s*4,3),(23,s*2,6)],.73,.54,6)
        if k.endswith('Fucile') and k[1]=='N':
            box(p,m,(1,0,14),(10,3.7,3),bev=.32)
            lens(p,7,0,14,1.8,g)


def palp(side):
    # Falce interna indipendente, con perno sul bordo della guancia.
    p=Pezzo()
    ball(p,jade,(0,0,0),(3.8,3.8,4.2),seg=12,ring=7)
    cord(p,jade,[(0,0,0),(8,side*3,-4),(13,side*3,-12)],3.3,1.7,4)
    cord(p,ivory,[(12,side*3,-10),(15,-side,-15),(16,-side*7,-14)],2.3,.05)
    for k in range(3):
        cord(p,ivory,[(6+2*k,side*2,-3-2*k),(8+2*k,-side*2,-5-2*k)],1.2,.08)
    ball(p,acid,(6,side*5,-3),(2,1.4,1.6),seg=9,ring=5)
    return p
