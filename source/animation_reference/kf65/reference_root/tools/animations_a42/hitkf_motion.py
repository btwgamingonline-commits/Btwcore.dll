"""Read/evaluate Morrowind 4.0.0.2 KF for offline motion editing/QA.
Column-vector matrices below correspond to transposed OSG row-vector transforms.
Preview is diagnostic skeleton FK, not a game renderer.
"""
import bisect
import math
import time
from pathlib import Path
import numpy as np
from scipy.spatial.transform import Rotation
if not hasattr(time, 'clock'):
    time.clock = time.perf_counter
from pyffi.formats.nif import NifFormat as N

def read(path):
    d=N.Data()
    with Path(path).open('rb') as f:
        d.read(f)
        assert f.tell()==Path(path).stat().st_size, 'trailing bytes'
    return d

def tracks(d):
    e=d.roots[0].extra_data.next_extra_data
    c=d.roots[0].controller
    result={}
    while e and c:
        assert e.string_data not in result
        result[e.string_data.decode()]=c
        e=e.next_extra_data;c=c.next_controller
    assert e is None and c is None
    return result

def groups(d):
    out={}
    for k in d.roots[0].extra_data.text_keys:
        name,phase=k.value.decode().lower().split(': ')
        if phase in ('start','stop'):
            out.setdefault(name,{})[phase]=float(k.time)
    return [(name,v['start'],v['stop']) for name,v in out.items()]

def norm(q):
    q=np.asarray(q,dtype=float)
    return q/np.linalg.norm(q)

def quat(k):
    return norm([k.value.x,k.value.y,k.value.z,k.value.w])

def slerp(a,b,u):
    a=norm(a);b=norm(b);dot=float(np.dot(a,b))
    if dot<0:b=-b;dot=-dot
    if dot>0.9995:return norm(a+(b-a)*u)
    theta=math.acos(max(-1,min(1,dot)))
    return norm((math.sin((1-u)*theta)*a+math.sin(u*theta)*b)/math.sin(theta))

def segment(keys,t):
    if len(keys)==1 or t<=keys[0].time:return keys[0],keys[0],0.
    if t>=keys[-1].time:return keys[-1],keys[-1],0.
    i=bisect.bisect_right([float(k.time) for k in keys],t)-1
    a,b=keys[i],keys[i+1]
    return a,b,(t-a.time)/(b.time-a.time)

def scalar(g,t,default):
    if not g.num_keys:return default
    a,b,u=segment(g.keys,t)
    assert int(g.interpolation) in (1,2), 'unsupported scalar interpolation'
    if int(g.interpolation)==1 or a is b:return (1-u)*a.value+u*b.value
    # NIF quadratic tangents are per-segment deltas (not derivatives/second).
    return (2*u**3-3*u**2+1)*a.value+(u**3-2*u**2+u)*a.forward+(-2*u**3+3*u**2)*b.value+(u**3-u**2)*b.backward

def vector(g,t,default):
    if not g.num_keys:return np.array(default,dtype=float)
    a,b,u=segment(g.keys,t)
    va=np.array([a.value.x,a.value.y,a.value.z]);vb=np.array([b.value.x,b.value.y,b.value.z])
    if int(g.interpolation)==1 or a is b:return (1-u)*va+u*vb
    assert int(g.interpolation)==2
    fw=np.array([a.forward.x,a.forward.y,a.forward.z]);bw=np.array([b.backward.x,b.backward.y,b.backward.z])
    return (2*u**3-3*u**2+1)*va+(u**3-2*u**2+u)*fw+(-2*u**3+3*u**2)*vb+(u**3-u**2)*bw

def rotation(data,t,default=None):
    if not data.num_rotation_keys:return np.array(default if default is not None else [0,0,0,1])
    if int(data.rotation_type)==4:
        vals=[scalar(g,t,0) for g in data.xyz_rotations]
        # OpenMW constructs osg::Quat(x,X,y,Y,z,Z). OSG multiplication is
        # row-vector convention => column matrix Rz * Ry * Rx.
        return Rotation.from_euler('xyz',vals).as_quat()
    assert int(data.rotation_type)==1, 'source uses non-linear quaternion track'
    a,b,u=segment(data.quaternion_keys,t)
    return slerp(quat(a),quat(b),u)

def angle(a,b):
    return math.degrees(2*math.acos(min(1,abs(float(np.dot(norm(a),norm(b)))))))

def skeleton(path):
    d=read(path);out={}
    def walk(node,parent=None):
        if not isinstance(node,N.NiNode):return
        name=node.name.decode()
        if name.startswith('Bip01') or name in ('Shield Bone','Weapon Bone'):
            m=np.array(node.rotation.as_list(),dtype=float).T
            out[name]=(parent,np.array([node.translation.x,node.translation.y,node.translation.z]),Rotation.from_matrix(m).as_quat(),float(node.scale))
            parent=name
        for child in node.children:
            if child:walk(child,parent)
    for root in d.roots:walk(root)
    return out

def fk(rig,controllers,t):
    world={}
    for name,(parent,translation,rot,scale) in rig.items():
        if name in controllers:
            data=controllers[name].data
            translation=vector(data.translations,t,translation)
            rot=rotation(data,t,rot)
            scale=scalar(data.scales,t,scale)
        local=np.eye(4);local[:3,:3]=Rotation.from_quat(rot).as_matrix()*scale;local[:3,3]=translation
        world[name]=(world[parent]@local) if parent in world else local
    return {n:m[:3,3] for n,m in world.items()}
