"""Run this generator with Blender 4.3.2 in background mode, see README."""
import bpy,math,pathlib
from math import pi,tau,cos,sin
if not bpy.app.background:
    raise RuntimeError("Run in an independent background Blender process")
folder=pathlib.Path(__file__).resolve().parent
target=folder/'Imya.blend'
if target.exists():raise FileExistsError(target)
bpy.ops.wm.read_factory_settings(use_empty=True)
C=bpy.context
s=C.scene
s.name='Древний зов   •   Имя'
s.render.engine='CYCLES'
s.cycles.samples=64
s.cycles.use_denoising=False
s.cycles.transparent_max_bounces=20
s.render.fps=24
s.render.resolution_x,s.render.resolution_y=1920,1080
s.render.resolution_percentage=100
s.frame_start,s.frame_end=1,888
s.world=bpy.data.worlds.new('Синий дым')
s.world.color=(.001,.003,.011)
s.view_settings.view_transform='AgX'
s.sync_mode='AUDIO_SYNC'
def create(name,data):
    obj=bpy.data.objects.new(name,data)
    s.collection.objects.link(obj)
    return obj
def sm(t,x,y):
    v=max(0,min((t-x)/(y-x),1))
    return (3-2*v)*v*v
def mix(c,d,f):
    return tuple(x*(1-f)+y*f for x,y in zip(c,d))

pts=[]; faces=[]; cols=[]
P,Q=672,96
for j in range(Q+1):
    v=.004+.996*j/Q
    u=1-.88*(1-v)**2-.12*(1-v)
    for i in range(P):
        a=tau*i/P
        pts.append((u,a,0.))
        shade=.5+.5*cos(7*a)
        cool=mix((.033,.074,.47),(.013,.69,.84),shade)
        warm=mix((1,.16,.022),(1,.90,.48),.5+.49*cos(14*a+.8))
        tone=mix(warm,cool,sm(u-.084*cos(7*a),.51,1))
        intensity=.6+.31*math.sin(45*u)**2+.34*math.sin(a*7+5*u)**2
        cols.extend([x*intensity for x in tone]+[1.])
        if j<Q:
            x=j*P+i;y=j*P+(i+1)%P
            faces.append((x,x+P,y+P,y))
mesh=bpy.data.meshes.new('Полярные координаты   •   ρ, θ')
mesh.from_pydata(pts,[],faces)
mesh.update()
colour=mesh.color_attributes.new(name='Light',type='FLOAT_COLOR',domain='POINT')
colour.data.foreach_set('color',cols)
obj=create('Имя   |   Re(exp(i η) F)',mesh)
C.view_layer.objects.active=obj
obj.select_set(True)
mat=bpy.data.materials.new('Лазурь и янтарь')
mat.use_nodes=True
ns=mat.node_tree.nodes
ns.clear()
def shade(t,x,y):
    n=ns.new(t);n.location=(x,y);return n
out=shade('ShaderNodeOutputMaterial',610,110)
mixsh=shade('ShaderNodeMixShader',374,110)
em=shade('ShaderNodeEmission',107,154)
tr=shade('ShaderNodeBsdfTransparent',107,-44)
layer=shade('ShaderNodeLayerWeight',-332,364)
mult=shade('ShaderNodeMath',-125,364)
mult.operation='MULTIPLY_ADD'
mult.inputs[1].default_value=.45
mult.inputs[2].default_value=.09
c=shade('ShaderNodeAttribute',-331,111)
c.attribute_name='Light'
def wire(a,b):
    mat.node_tree.links.new(a,b)
wire(c.outputs['Color'],em.inputs[0])
em.inputs[1].default_value=3.25
wire(layer.outputs['Facing'],mult.inputs[0]);wire(mult.outputs[0],mixsh.inputs[0])
wire(tr.outputs[0],mixsh.inputs[1]);wire(em.outputs[0],mixsh.inputs[2]);wire(mixsh.outputs[0],out.inputs[0])
mesh.materials.append(mat)
group=bpy.data.node_groups.new("Минимальная поверхность   •   Имя",'GeometryNodeTree')
face=group.interface
face.new_socket(name='Geometry',in_out='INPUT',socket_type='NodeSocketGeometry')
def control(name,kind,lo,hi,val):
    v=face.new_socket(name=name,in_out='INPUT',socket_type=kind)
    v.min_value=lo;v.max_value=hi;v.default_value=val
    return v
degree=control('N','NodeSocketInt',3,13,7)
size=control('Scale ρ','NodeSocketFloat',.3,1.2,1.)
offset=control('Phase','NodeSocketFloat',-tau,tau,0.)
face.new_socket(name='Geometry',in_out='OUTPUT',socket_type='NodeSocketGeometry')
def node(tag,x,y,text=''):
    n=group.nodes.new(tag)
    n.location=(x*218,y*198)
    n.label=text
    n.width=174
    return n
def link(socket,val):
    if isinstance(val,(float,int)):
        socket.default_value=val
    else:
        group.links.new(val,socket)
def calc(op,x,y,l,*inp):
    n=node('ShaderNodeMath',x,y,l)
    n.operation=op
    for i,c in enumerate(inp):
        link(n.inputs[i],c)
    return n.outputs[0]
values = {}
def val(key,x,y,text):
    n=node('ShaderNodeValue',x,y,text)
    n.use_custom_color=True
    n.color=(.23,.13,.045)
    values[key]=n.outputs[0]
    return n.outputs[0]

initial=node('NodeGroupInput',0,2)
result=node('NodeGroupOutput',15,2)
n=initial.outputs['N']
pos=node('GeometryNodeInputPosition',0,0)
xyz=node('ShaderNodeSeparateXYZ',1,0,'ρ, θ')
link(xyz.inputs[0],pos.outputs[0])
r0,th,_=xyz.outputs
scale=calc('MULTIPLY',2,1.6,'Радиус',initial.outputs['Scale ρ'],val('radius',1,1.6,'R(t)'))
rho=calc('MULTIPLY',3,1,'ρ',r0,scale)
eta=calc('ADD',2,-1.4,'Наклон фазы',initial.outputs['Phase'],val('eta',1,-1.4,'η(t)'))
m=calc('SUBTRACT',2,-3,'N − 1',n,1.)
k=calc('MULTIPLY',3,-3,'k',m,2.)
def osc(a,y,name):
    w=calc('MULTIPLY',4,y,name+' θ',a,th)
    p=calc('ADD',5,y,name+' θ + η',w,eta)
    r=calc('POWER',5,y-1.35,'ρ^'+name,rho,a)
    return r,p
ra,pa=osc(2,1.6,'2')
rb,pb=osc(k,-1.2,'k')
rc,pc=osc(n,-4,'N')
b=calc('DIVIDE',6,-2.55,'ρᵏ / (N − 1)',rb,m)
c=calc('DIVIDE',6,-5.35,'ρᴺ / N',rc,n)
z=calc('MULTIPLY',7,-5.35,'Амплитуда Z',c,4)
def comp(r,p,x,y,f,label):
    return calc('MULTIPLY',x+1,y,label,r,calc(f,x,y,'cos' if f=='COSINE' else 'sin',p))
X=calc('SUBTRACT',10,1.58,'X',comp(ra,pa,7,1.6,'COSINE','Aₓ'),comp(b,pb,7,-1.2,'COSINE','Bₓ'))
Y=calc('ADD',10,-.35,'Y',comp(ra,pa,7,.22,'SINE','Aᵧ'),comp(b,pb,7,-2.6,'SINE','Bᵧ'))
Z=comp(z,pc,8,-4,'COSINE','Z')
vec=node('ShaderNodeCombineXYZ',11,0,'Re(exp(iη) F)')
for j,h in enumerate([X,Y,Z]):link(vec.inputs[j],h)
move=node('GeometryNodeSetPosition',12,2)
link(move.inputs['Geometry'],initial.outputs['Geometry'])
link(move.inputs['Position'],vec.outputs[0])
smooth=node('GeometryNodeSetShadeSmooth',13,2)
link(smooth.inputs[0],move.outputs[0])
link(result.inputs[0],smooth.outputs[0])
mod=obj.modifiers.new("Порядок и фаза",'NODES')
mod.node_group=group
for p in [degree,size,offset]:mod[p.identifier]=p.default_value
cam=create("Камера",bpy.data.cameras.new("Перспектива"))
s.camera=cam
cam.data.sensor_width=36
cam.data.sensor_fit='HORIZONTAL'
cam.location.z=1/.205
obj.rotation_mode='YXZ'

for j in range(1,889):
    f=246*24+j-1
    dt=(f+.5)/24-261.23
    start,bloom,hymn=sm(dt,-11,-4.5),sm(dt,-2.1,2.6),sm(dt,7.4,12.2)
    rad=.69+.21*start+.224*bloom+.02*hymn+.0016+.009*sin(.82*dt)
    scale=.186+.048*start+.019*sin(.38*dt+.65)*bloom-.029*hymn
    tilt=1.284-.26*start-.39*bloom-.49*hymn+.19*sin(dt*.47)
    for key,val in [('radius',rad),('eta',.163*dt+.41*sin(.32*dt))]:
        values[key].default_value=val
        values[key].keyframe_insert('default_value',frame=j)
    obj.rotation_euler=(tilt,.183*cos(dt*.23),dt*.083+.68)
    obj.keyframe_insert('rotation_euler',frame=j)
    cam.data.lens=36*9/16*scale/.205
    cam.data.keyframe_insert('lens',frame=j)
s.use_nodes=True
compo=s.node_tree
compo.nodes.clear()
src=compo.nodes.new('CompositorNodeRLayers')
glare=compo.nodes.new('CompositorNodeGlare')
glare.glare_type='FOG_GLOW'
glare.threshold=.57
glare.quality='HIGH'
glare.size=8
out=compo.nodes.new('CompositorNodeComposite')
src.location=(-360,0)
out.location=(270,0)
compo.links.new(src.outputs['Image'],glare.inputs[0])
compo.links.new(glare.outputs[0],out.inputs['Image'])
for text,t in [('Имя',254.1),('Вокализ',262),('Раскрытие',272),('Я прошёл',281.5)]:
    s.timeline_markers.new(text,frame=1+math.floor((t-246)*24))
seq=s.sequence_editor_create()
clip=seq.sequences.new_sound('Древний зов  |  Master 2',str(folder/'name.flac'),1,1)
s.render.use_sequencer=False
bpy.ops.file.pack_all()
assert clip.sound.packed_file is not None
bpy.data.texts.load(str(folder/'name.txt'),internal=True)
s.frame_set(625)
for area in C.screen.areas:
    if area.type=='PROPERTIES':
        area.spaces.active.context='MODIFIER'
    if area.type=='VIEW_3D':
        v=area.spaces.active
        v.overlay.show_overlays=False
        v.region_3d.view_perspective='CAMERA'
        v.shading.light='STUDIO'
        v.shading.color_type='VERTEX'
        v.shading.background_type='WORLD'
        v.shading.show_object_outline=False
        v.region_3d.view_camera_zoom=9
bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True)
