"""Blender 5.3 background. Work in cm. +X forward, Blender -Y maps to Unreal right."""
import bpy, math, pathlib
from math import sin, cos, pi
from mathutils import Vector, Matrix
root=pathlib.Path(__file__).resolve().parents[1]/'Saved/Human'
v=[]; body=[]
for line in (root/'base.obj').read_text().splitlines():
    if line.startswith('v '): v.append(tuple(map(float,line.split()[1:])))
    if line.startswith('g '): use=line.strip()=='g body'
    if line.startswith('f ') and use: body.append([int(i.split('/')[0])-1 for i in line.split()[1:]])

# All joints have distinct pivots. End frames are expressed relative to their bind transforms.
bones={'Root':((0,0,0),None),'Pelvis':((0,0,95),'Root'),'Chest':((0,0,111),'Pelvis'),
       'Head':((0,0,155),'Chest'),'Willow':((0,0,90),'Root')}
for s,k in [(-1,'R'),(1,'L')]:
    for n,p,parent in [('Arm',(0,s*20,146),'Chest'),('Fore',(0,s*20,114),'Arm'+k),
                       ('Palm',(0,s*20,80),'Fore'+k),('Thigh',(0,s*10,95),'Pelvis'),
                       ('Shin',(0,s*10,51),'Thigh'+k),('Shoe',(0,s*10,8),'Shin'+k)]:
        bones[n+k]=(p,parent)

def vertex(p,b):
    pts.append(tuple(p)); weights.append({b:1} if isinstance(b,str) else b)
    return len(pts)-1

def face(f,m):
    faces.append(f); mats.append(m)

def join(a,b,m):
    for i in range(len(a)): face((a[i-1],a[i],b[i],b[i-1]),m)

def lathe(b,m,rows,n=24,fold=0):
    prev=None
    for z,x,y,rx,ry,*rest in rows:
        ids=[]
        for i in range(n):
            a=2*pi*i/n
            d=1+fold*(sin(7*a+z*.12)+.4*cos(13*a-z*.2))
            ids.append(vertex((x+rx*cos(a)*d,y+ry*sin(a)*d,z),rest[0] if rest else b))
        if prev: join(prev,ids,m)
        else: face(ids[::-1],m)
        prev=ids
    face(ids,m)

def oval(b,m,x,y,z,rx,ry,rz,n=16):
    lathe(b,m,[(z+rz*sin(a),x,y,rx*cos(a),ry*cos(a)) for a in
        (-1.55+3.1*i/(n//2) for i in range(n//2+1))],n)

def rod(b,m,p,q,r,n=8):
    p,q=Vector(p),Vector(q)
    axis=(q-p).normalized()
    u=axis.orthogonal().normalized()*r; w=axis.cross(u)
    rings=[[vertex(t+u*cos(i*2*pi/n)+w*sin(i*2*pi/n),b) for i in range(n)] for t in (p,q)]
    join(*rings,m)
    face(rings[0][::-1],m);face(rings[1],m)

def line(b,m,path,r):
    for p,q in zip(path,path[1:]):rod(b,m,p,q,r)

def head(bat):
    b='Head'
    idx={}
    for f in body:
        if min(v[i][1] for i in f)<5.74: continue
        for i in f:
            x,h,z=v[i]
            if i not in idx: idx[i]=vertex(((z-.48)*10.4,x*(10.9 if h<7 else 10.55),158+(h-6)*10.5),b)
        x,h,z=[sum(c)/len(f) for c in zip(*(v[i] for i in f))]
        m='Skin'
        if z>1.32 and abs(x)<.247 and abs(h-6.46)<.069: m='Lip'
        if z>1.52 and abs(x)<.15 and 6.68<h<6.73:m='Shade'
        if h>8.08-.94*min(1,abs(x))**3 or (z<.28 and h>6.7):m='Hair'
        if 6.12<h<6.32+.9*abs(x)**2 and z>1.04: m='Shade'
        face([idx[i] for i in f],m)
    lathe('Chest','Skin',[(147,0,0,6,7),(154,0,0,5.5,5.8),(161,1,0,5.1,4.9,b)])
    for s in [-1,1]:
        y=s*3.28
        oval(b,'White',8.37,y,171.39,1.18,1.61,1.21,24)
        oval(b,'Hair',9.51,y,171.42,.16,.575,.54)
        oval(b,'Dark',9.62,y,171.4,.1,.285,.29)
        oval(b,'White',9.73,y+.19,171.59,.05,.09,.09,8)
        line(b,'Hair',[(10.36,s*1.39,173.14),(10.38,s*2.8,173.52),(9.98,s*4.11,173.76),(9.12,s*5.55,173.21)],.255)
    if not bat:
        # Short swept crop, tapered into the scalp
        lathe(b,'Hair',[(174,-1,0,6,7.45),(177,.1,0,8.45,7.72),(180,1,0,8.18,7.3),
            (182,2,0,7.4,6.6),(184,3,.4,5.2,5),(184.9,4,1,2,2)],40,.017)
        for i in range(-6,7):
            oval(b,'Hair',6.9-i*i*.065,i,180.45-i*i*.055,3.1,1.45,3.35,12)
        return
    lathe(b,'Navy',[(167,-3,0,5,9),(171,-2,0,8.3,10),(174,0,0,12,10.4),
                      (179,.3,0,11,10),(183,.3,0,8.4,8.2),(185,0,0,3,3)],32)
    oval(b,'Navy',10,0,174.2,7,9,.75,28)
    oval(b,'Gold',11.6,0,178,.45,1.84,2.12)
    for s in [-1,1]:
        oval(b,'Navy',.7,9.3*s,169,4,1.2,5)
        oval(b,'Metal',2,10.47*s,169,.9,.28,.9)
        for z in [161.3,164,166.7]:
            line(b,'Metal',[(1,10*s,169),(9,10*s,z+1),(15,5*s,z),(15.6,0,z)],.23)
        for y in [4,8]: rod(b,'Metal',(15.3-(y-4)*.65,y*s,161),(15.3-(y-4)*.65,y*s,166.8),.23)

def kit(bat,keep):
    c='Chest'; p='Pelvis'
    lathe(p,'Navy',[(86,0,0,9,14),(92,0,0,13,18),(106,0,0,12,16)],28)
    lathe(c,'Team',[(99,0,0,12.6,17,p),(103,0,0,13.1,17.6,p),(107,0,0,12.8,17,{p:.6,c:.4}),
        (110,0,0,13.3,18,{p:.3,c:.7}),(114,0,0,12.5,17),(121,0,0,12.8,17),
        (133,0,0,13.4,19),(141,1,0,13.7,21),(147,.4,0,12.4,22),(151,0,0,10,20),
        (154,0,0,8,11),(155,0,0,6,6)],40,.013)
    lathe(c,'Navy',[(152,0,0,9.6,10.6),(154,0,0,8.5,8.5),(156,0,0,6.9,7.1)])
    lathe(c,'Gold',[(155.3,0,0,7.8,7.9),(156,0,0,7.2,7.4)])
    oval(c,'Gold',13.6,7.8,141,.46,2.45,2.9)
    oval(c,'Navy',13.99,7.8,141.3,.28,1.45,1.86)
    for s,k in [(-1,'R'),(1,'L')]:
        line(c,'Gold',[(8,s*4,154),(8.5,s*10,153),(6.7,s*18,151)],.68)
        line(c,'Navy',[(14.89,0,134),(14,s*7,135.6),(10.1,s*14,138),(5,s*19,141)],.85)
        line(c,'Gold',[(14.9,0,133),(14,s*7,134.6),(10.1,s*14,137),(5,s*19,140)],.34)
        y=s*20; a='Arm'+k; f='Fore'+k; h='Palm'+k
        lathe(a,'Team',[(124,0,y,6.35,6.55),(132,0,y,7.2,7.2),(142,0,y,7.9,7.75),
            (147,0,y,7,7.2),(151,0,y,5.1,5),(153,0,y,2,2)],24,.015)
        lathe(a,'Navy',[(123,0,y,6.47,6.6),(126,0,y,6.8,6.94)])
        lathe(a,'Gold',[(126,0,y,6.85,6.95),(127,0,y,6.85,6.95)])
        lathe(f,'Skin',[(84,0,y,2.8,2.32),(90,0,y,3.26,2.84),(103,0,y,4.97,4.4),
            (109,0,y,5.1,4.45),(114,0,y,4.35,4.34,{a:.5,f:.5}),(119,.3,y,5.17,4.85,a),(128,0,y,5.84,5.2,a)],24)
        glove=bat or keep
        if glove:
            lathe(f,'White',[(83,0,y,5,4.75),(91,0,y,4.5,4.28)])
            lathe(f,'Navy',[(86,0,y,5,4.87),(89,0,y,4.96,4.75)])
        m='White' if glove else 'Skin'
        oval(h,m,0,y+s*2.1,81.6,5 if glove else 4.1,3.3 if glove else 2.45,6)
        for j in range(4):
            x=(j-1.5)*(2.74 if glove else 2.03)
            z=75.6+abs(j-1)*.61
            r=1.39 if glove else .99
            if bat:
                line(h,m,[(x,y+s*3,80),(x,y+s*2.5,77),(x,y-s*1.8,77),(x,y-s*2.45,79)],r)
                oval(h,'Gold',x,y+s*4.23,79,.91,.4,1,8)
            else:
                rod(h,m,(x,y+s*1.8,79),(x,y+s*1.35,z-(6 if keep else 3)),r)
                oval(h,m,x,y+s*1.35,z-(6 if keep else 3),r,r,r,8)
        rod(h,m,(3,y+s*2,84),(4,y-s*2.8,80),1.95 if glove else 1.2)
        y=s*10;t='Thigh'+k;d='Shin'+k;u='Shoe'+k
        lathe(d,'Navy',[(9,0,y,6.3,6.5),(14,0,y,7.3,7.35),(18,0,y,6.4,6.56),(32,-.6,y,7.3,7.36),
            (43,0,y,7.2,7.58),(51,0,y,7.85,7.78,{t:.5,d:.5}),(60,0,y,8.6,8.46,t),
            (72,0,y,9.93,9.33,t),(84,0,y,11.33,9.92,t),(94,0,y,11,9,{t:.55,p:.45}),(99,0,y,10,8,p)],28,.024)
        rod(t,'Team',(0,y+s*9.9,88),(0,y+s*8.7,60),.9)
        if glove:
            for j in range(-3,4):
                x=9.1-.365*j*j
                oval(d,'White',x,y+2.31*j,31,2.3,1.51,21 if not keep else 18,12)
            for z in [20,39,48]:
                lathe(d,'White',[(z-1.32,4,y,7.8,9.3),(z+1.32,4,y,7.8,9.3)])
            oval(d,'White',7,y,52,4.4,9.4,7.4)
            oval(d,'Team',11.35,y,52,.45,3.4,1.45)
        lathe(u,'White',[(2,5, y,13.9,5.75),(5,5,y,14,6.1),(7,4,y,13,6),(10,0,y,8.3,5.8),(13,0,y,6,5)])
        lathe(u,'Dark',[(0,5,y,13.66,5.65),(2.41,5,y,14.1,6.01)])
        for j in range(3):
            rod(u,'Team',(1+j*2,y+s*5.67,4),(4+j*2,y+s*4.98,8),.65)
            rod(u,'White',(6+j*2,y-3,10-j*.78),(6+j*2,y+3,10-j*.78),.48)

def bat_mesh():
    b='Willow'
    rod(b,'Dark',(0,0,65),(0,0,99),1.69,18)
    for z in range(68,100,4):rod(b,'Gold',(0,0,z),(0,0,z+.36),1.76,16)
    for lo,hi,m,r in [(5,67,'Maple',1),(38,60,'Navy',1.014),(42,45,'Gold',1.03),(6,7,'Dark',1.02)]:
        a=None
        for z in [lo,hi]:
            w=[vertex((x*r,y*r,z),b) for x,y in [(-3,-5.4),(1,-5.4),(3,0),(1,5.4),(-3,5.4)]]
            if a:join(a,w,m);face(w,m)
            else:face(w[::-1],m)
            a=w

for role in ['Field','Keeper','Bat']:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.scale_length=.01
    pts=[];faces=[];mats=[];weights=[]
    head(role=='Bat');kit(role=='Bat',role=='Keeper')
    if role=='Bat':bat_mesh()
    me=bpy.data.meshes.new(role)
    me.from_pydata(pts,[],faces);me.update()
    ob=bpy.data.objects.new(role,me);bpy.context.collection.objects.link(ob)
    slots=list(dict.fromkeys(mats))
    for m in slots:me.materials.append(bpy.data.materials.new(m))
    for f,m in zip(me.polygons,mats):
        f.material_index=slots.index(m)
        f.use_smooth=len(f.vertices)<=4 and m!='Maple'
    uv=me.uv_layers.new()
    for i,l in enumerate(me.loops):
        x,y,z=pts[l.vertex_index];uv.data[i].uv=((x+y+60)/120,z/200)
    arm=bpy.data.armatures.new('Athlete')
    rig=bpy.data.objects.new('Armature',arm)
    bpy.context.collection.objects.link(rig);bpy.context.view_layer.objects.active=rig
    bpy.ops.object.mode_set(mode='EDIT')
    for name,(pivot,parent) in bones.items():
        bone=arm.edit_bones.new(name)
        bone.head=pivot;bone.tail=Vector(pivot)+Vector((0,0,4))
        if parent: bone.parent=arm.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    groups={n:ob.vertex_groups.new(name=n) for n in bones}
    for i,ww in enumerate(weights):
        for n,w in ww.items():groups[n].add([i],w,'REPLACE')
    ob.modifiers.new('Skin','ARMATURE').object=rig
    ob.parent=rig
    bpy.ops.wm.save_as_mainfile(filepath=str(root/(role+'.blend')))
    bpy.ops.export_scene.fbx(filepath=str(root/('SK_'+role+'.fbx')),add_leaf_bones=False,
        bake_anim=False,axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
    print(role,len(pts),len(me.loop_triangles),slots)

