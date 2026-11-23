"""Independent serialized-FK and real TES3MP NIF-reader checks for KF65."""
from pathlib import Path
import argparse,hashlib,io,json,math,os,subprocess,sys
import numpy as np
from scipy.spatial.transform import Rotation as R
from refine_fp65 import Math,FILES,VIEWS,MAIN_SHA,events,groups,channel,rot,sha

def component(x,doc):
 b=io.BytesIO();x.write(b,doc);return b.getvalue()
def run(root,out,archive,report):
 root,out=Path(root),Path(out);assert sha(archive)==MAIN_SHA
 m=Math(root);h=m.h;folder=root/'client/Data Files/Animations'/VIEWS[0]
 rows=[];plots={}
 for name in FILES:
  shield='shield'in name;sneak='sneak'in name;side='L'if shield else'R';arm=['Bip01 '+side+' '+s for s in('UpperArm','Forearm','Hand')];hand='Bip01 '+side+' Hand'
  old=h.read(folder/name);new=h.read(out/name);a,b=h.tracks(old),h.tracks(new)
  assert new.version==0x04000002 and list(a)==list(b)
  assert all(channel(old,a[n])==channel(new,c)for n,c in b.items()if n not in arm)
  for n in arm:
   for component_name in('translations','scales'):
    assert component(getattr(a[n].data,component_name),old)==component(getattr(b[n].data,component_name),new),(name,n,component_name)
   q=np.array([h.quat(k)for k in b[n].data.quaternion_keys]);times=np.array([float(k.time)for k in b[n].data.quaternion_keys])
   assert np.all(np.diff(times)>0)and np.isfinite(q).all()and np.max(abs(np.linalg.norm(q,axis=1)-1))<1e-6
   assert np.min(np.sum(q[:-1]*q[1:],axis=1))>0.9998,(name,n,'rotation jump')
   assert b[n].flags==a[n].flags and b[n].frequency==a[n].frequency and b[n].phase==a[n].phase
  assert set(groups(events(old)))==set(groups(events(new)))
  if not shield:assert events(old)==events(new),'native footsteps/timings changed'
  else:assert all(b'soundgen:'not in raw.lower()for _,raw in events(new))
  idle=h.tracks(h.read(folder/('x1hIdle.kf'if shield else'btw_solo_t_idle.kf')))
  neutral=m.world(m.pose({**idle,**a}if shield else idle,0))
  # Supplied Head local axes are rotated relative to the engine camera axes.
  # Calibrate them from the unchanged neutral rig instead of calling localX
  # screen-right or localY forward. Length/seam norms are rotation invariant.
  camera_axes=rot(neutral['Bip01 Head']).as_matrix()
  neutral_normal=rot(neutral['Shield Bone']).as_matrix()[:,2]if shield else None
  ng=groups(events(new));og=groups(events(old));families=[];done=set()
  native_name=('x1hSneakMovement.kf'if sneak else'x1hMovement.kf')if shield else name
  body=h.tracks(h.read(folder/native_name));native_g=groups(events(h.read(folder/native_name)))
  def pose(controllers,t,body_time=None,parent=body):
   if shield:
    p=m.pose(parent,t if body_time is None else body_time);lp=m.pose(controllers,t)
    for n in controllers:
     if n in p:p[n]=lp[n]
   else:p=m.pose(controllers,t)
   return p
  def relative(controllers,t,body_time=None,parent=body):
   w=m.world(pose(controllers,t,body_time,parent));return np.linalg.inv(w['Bip01 Head'])@w[hand],np.linalg.inv(w['Bip01 Head'])@w['Shield Bone'if shield else'Weapon Bone']
  for g,bounds in ng.items():
   ident=(bounds['start'],bounds['stop'])
   if ident in done:continue
   done.add(ident);lo,hi=bounds.get('loop start',bounds['start']),bounds.get('loop stop',bounds['stop']);dt=1/480
   # Real native getInfo/Animation::reset phase mapping. In particular, a1h
   # gait loops back to .077 of its full range, not zero. The old shield
   # normalized that into an unrelated0..3.2 left-arm slice.
   base=g[3:]if shield else g.removesuffix('btwtr')
   if shield and not base.startswith('swim'):
    native_bounds=native_g[base+'1h'];nlo=native_bounds.get('loop start',native_bounds['start']);nhi=native_bounds.get('loop stop',native_bounds['stop'])
   else:native_bounds=bounds;nlo,nhi=lo,hi
   def alias_time(phase,bounds):return bounds['start']+(bounds['stop']-bounds['start'])*phase
   p0=(nlo-native_bounds['start'])/(native_bounds['stop']-native_bounds['start']);p1=(nhi-native_bounds['start'])/(native_bounds['stop']-native_bounds['start'])
   old_lo,old_hi=alias_time(p0,og[g]),alias_time(p1,og[g])
   old_first=relative(a,old_lo,nlo)[0];old_last=relative(a,old_hi,nhi)[0]
   first,carrier_first=relative(b,lo,nlo);last,carrier_last=relative(b,hi,nhi)
   jump=float(np.linalg.norm(last[:3,3]-first[:3,3]));old_jump=float(np.linalg.norm(old_last[:3,3]-old_first[:3,3]));inherited_jump=0.;own_jump=jump
   if shield:
    inherited_jump=float(np.linalg.norm(relative(a,0,nhi)[0][:3,3]-relative(a,0,nlo)[0][:3,3]))
    own_jump=float(np.linalg.norm(relative(b,hi,nlo)[0][:3,3]-relative(b,lo,nlo)[0][:3,3]))
    assert own_jump<.0001 and jump<=inherited_jump+.0002,(name,g,'added loop seam',own_jump,jump,inherited_jump)
   else:assert jump<.002,(name,g,'loop seam',jump)
   prev=relative(b,hi-dt,nhi-dt)[0];after=relative(b,lo+dt,nlo+dt)[0]
   velocity_vector=(last[:3,3]-prev[:3,3])/dt-(after[:3,3]-first[:3,3])/dt
   velocity_gap=float(np.linalg.norm(velocity_vector));parent_gap=0.;overlay_gap=velocity_gap
   if shield:
    rest_first=relative(a,0,nlo)[0];rest_last=relative(a,0,nhi)[0]
    rest_prev=relative(a,0,nhi-dt)[0];rest_after=relative(a,0,nlo+dt)[0]
    inherited=(rest_last[:3,3]-rest_prev[:3,3])/dt-(rest_after[:3,3]-rest_first[:3,3])/dt
    parent_gap=float(np.linalg.norm(inherited));overlay_gap=float(np.linalg.norm(velocity_vector-inherited))
    assert overlay_gap<.02,(name,g,'new overlay derivative',overlay_gap)
   else:assert velocity_gap<.10,(name,g,'loop derivative',velocity_gap)
   values=[];normals=[]
   for u in np.linspace(0,1,97):
    t=lo+(hi-lo)*u;native_t=nlo+(nhi-nlo)*u;rel,carrier=relative(b,t,native_t);values.append(camera_axes@rel[:3,3]);normals.append(camera_axes@rot(carrier).as_matrix()[:,2])
   values=np.array(values);normals=np.array(normals);excursion=float(np.max(np.linalg.norm(values-values[0],axis=1)))
   assert excursion>(.10 if shield else .35),(name,g,'movement amplitude',excursion)
   if shield:
    assert values[:,0].max()<-10 and values[:,1].min()>12 and normals[:,1].min()>.35,(name,g,values.min(0),normals[:,1].min())
    assert np.max(np.linalg.norm(normals-neutral_normal,axis=1))<.03,(name,g,'shield orientation changed')
   else:assert values[:,0].min()>14 and values[:,1].min()>27,(name,g,'weapon crosses screen centre',values.min(0))
   families.append(dict(group=g,loop_jump=jump,old_loop_jump=old_jump,inherited_body_seam=inherited_jump,overlay_seam=own_jump,velocity_gap=velocity_gap,inherited_body_velocity_gap=parent_gap,overlay_velocity_gap=overlay_gap,hand_excursion=excursion,head_relative_bounds=[values.min(0).tolist(),values.max(0).tolist()]))
   if len(families)==1:plots[name]=values-values[0]
  # Also exercise the generic shield alias on native1s clocks: no lead-in,
  # different duration, same DLL alias. This used to magnify the restart.
  shortblade=[]
  if shield:
   fn='xDaggerSneakMovement.kf'if sneak else'xDaggerMovement.kf';dc=h.tracks(h.read(folder/fn));dg=groups(events(h.read(folder/fn)))
   for g,db in dg.items():
    base=g.removesuffix('1s');alias='s55'+base
    if alias not in ng:continue
    ab=ng[alias];dl,dh=db.get('loop start',db['start']),db.get('loop stop',db['stop']);p0=(dl-db['start'])/(db['stop']-db['start']);p1=(dh-db['start'])/(db['stop']-db['start'])
    aa,bb=alias_time(p0,ab),alias_time(p1,ab)
    first=relative(b,aa,dl,dc)[0];last=relative(b,bb,dh,dc)[0];jump=float(np.linalg.norm(last[:3,3]-first[:3,3]))
    old_aa,old_bb=alias_time(p0,og[alias]),alias_time(p1,og[alias])
    old_first=relative(a,old_aa,dl,dc)[0];old_last=relative(a,old_bb,dh,dc)[0]
    old_jump=float(np.linalg.norm(old_last[:3,3]-old_first[:3,3]))
    # Native1s torso/head channels have their own small seam. They are outside
    # these left-arm KFs. Assert that the new overlay adds no seam of its own
    # and does not magnify the pre-existing native body discontinuity.
    fixed_first=relative(b,aa,dl,dc)[0];fixed_last=relative(b,bb,dl,dc)[0]
    own_jump=float(np.linalg.norm(fixed_last[:3,3]-fixed_first[:3,3]))
    assert own_jump<.002 and jump<=old_jump+.002,(name,g,jump,old_jump,own_jump)
    shortblade.append(dict(group=g,loop_jump_with_native_body=jump,old_loop_jump_with_native_body=old_jump,new_overlay_seam=own_jump))
  rows.append(dict(file=name,sha256=sha(out/name),families=families,native_shortblade_clock=shortblade,changed_joint_channels=arm,all_other_channel_bytes_unchanged=True,all_position_scale_keys_unchanged=True,native_events_unchanged=not shield))
  print('PASS serialized FK',name,'max seam',max(x['loop_jump']for x in families),'max velocity gap',max(x['velocity_gap']for x in families),flush=True)
 # Native parser validation is deliberately independent of PyFFI serialization.
 sys.path.insert(0,str(root/'tools'));from native_nif60 import native_tool
 exe,env=native_tool();p=subprocess.run([str(exe),*[str(out/n)for n in FILES]],env=env,capture_output=True,text=True,check=True)
 assert p.stdout.count('NiSequenceStreamHelper')==4 and p.stdout.count('GEOMETRIES 0')==4
 assert sha(archive)==MAIN_SHA,'main archive changed'
 manifest=json.loads((out/'KF65_MANIFEST.json').read_text())
 for name,expected in manifest['inputs'].items():assert sha(root/name)==expected,name
 report_data=dict(status='PASS',revision='KF65',main_archive_sha256=MAIN_SHA,main_archive_unchanged=True,DLL_NIF_Lua_modified=False,canonical_files=4,install_targets=12,rig_folders=VIEWS,native_NIF_reader='Unmodified TES3MP0.8.1 components/nif,4 files accepted',files=rows,limits='Serialized kinematics and native NIF parsing; no live Windows/TES3MP gameplay verification.')
 Path(report).write_text(json.dumps(report_data,indent=2)+'\n')
 # Offline geometry QA only; this is not a screenshot of the game.
 import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
 fig,ax=plt.subplots(2,2,figsize=(10,6),constrained_layout=True)
 for a,(name,v)in zip(ax.flat,plots.items()):
  for i,label in enumerate(('X','Y','Z')):a.plot(np.linspace(0,1,len(v)),v[:,i],label=label)
  a.set_title(name,fontsize=9);a.set_xlabel('Native loop phase');a.set_ylabel('Hand offset, game units');a.legend(fontsize=7);a.grid(alpha=.2)
 fig.suptitle('KF65 offline FK: closed loops and stable stance',fontsize=12);fig.savefig(Path(report).with_suffix('.png'),dpi=140);plt.close(fig)
 print('PASS actual native parser,4 canonical files/12 install targets; main archive and all source inputs unchanged',flush=True)
 return report_data
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--archive',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();run(a.root.resolve(),a.out.resolve(),a.archive.resolve(),a.report.resolve())
