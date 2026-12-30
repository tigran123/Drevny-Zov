import bpy
from math import pi, tau
import numpy as np
ctx=bpy.context
s=ctx.scene
obj=ctx.active_object
mod=obj.modifiers[0]
assert s.frame_start==1 and s.frame_end==888
assert bpy.data.sounds[0].packed_file.size>0
for n in [3,5,9,7]:
    mod[mod.node_group.interface.items_tree['N'].identifier]=n
    obj.update_tag()
    for j in [1, 214, 423, 625, 812,888]:
        s.frame_set(j)
        dg=ctx.evaluated_depsgraph_get()
        evaluated=obj.evaluated_get(dg)
        mesh=evaluated.data
        assert len(mesh.vertices)==672*97
        def get(m):
            p=np.empty(len(m.vertices)*3,np.float32)
            m.vertices.foreach_get('co',p)
            return p.reshape((-1,3)).astype(float)
        p,coords=get(obj.data),get(mesh)
        assert np.isfinite(coords).all()
        R,eta=[v.outputs[0].default_value for v in mod.node_group.nodes if v.bl_idname=='ShaderNodeValue']
        w=R*p[:,0]*np.exp(1j*p[:,1])
        v=w**(2*n-2)/(n-1)
        expected=np.real(np.exp(1j*eta)*np.array([w*w-v,-1j*(w*w+v),4*w**n/n])).T
        err=np.linalg.norm(expected-coords,axis=1).max()
        print(n,j,'max error',err)
        assert err<5.e-5
print('Geometry OK')
s.frame_set(625)
s.render.resolution_percentage=43
s.cycles.samples=32
s.render.filepath='//name-preview.png'
bpy.ops.render.render(write_still=True)
