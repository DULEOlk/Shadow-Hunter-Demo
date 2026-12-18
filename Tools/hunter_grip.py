from mathutils import Vector,Matrix
from math import sin,cos
def pose(h,w):
    A=Vector((.66,.60,-.45)).normalized()
    B=Vector((A.y,-A.x,0)).normalized()
    D=A.cross(B)
    C=Vector((49,-9,95))
    w.matrix_world=Matrix.Translation(C*.01)@Matrix((-D,B,A)).transposed().to_4x4()@Matrix.Rotation(-.24,4,'Y')@Matrix.Scale(.81,4)
    def ramp(t):
        t=max(0,min(1,t))
        return t*t*(3-2*t)
    for vert in h.data.vertices:
        p=vert.co*100
        x,y,z=p
        if x<40 or not 80<z<102:continue
        u=.62*(x-52)+.785*(y+11)
        v=.785*(x-52)-.62*(y+11)
        t=ramp((102-z)/6)
        if u<-6 and x<48:
            a=4.12-.20*(97-z)
            r=3.35+.46*(-v-2)
            q=C+A*(-4.9+.74*(96-z)+.48*(u+9))+r*(B*cos(a)+D*sin(a))
        else:
            a=(95.4-z)*(.355+.136*ramp((u-4.3)/1.4))
            if a>3.05:a=3.05+.2*(a-3.05)
            r=3.12+.80*(v-2.1-.15*(93-z))
            r=max(2.10,min(4.24,r))
            r+=.42*ramp((u-3)/2.4)
            q=C+A*((u-.6)*.70)+r*(B*cos(a)+D*sin(a))
        vert.co=p.lerp(q,t)*.01
