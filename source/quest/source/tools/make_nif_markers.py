"""Build TES3 4.0.0.2 billboard meshes with external TGA, plus map PNGs.
No collision, controller, spell, script, NPC or network reference is created.
"""
from pathlib import Path
import inspect, math, time
if not hasattr(inspect, 'getargspec'): inspect.getargspec=inspect.getfullargspec
if not hasattr(time, 'clock'): time.clock=time.perf_counter
# NIF4 stores UV-set count as uint16. PyFFI2.2.3's duplicate XML member
# otherwise becomes a Byte: its own reader accepts it, TES3MP does not.
from pyffi.formats.nif import NifFormat as N
from pyffi.object_models.common import UShort

ACTOR_LOWER = 10
OBJECT_LOWER = 8

for _name in dir(N):
    _cls=getattr(N,_name)
    if isinstance(_cls,type) and issubclass(_cls,N.NiGeometryData):
        _original=_cls.__init__
        def _init(self,*args,_init=_original,**kwargs):
            _init(self,*args,**kwargs);self._num_uv_sets_value_=UShort()
        _cls.__init__=_init


def identity(node):
    node.scale=1.0
    node.rotation.m_11=node.rotation.m_22=node.rotation.m_33=1.0

def build(root):
    root=Path(root); meshes=root/'client/Data Files/meshes/btwquest'
    textures=root/'client/Data Files/textures/btwquest'
    meshes.mkdir(parents=True,exist_ok=True); textures.mkdir(parents=True,exist_ok=True)
    result=[]
    for name, color, kind in [('giver_hint',(210,210,210,255),'?'),
                             ('giver_available',(255,205,64,255),'!'),
                             ('giver_active',(92,235,255,255),'?'),
                             ('quest_item',(114,194,255,255),'diamond')]:
        # RC77: preserve the supplied art exactly; rebuilding meshes must not
        # silently regenerate the retired geometric icons.
        templates=Path(__file__).resolve().parents[2]/'client/Data Files/textures/btwquest'
        for ext in ('.png','.tga'):
            (textures/(name+ext)).write_bytes((templates/(name+ext)).read_bytes())
        variants=[('',160.0),('_object',56.0)]
        variants += [('_h%d'%v,float(v)) for v in (224,320,448,640,896,1792)]
        if name=='quest_item':variants += [('_object_h%d'%v,float(v)) for v in (112,224,448,896,1792,3584,7168)]
        for suffix,height in variants:
            display_height=height-(OBJECT_LOWER if suffix.startswith('_object') else ACTOR_LOWER)
            data=N.Data(version=0x04000002)
            base=N.NiNode();base.name=b'BTWQuestLocalMarker';base.flags=14;identity(base)
            billboard=N.NiBillboardNode();billboard.name=b'BTWQuestBillboard';billboard.flags=14
            identity(billboard);billboard.translation.z=display_height
            base.num_children=1;base.children.update_size();base.children[0]=billboard
            shape=N.NiTriShape();shape.name=b'BTWQuestGlyph';shape.flags=14;identity(shape)
            billboard.num_children=1;billboard.children.update_size();billboard.children[0]=shape
            geo=N.NiTriShapeData();shape.data=geo
            geo.num_vertices=4;geo.has_vertices=True;geo.vertices.update_size()
            # TES3MP NifOsg::BillboardCallback clears the model-view rotation.
            # Its screen plane is X/Y (X/Z would collapse to an invisible line).
            for v,xyz in zip(geo.vertices,[(-10,0,0),(10,0,0),(10,26,0),(-10,26,0)]):
                v.x,v.y,v.z=xyz
            geo.center.y=13;geo.radius=math.sqrt(269)
            geo.num_uv_sets=1;geo.has_uv=True;geo.uv_sets.update_size()
            for uv,xy in zip(geo.uv_sets[0],[(0,1),(1,1),(1,0),(0,0)]):uv.u,uv.v=xy
            geo.num_triangles=4;geo.num_triangle_points=12;geo.triangles.update_size()
            for tri,ix in zip(geo.triangles,[(0,1,2),(0,2,3),(2,1,0),(3,2,0)]):
                tri.v_1,tri.v_2,tri.v_3=ix
            mat=N.NiMaterialProperty();mat.name=b'BTWQuestEmissive';mat.flags=1;mat.alpha=1
            for c in (mat.ambient_color,mat.diffuse_color,mat.emissive_color):
                c.r,c.g,c.b=(.2,1.,.2) if name in ('giver_active','quest_item') else (1.,1.,1.)
            tex=N.NiTexturingProperty();tex.flags=1;tex.apply_mode=2;tex.texture_count=7
            tex.has_base_texture=True;src=N.NiSourceTexture();src.use_external=1
            src.file_name=('textures\\btwquest\\'+name+'.tga').encode('ascii');src.is_static=1
            tex.base_texture.source=src;tex.base_texture.clamp_mode=3;tex.base_texture.filter_mode=2
            alpha=N.NiAlphaProperty();alpha.flags=4845;alpha.threshold=32
            shape.num_properties=3;shape.properties.update_size()
            for n,p in enumerate([mat,tex,alpha]):shape.properties[n]=p
            data.roots=[base];out=meshes/(name+suffix+'.nif')
            with out.open('wb') as f:data.write(f)
            check=N.Data()
            with out.open('rb') as f:check.read(f)
            assert check.version==0x04000002
            blocks=list(check.get_global_iterator())
            billboards=[b for b in blocks if isinstance(b,N.NiBillboardNode)]
            assert len(billboards)==1 and billboards[0].translation.z==display_height
            assert not any(isinstance(b,N.NiTimeController) for b in blocks)
            parsed=next(b for b in blocks if isinstance(b,N.NiTriShapeData))
            assert all(v.z==0 for v in parsed.vertices)
            assert (parsed.vertices[1].x-parsed.vertices[0].x)*(parsed.vertices[2].y-parsed.vertices[0].y)!=0
            sources=[b for b in blocks if isinstance(b,N.NiSourceTexture)]
            assert len(sources)==1 and sources[0].use_external
            result.append({'mesh':out.name,'vertices':4,'triangles':4,'height':display_height,'texture':name+'.tga'})
    (textures/"objective.png").write_bytes((Path(__file__).resolve().parents[2]/"client/Data Files/textures/btwquest/objective.png").read_bytes())
    import json
    (root/'validation/nif_074.json').write_text(json.dumps(result,indent=2)+'\n')
    print('PASS:',len(result),'TES3 4.0.0.2 NIFs round-trip; all textures external')

if __name__=='__main__':build(Path(__file__).resolve().parents[2])
