"""Arte provisória original: rasterização determinística em grade, sem downloads."""
import os, struct, zlib, random, math
OUT=os.path.join(os.path.dirname(__file__), 'PixelSource')
os.makedirs(OUT,exist_ok=True)
random.seed(27)
class Canvas:
    def __init__(self,w,h,bg=(0,0,0,0)):
        self.w,self.h=w,h; self.p=[list(bg) for _ in range(w*h)]
    def rect(self,x,y,w,h,c):
        c=tuple(c)+(255,) if len(c)==3 else c
        for j in range(max(0,int(y)),min(self.h,int(y+h))):
            for i in range(max(0,int(x)),min(self.w,int(x+w))): self.p[j*self.w+i]=c
    def poly(self,pts,c):
        for y in range(max(0,min(p[1] for p in pts)),min(self.h,max(p[1] for p in pts)+1)):
            hits=[]
            for (x1,y1),(x2,y2) in zip(pts,pts[1:]+pts[:1]):
                if min(y1,y2)<=y<max(y1,y2): hits.append(int(x1+(y-y1)*(x2-x1)/(y2-y1)))
            hits.sort()
            for a,b in zip(hits[::2],hits[1::2]): self.rect(a,y,b-a+1,1,c)
    def save(self,name):
        data=b''.join(b'\0'+bytes(sum((list(x) for x in self.p[y*self.w:(y+1)*self.w]),[])) for y in range(self.h))
        def chunk(t,d): return struct.pack('!I',len(d))+t+d+struct.pack('!I',zlib.crc32(t+d)&0xffffffff)
        with open(os.path.join(OUT,name+'.png'),'wb') as f:
            f.write(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!2I5B',self.w,self.h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(data))+chunk(b'IEND',b''))

INK=(12,16,26); STONE=(53,60,76); LIT=(90,103,119); RUST=(132,62,42); GOLD=(241,161,75)
for state,count in [('Idle',4),('Walk',6),('Run',6),('Jump',2),('Fall',2),('Attack',5)]:
    for frame in range(count):
        c=Canvas(64,48); bob=(frame%2 if state=='Idle' else 0)
        stride=[-3,0,3,3,0,-3][frame%6] if state in ('Walk','Run') else 1
        if state in ('Jump','Fall'):
            stride=-2 if frame==0 else 2
            bob=frame%2
        if state=='Run': stride*=2
        # Sentinela do sino: capuz curto, máscara de bronze e manto azul.
        c.poly([(25,17+bob),(36,17+bob),(41,36),(23,38)],INK)
        c.poly([(27,18+bob),(34,18+bob),(38,33),(25,34)],(39,58,77))
        c.rect(28,20+bob,3,11,(67,88,107)); c.rect(25,32,13,2,RUST)
        c.rect(27+stride,35,4,9,INK); c.rect(33-stride,35,4,9,INK)
        c.rect(27+stride,43,6,3,(91,83,79)); c.rect(33-stride,43,6,3,(91,83,79))
        c.poly([(24,17+bob),(26,7+bob),(33,4+bob),(39,12+bob),(37,20+bob)],INK)
        c.poly([(27,15+bob),(29,8+bob),(33,7+bob),(37,13+bob),(35,17+bob)],(73,90,107))
        c.rect(31,12+bob,6,5,(148,116,79)); c.rect(33,13+bob,4,1,(20,22,27))
        c.rect(36,23,4,7,(83,100,117))
        if state=='Attack':
            height=17+frame*3
            c.poly([(36,25),(59,height),(61,height+2),(38,28)],(195,215,220))
            c.rect(38,24,3,7,GOLD)
            if frame in (1,2,3): c.poly([(44,9),(59,16),(61,29),(57,34),(57,22)],(123,180,190))
        else:
            c.rect(39,25,2,17,LIT); c.rect(37,25,6,2,GOLD)
        if state=='Jump': c.rect(27+stride,39,4,5,(39,58,77))
        if state=='Fall':
            c.poly([(24,20),(21-frame,32),(26,30),(28,21)],(67,88,107))
            c.rect(36,18+frame,5,3,(83,100,117))
        c.save(state+str(frame))
for frame in range(4):
    c=Canvas(40,44); s=frame%2*2
    c.poly([(8,38),(12,15),(18,8),(29,14),(33,38)],INK)
    c.poly([(13,34),(14,18),(24,14),(28,36)],(80,53,64))
    c.rect(16,13,10,7,(112,116,117)); c.rect(18,15,2,2,GOLD);c.rect(24,15,2,2,GOLD)
    c.rect(11+s,36,6,6,STONE);c.rect(25-s,36,6,6,STONE)
    c.rect(30,20,3,20,(121,100,74));c.rect(27,17,9,4,LIT); c.save('Enemy'+str(frame))

c=Canvas(128,144)
c.rect(9,55,109,89,INK);c.rect(14,60,99,84,(47,49,60))
for y in range(65,143,7):
    for x in range(15+(y//7%2)*7,110,15): c.rect(x,y,13,5,random.choice([STONE,(44,49,62),(62,65,77)]))
c.poly([(3,58),(60,7),(72,4),(124,58)],INK)
c.poly([(12,54),(65,12),(116,54)],(35,42,57))
for y in range(25,54,5): c.rect(66-(y-12),y,(y-12)*2,1,(65,69,83))
for x in (15,62,109): c.rect(x,60,4,84,(25,27,37))
c.rect(18,96,93,4,(24,25,34))
for x in (25,81):
    c.poly([(x,88),(x,75),(x+7,67),(x+14,75),(x+14,88)],INK)
    c.poly([(x+3,85),(x+3,76),(x+7,72),(x+11,76),(x+11,85)],GOLD)
    c.rect(x+7,73,1,14,(94,50,42))
c.poly([(46,144),(46,119),(55,108),(65,108),(75,119),(75,144)],INK)
c.rect(51,122,18,22,(58,39,40));c.rect(64,130,2,2,GOLD)
c.rect(91,14,10,35,STONE); c.rect(88,12,16,5,LIT); c.save('House')
c=Canvas(88,144)
c.poly([(42,144),(43,72),(33,46),(40,57),(46,82),(51,40),(54,27),(54,88),(62,64),(71,55),(62,76),(54,105),(53,144)],(32,37,47))
for x,y in [(27,45),(46,19),(61,49),(18,74),(57,85)]:
    c.poly([(x-14,y+20),(x-4,y),(x+10,y-4),(x+24,y+15),(x+18,y+29)],(24,33,47))
    c.rect(x,y+14,10,2,(41,48,61))
c.save('Tree')
c=Canvas(96,112)
for x in (7,67):
    c.rect(x,35,19,77,STONE)
    for y in range(36,110,8): c.rect(x,y,19,1,(94,98,109))
c.poly([(5,38),(20,7),(74,7),(89,38),(73,42),(65,25),(29,25),(22,42)],STONE)
for x in range(21,75,12): c.rect(x,8,2,17,LIT)
c.rect(42,0,6,18,LIT);c.rect(36,5,18,4,LIT);c.save('Ruin')
c=Canvas(16,64);c.rect(7,15,2,49,(87,67,60));c.rect(3,10,11,2,INK);c.rect(4,2,9,16,INK);c.rect(6,4,5,11,GOLD);c.rect(7,5,2,7,(255,225,150));c.save('Lantern')
c=Canvas(64,16)
c.rect(0,0,64,16,(37,37,47));c.rect(0,0,64,2,LIT)
for y in range(3,16,5):
    for x in range(-(y%2)*7,64,13): c.rect(x,y,11,3,STONE)
c.save('Platform')
c=Canvas(384,32,(25,24,33,255))
for y in range(0,32,7):
    for x in range(-12+(y//7%2)*9,384,19):
        c.rect(x,y,17,5,random.choice([STONE,(60,55,62),(72,66,69)]));c.rect(x+1,y,12,1,(91,85,88))
c.save('Ground')
for name,far in [('Far',True),('Near',False)]:
    c=Canvas(1024,216,(16,21,36,255) if far else (0,0,0,0))
    if far:
        c.rect(140,22,25,25,(79,89,110));c.rect(136,28,33,13,(79,89,110))
        for i in range(150): c.rect(random.randrange(1024),random.randrange(110),1,1,(56,66,87))
    for x in range(0,1024,42 if far else 85):
        h=random.randrange(60,140) if far else random.randrange(35,100)
        col=(25,32,49) if far else (31,40,56)
        c.rect(x,216-h,36 if far else 60,h,col)
        c.poly([(x-5,216-h),(x+18,196-h),(x+40,216-h)],col)
        c.rect(x+14,178-h,8,30,col)
        if not far:
            for y in range(225-h,210,13): c.rect(x+8,y,3,5,(93,74,66))
    c.save(name)
print('Sprites originais gerados em',OUT)
