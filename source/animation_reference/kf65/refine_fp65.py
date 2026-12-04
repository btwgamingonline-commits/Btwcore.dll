"""KF-only FP shield and solo-right throwing movement revision65.

Reads an immutable RC12.64 FULL tree. Writes four canonical KF files; each is
identical for the three supported first-person rig folders. No DLL/NIF/Lua edit.
"""
from pathlib import Path
import argparse,bisect,hashlib,io,json,math,sys
import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.spatial.transform import Rotation as R

VIEWS=('xbase_anim.1st','xbase_anim_female.1st','xbase_animkna.1st')
FILES=('btw_shield_movement55.kf','btw_shield_sneak_movement55.kf',
       'btw_solo_t_movement.kf','btw_solo_t_sneak_movement.kf')
MAIN_SHA='f4121d07c2c85bcd9a7d2217d4d8a2aef21f0efb9ca8e01a2f6b5ebcd8d7b189'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def smooth(u):
 u=np.clip(u,0.,1.);return u*u*u*(10.+u*(-15.+6.*u))
def envelope(u):return float(smooth(u/.12)*smooth((1.-u)/.12))
def unit(v):
 v=np.array(v,dtype=float);n=np.linalg.norm(v);assert n>1e-8;return v/n
def align(a,b):
 a,b=unit(a),unit(b);q=np.r_[np.cross(a,b),1.+np.clip(a@b,-1.,1.)]
 assert np.linalg.norm(q)>1e-5;return R.from_quat(unit(q))
def rot(m):
 a=m[:3,:3];return R.from_matrix(a/np.cbrt(np.linalg.det(a)))
def events(d):return [(float(k.time),bytes(k.value))for k in d.roots[0].extra_data.text_keys]
def groups(ev):
 out={}
 for t,raw in ev:
  for line in raw.decode().lower().splitlines():
   if ': ' not in line:continue
   g,k=line.split(': ',1)
   if g!='soundgen':out.setdefault(g,{})[k]=t
 return out
def channel(d,c):
 out=io.BytesIO();c.data.write(out,d);return out.getvalue()

class Math:
 def __init__(self,root):
  self.root=Path(root);sys.path.insert(0,str(self.root/'tools/animations_a42'))
  import hitkf_motion as hm
  self.h=hm;self.N=hm.N;self.rig=hm.skeleton(self.root/'client/Data Files/Animations/xbase_anim.1st/x1hJump.nif')
  self.cache={}
  def segment(keys,t):
   if len(keys)==1 or t<=keys[0].time:return keys[0],keys[0],0.
   if t>=keys[-1].time:return keys[-1],keys[-1],0.
   ident=id(keys)
   if ident not in self.cache:self.cache[ident]=(keys,[float(k.time)for k in keys])
   i=bisect.bisect_right(self.cache[ident][1],t)-1;a,b=keys[i],keys[i+1]
   return a,b,(t-a.time)/(b.time-a.time)
  hm.segment=segment
  needed=set()
  for n in ['Bip01 Head','Bip01 R Hand','Bip01 L Hand','Shield Bone','Weapon Bone']:
   while n in self.rig and n not in needed:needed.add(n);n=self.rig[n][0]
  self.rig={n:v for n,v in self.rig.items()if n in needed}
 def pose(self,cs,t):
  h=self.h;p={}
  for n,(_,tr,q,s)in self.rig.items():
   if n in cs:
    d=cs[n].data
    # Carrier rotations in old source files can be constant TBC. They do not
    # participate in the IK chain; retaining their source bytes is mandatory.
    qr=h.rotation(d,t,q)if int(d.rotation_type)in(1,4)else q
    p[n]=(h.vector(d.translations,t,tr),qr,h.scalar(d.scales,t,s))
   else:p[n]=(tr,q,s)
  return p
 def world(self,p):
  w={}
  for n,(parent,*_)in self.rig.items():
   tr,q,s=p[n];m=np.eye(4);m[:3,:3]=R.from_quat(q).as_matrix()*s;m[:3,3]=tr
   w[n]=w.get(parent,np.eye(4))@m
  return w
 def solve(self,p,side,target,orientation):
  cl,up,fo,ha=['Bip01 '+side+' '+n for n in ('Clavicle','UpperArm','Forearm','Hand')]
  w=self.world(p);shoulder,old_elbow,old_hand=[w[n][:3,3]for n in(up,fo,ha)]
  direction=unit(target-shoulder);distance=np.linalg.norm(target-shoulder)
  l1,l2=np.linalg.norm(old_elbow-shoulder),np.linalg.norm(old_hand-old_elbow)
  assert abs(l1-l2)+.1<distance<l1+l2-.1,(side,distance,l1,l2)
  pole=align(old_hand-shoulder,target-shoulder).apply(old_elbow-shoulder)
  pole=unit(pole-direction*(pole@direction));along=(l1*l1-l2*l2+distance*distance)/(2*distance)
  elbow=shoulder+direction*along+pole*math.sqrt(l1*l1-along*along)
  qu=align(old_elbow-shoulder,elbow-shoulder)*rot(w[up])
  qf=align(old_hand-old_elbow,target-elbow)*rot(w[fo])
  out=dict(p)
  for n,q in [(up,rot(w[cl]).inv()*qu),(fo,qu.inv()*qf),(ha,qf.inv()*orientation)]:out[n]=(p[n][0],q.as_quat(),p[n][2])
  error=np.linalg.norm(self.world(out)[ha][:3,3]-target)
  assert error<1e-6,(side,error,distance,l1,l2,[p[n][2]for n in p if abs(p[n][2]-1)>1e-7])
  return out
 def encode(self,samples,ts,d):
  qs=np.array([p[1]for p in samples])
  for i in range(1,len(qs)):
   if qs[i-1]@qs[i]<0:qs[i]*=-1
  d.num_rotation_keys=len(ts);d.rotation_type=1;d.quaternion_keys.update_size()
  for k,t,q in zip(d.quaternion_keys,ts,qs):k.time=t;k.value.x,k.value.y,k.value.z,k.value.w=map(float,q)
  # Keep original position/scale keys byte-for-byte; only rotations change.
  return d

class Reference:
 def __init__(self,m,file,group):
  self.m=m;self.path=m.root/'source/animation_reference/a43'/file;d=m.h.read(self.path);cs=m.h.tracks(d);g=groups(events(d))[group]
  self.lo,self.hi=g.get('loop start',g['start']),g.get('loop stop',g['stop'])
  positions=[];camera_axes=None
  for i in range(96):
   w=m.world(m.pose(cs,self.lo+(self.hi-self.lo)*i/96));rel=np.linalg.inv(w['Bip01 Head'])@w['Bip01 R Hand']
   if camera_axes is None:camera_axes=rot(w['Bip01 Head']).as_matrix()
   positions.append(camera_axes@rel[:3,3])
  self.c=np.fft.rfft(np.array(positions),axis=0)/96
  raw=np.array([self.raw(i/256)for i in range(256)]);self.scale=1/max(np.linalg.norm(raw,axis=1));assert self.scale<100
 def raw(self,u):return sum((2*np.real(self.c[k]*np.exp(2j*np.pi*k*u))for k in range(1,5)),np.zeros(3))
 def value(self,u):return self.raw(u)*self.scale

class Clock:
 def __init__(self,ev,b):
  lo,hi=b.get('loop start',b['start']),b.get('loop stop',b['stop']);self.lo,self.hi=lo,hi
  contact=[t for t,raw in ev if lo-1e-5<=t<=hi+1e-5 and b'soundgen:'in raw.lower()]
  assert len(contact)>=2 and len(contact)%2==0,(b,contact)
  xs=np.array(contact);ys=np.arange(1,len(xs)+1)*.5;count=len(xs)/2;T=hi-lo
  self.f=PchipInterpolator(np.r_[xs-T,xs,xs+T],np.r_[ys-count,ys,ys+count]);self.origin=float(self.f(lo))
 def value(self,t):return float(self.f(t))-self.origin

def make(root,out):
 root=Path(root);out=Path(out);out.mkdir(parents=True,exist_ok=True);m=Math(root);h=m.h;folder=root/'client/Data Files/Animations'/VIEWS[0]
 for name in FILES:
  assert len({sha(root/'client/Data Files/Animations'/v/name)for v in VIEWS})==1,'profiles require separate authoring'
 refs={};report=[];inputs={}
 def ref(base,sneak):
  key=(base,sneak)
  if key not in refs:
   f='x2cSneakMovement.kf'if sneak else'x2cMovement.kf';refs[key]=Reference(m,f,base+'2c');inputs[str(refs[key].path.relative_to(root))]=sha(refs[key].path)
  return refs[key]
 for name in FILES:
  shield='shield'in name;sneak='sneak'in name;side='L'if shield else'R';hand='Bip01 '+side+' Hand';arm=['Bip01 '+side+' '+s for s in('UpperArm','Forearm','Hand')]
  data=h.read(folder/name);cs=h.tracks(data);old_ev=events(data);before={n:channel(data,c)for n,c in cs.items()}
  if shield:
   native_name='x1hSneakMovement.kf'if sneak else'x1hMovement.kf';native=h.read(folder/native_name);native_cs=h.tracks(native);native_ev=events(native);ng=groups(native_ev)
   mapping={g:'s55'+g[:-2]for g in ng};new_ev=[]
   for t,raw in native_ev:
    lines=[]
    for line in raw.decode().lower().splitlines():
     if ': 'in line:
      g,phase=line.split(': ',1)
      if g in mapping:lines.append(mapping[g]+': '+phase)
    if lines:new_ev.append((t,'\r\n'.join(lines).encode()))
   gs=groups(new_ev)
   # Preserve existing optional swim aliases without touching native swimming.
   if not sneak:
    sw=('s55swimforward','s55swimback','s55swimleft','s55swimright');start=24.;stop=27.2
    new_ev +=[(start,'\r\n'.join(g+': '+p for g in sw for p in('start','loop start')).encode()),(stop,'\r\n'.join(g+': '+p for g in sw for p in('loop stop','stop')).encode())]
    gs=groups(new_ev)
   idle_cs=h.tracks(h.read(folder/'x1hIdle.kf'));base_pose=m.pose({**idle_cs,**cs},0)
  else:
   native_cs=cs;native_ev=old_ev;new_ev=old_ev;gs=groups(old_ev)
   idle_cs=h.tracks(h.read(folder/'btw_solo_t_idle.kf'));base_pose=m.pose(idle_cs,0)
  assert set(gs)==set(groups(old_ev)),(name,set(gs)^set(groups(old_ev)))
  w=m.world(base_pose);ready_axes=rot(w['Bip01 Head']).as_matrix();ready=np.linalg.inv(w['Bip01 Head'])@w[hand]
  segments=[];seen=set()
  for g,b in gs.items():
   key=(b['start'],b['stop'])
   if key in seen:continue
   seen.add(key);base=g[3:]if shield else g.removesuffix('btwtr')
   if base.startswith('swim'):reference=ref('walkforward',False);amplitude=.30;clock=None
   else:reference=ref(base,sneak);amplitude=(.60 if 'run'in base else .42)if shield else(1.30 if 'run'in base else .60 if sneak else .85);clock=None if shield else Clock(native_ev,b)
   segments.append((g,b,reference,amplitude,clock))
  end=max(b['stop']for b in gs.values());anchors={float(np.float32(t))for t,_ in new_ev}
  ts=sorted({float(np.float32(t))for t in np.r_[np.arange(0,end,1/120),end]}|anchors)
  samples={n:[]for n in arm}
  for t in ts:
   segment=next((s for s in segments if s[1]['start']-1e-6<=t<=s[1]['stop']+1e-6),None)
   # Shield parent remains native. Only its left chain is baked; solo files
   # retain the original complete native body/unused-left tracks byte-for-byte.
   context_t=t if segment and not segment[0].startswith('s55swim')else 0.
   pose=m.pose(native_cs,context_t)
   if shield:
    lp=m.pose(cs,0)
    for n in cs:
     if n in pose:pose[n]=lp[n]
   else:
    for n in arm:pose[n]=(pose[n][0],base_pose[n][1],pose[n][2])
   delta=np.zeros(3);weight=0.
   if segment:
    g,b,r,amp,clock=segment;lo,hi=b.get('loop start',b['start']),b.get('loop stop',b['stop'])
    u=(t-lo)/(hi-lo)
    if 0<=u<=1:
     phase=u if shield else clock.value(t);weight=envelope(u);delta=r.value(phase)*amp*weight
     if shield:delta*=np.array([-1.,.45,.8])
   w=m.world(pose);head=w['Bip01 Head'];target=(head@np.r_[ready[:3,3]+ready_axes.T@delta,1])[:3]
   rotation=rot(head)*rot(ready)
   if not shield:rotation=R.from_rotvec(rot(head).apply(ready_axes.T@np.array([delta[2]*.003,delta[0]*.004,0.])))*rotation
   pose=m.solve(pose,side,target,rotation)
   for n in arm:
    if shield:
     # Generic DLL shield aliases serve1h and1s native clocks. Their loop
     # entries differ. Return ALL correction (including parent compensation)
     # to the same local ready pose at start,loop-start andloop-stop.
     tr,q,sc=pose[n];q=h.slerp(base_pose[n][1],q,weight);pose[n]=(tr,q,sc)
    samples[n].append(pose[n])
  for n in arm:cs[n].data=m.encode(samples[n],ts,cs[n].data)
  if shield:
   k=data.roots[0].extra_data;k.num_text_keys=len(new_ev);k.text_keys.update_size()
   for key,(t,raw)in zip(k.text_keys,new_ev):key.time=t;key.value=raw
   for c in cs.values():c.start_time=ts[0];c.stop_time=ts[-1]
  assert all(channel(data,c)==before[n]for n,c in cs.items()if n not in arm)
  stream=io.BytesIO();data.write(stream);p=out/name;p.write_bytes(stream.getvalue())
  after=h.read(p);assert set(h.tracks(after))==set(cs)
  if not shield:assert events(after)==old_ev
  inputs[str((folder/name).relative_to(root))]=sha(folder/name)
  report.append(dict(file=name,sha256=sha(p),bytes=p.stat().st_size,changed_joint_channels=arm,unchanged_channel_count=len(cs)-3,groups=groups(events(after)),profiles=VIEWS,base_ready_head_relative=ready.tolist(),segments=[dict(group=g,amplitude=a,clock='closed normalized native phase'if shield else'native footstep PCHIP',reference=str(r.path.relative_to(root)))for g,b,r,a,c in segments]))
  print('Authored',name,len(ts),'frames',flush=True)
 manifest=dict(revision='KF65',main_baseline='BTW_RC12_64_FULL.zip',main_sha256=MAIN_SHA,main_library_version=16,main_preserved=True,DLL_NIF_Lua_modified=False,inputs=inputs,files=report,scope='Only shield/solo-right movement and sneak movement; idle,attacks,raise,jump,draw/holster,carrier/finger data untouched',method='Native phase-aware closed motion; fixed-length arm IK, stable head-relative ready frame,4 source harmonics,quintic zero-velocity/acceleration loop envelope;120Hz quaternion keys',windows_gameplay_tested=False)
 (out/'KF65_MANIFEST.json').write_text(json.dumps(manifest,indent=2)+'\n')
 return manifest
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();make(a.root.resolve(),a.out.resolve())
