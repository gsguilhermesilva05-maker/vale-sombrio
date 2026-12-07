"""Poses provisorias originais na grade e paleta existentes; nao altera cenarios."""
import os, math
exec(open(os.path.join(os.path.dirname(__file__),'pixel_art.py'),encoding='utf-8').read().split('INK=')[0])
ink=(12,16,26); cloth=(39,58,77); light=(83,100,117); bronze=(148,116,79)
def limb(c,a,b,width,color):
    dx,dy=b[0]-a[0],b[1]-a[1]; length=max(1,math.hypot(dx,dy))
    nx,ny=-dy/length*width/2,dx/length*width/2
    c.poly([(round(a[0]+nx),round(a[1]+ny)),(round(b[0]+nx),round(b[1]+ny)),(round(b[0]-nx),round(b[1]-ny)),(round(a[0]-nx),round(a[1]-ny))],color)
for state,count in [('Attack',12),('Punch',9)]:
    for i in range(count):
        sword=state=='Attack'
        lean=([-1,-2,-3,-1,3,4,4,3,2,1,0,0] if sword else [-1,-2,-1,3,4,3,1,0,0])[i]
        c=Canvas(64,48)
        # Pernas plantadas, quadril gira; manto e ombros seguem o impulso.
        limb(c,(29,33),(25-lean//2,44),5,ink);limb(c,(34,33),(39,44),5,ink)
        c.rect(22-lean//2,43,7,3,(91,83,79));c.rect(37,43,7,3,(91,83,79))
        c.poly([(25+lean,18),(35+lean,18),(38,33),(23-lean//2,37)],ink)
        c.poly([(27+lean,19),(33+lean,19),(36,32),(25-lean//2,34)],cloth)
        c.rect(28+lean,21,3,9,(67,88,107));c.rect(25,32,13,2,(132,62,42))
        c.poly([(24+lean,17),(26+lean,7),(33+lean,4),(39+lean,12),(37+lean,20)],ink)
        c.poly([(27+lean,15),(29+lean,8),(33+lean,7),(37+lean,13),(35+lean,17)],(73,90,107))
        c.rect(31+lean,12,6,5,bronze);c.rect(33+lean,13,4,1,(20,22,27))
        hands=([(33,24),(29,22),(27,19),(35,18),(43,24),(45,25),(44,28),(42,30),(39,29),(37,28),(37,26),(37,25)] if sword else [(34,25),(31,24),(35,23),(47,23),(49,24),(44,25),(38,26),(36,26),(36,25)])
        hand=hands[i]; elbow=(round((34+lean+hand[0])/2)-2,26 if i<3 else 23)
        limb(c,(28+lean,21),(25+lean,28),5,ink);limb(c,(25+lean,28),(31+lean,29),3,light)
        limb(c,(34+lean,21),elbow,6,ink);limb(c,(34+lean,21),elbow,4,light)
        limb(c,elbow,hand,5,light);c.rect(hand[0]-1,hand[1]-2,4,4,bronze)
        if sword:
            angles=[-115,-135,-150,-65,-4,5,20,40,60,75,85,90]
            angle=math.radians(angles[i]); tip=(round(hand[0]+18*math.cos(angle)),round(hand[1]+18*math.sin(angle)))
            limb(c,hand,tip,3,(195,215,220));c.rect(hand[0]-2,hand[1]-2,4,4,(241,161,75))
            if i in (4,5):
                c.poly([(41,12),(56,15),(63,23),(61,31),(55,35),(59,25),(53,19)],(123,180,190))
        elif i in (3,4):
            c.rect(54,23,5,1,(195,215,220));c.rect(52,19,3,1,light)
        c.save(state+str(i))
print('21 poses de combate geradas')
