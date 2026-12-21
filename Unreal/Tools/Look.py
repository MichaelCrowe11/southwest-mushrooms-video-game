"""Offline look development with the game meshes. Run from the export directory."""
import bpy,math,numpy as np,sys,os
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.render.engine='CYCLES'
sc.cycles.samples=int(os.getenv('SAMPLES','5'))
sc.cycles.use_denoising=False
sc.cycles.max_bounces=2
sc.cycles.diffuse_bounces=1
sc.cycles.sample_clamp_indirect=1.6
sc.render.resolution_x=int(os.getenv('WIDTH','960'));sc.render.resolution_y=sc.render.resolution_x*9//16
sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG'
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - Medium High Contrast'
sc.view_settings.exposure=.04
world=bpy.data.worlds.new('Afternoon')
sc.world=world;world.use_nodes=True
bg=world.node_tree.nodes.get("Background")
bg.inputs[0].default_value=(.36,.57,1,1);bg.inputs[1].default_value=.61
mat=bpy.data.materials.new("Basin pigments");mat.use_nodes=True
nt=mat.node_tree;node=nt.nodes.new;link=nt.links.new
bsdf=nt.nodes.get('Principled BSDF')
bsdf.inputs['Roughness'].default_value=.62
bsdf.inputs['Specular IOR Level'].default_value=.22
tex=node('ShaderNodeTexImage');tex.image=bpy.data.images.load(os.path.abspath('Basin.png'))
vc=node('ShaderNodeVertexColor');vc.layer_name='Dye'
mix=node('ShaderNodeMixRGB');mix.blend_type='MULTIPLY';mix.inputs[0].default_value=1
link(tex.outputs[0],mix.inputs[1]);link(vc.outputs[0],mix.inputs[2]);link(mix.outputs[0],bsdf.inputs['Base Color'])
link(mix.outputs[0],bsdf.inputs['Emission Color']);link(vc.outputs[1],bsdf.inputs['Emission Strength'])
cache={}
def obj(name,p=(0,0,0),yaw=0,scale=1,parent=None):
 if name not in cache:
  with open(name+'.mesh','rb') as f:
   n,count=np.fromfile(f,'<i4',2);data=np.fromfile(f,'<f4',n*9).reshape(-1,9);ids=np.fromfile(f,'<i4',count)
  m=bpy.data.meshes.new(name);m.from_pydata((data[:,:3]*.01).tolist(),[],ids.reshape(-1,3).tolist());m.update()
  uv=m.uv_layers.new();coords=data[ids,3:5].copy();coords[:,1]=1-coords[:,1]
  uv.data.foreach_set("uv",coords.ravel())
  colors=m.color_attributes.new(name='Dye',type='FLOAT_COLOR',domain='POINT')
  rgba=data[:,5:9].copy();rgba[:,:3]=np.power(rgba[:,:3],2.2)
  colors.data.foreach_set('color',rgba.ravel())
  m.polygons.foreach_set("use_smooth",np.ones(count//3,dtype=bool))
  m.materials.append(mat);cache[name]=m
 o=bpy.data.objects.new(name,cache[name]);sc.collection.objects.link(o)
 o.location=Vector(p)*.01;o.rotation_euler.z=yaw;o.scale=(scale,)*3;o.parent=parent
 return o
view=os.getenv("VIEW","portrait")
regions={
 # Courier position, colour of skylight, rim and foreground lamps.
 "depths":((2020,260),(.09,.29,.77),(.17,.97,1.),(1.,.29,.67)),
 "canopy":((1450,114),(.69,.82,1.),(1.,.90,.52),(1.,.65,.31)),
 "kingdom":((1110,-82),(.32,.19,.38),(1.,.25,.08),(1.,.53,.24)),
 "network":((1200,-176),(.37,.13,.72),(1.,.58,.21),(.33,.56,1.))
}
if view in regions:
 obj(view.capitalize())
 sc.view_settings.exposure=.12 if view=="canopy" else .48
 mat.cycles.emission_sampling="NONE"
 sc.cycles.max_bounces=0
else:
 obj("Grotto" if view=="grotto" else "Basin")
sky=obj("Sky")
sky.hide_render=view=="grotto" or view in regions
sky.visible_shadow=False
sky.visible_diffuse=False
sky.visible_glossy=False
def runner(name,p,yaw,scale,lift):
 root=obj(name,p,yaw,scale)
 for side in (-1,1):
  foot=obj('Boot',(side*lift*.92,side*21,-49+max(0,side*lift*.37)),parent=root)
  foot.rotation_euler.y=side*lift*.012
  hand=obj('Right' if side>0 else 'Left',(-side*lift*1.27,side*52,-8+abs(lift)*.32),parent=root)
  hand.rotation_euler.y=side*lift*.023
 if name=='Courier':obj('Scarf',parent=root)
 return root
def lamp(loc,target,power,radius,color,sun=False):
 data=bpy.data.lights.new('Softbox',type='SUN' if sun else 'AREA');data.energy=power;data.color=color
 if sun:data.angle=.145
 else:data.shape='DISK';data.size=radius
 o=bpy.data.objects.new('Softbox',data);sc.collection.objects.link(o);o.location=loc
 o.rotation_euler=(Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
if view in regions:
 (x,y),skycolor,rim,fill=regions[view]
 bg.inputs[0].default_value=(*skycolor,1)
 bright=1.6 if view=="canopy" else 1.
 lamp((x*.01+2,4,5),(x*.01,0,1),1280*bright,3,rim)
 lamp((x*.01-3,-3,4),(x*.01,0,1),760*bright,4,fill)
 lamp((x*.01-1,1,5),(x*.01,0,1),450,4,(1,.86,.67))
 lamp((26,-5,5),(27,0,0),1700*bright,5,skycolor)
 lamp((36,3,7),(37,0,2),2600*bright,6,rim)
 if view!="depths":
  lamp((37,-10,22),(42,0,4),12000*bright,12,(1.,.79,.64))
  lamp((5,4,18),(15,0,4),13000*bright,14,skycolor)
elif view=='grotto':
 bg.inputs[0].default_value=(.046,.08,.25,1)
 lamp((7,2,5),(5,0,1),850,4,(.16,.83,1))
 lamp((3,-3,4),(5,0,1),440,4,(1,.56,.37))
 lamp((18,0,5),(15,0,1),1100,5,(.27,.52,1))
 lamp((31,0,4),(33,0,1),1380,4,(.99,.43,.13))
else:
 lamp((-4,5,5),(0,0,0),5,0,(1,.68,.4),True)
 off=41 if view=='falls' else 0
 lamp((2+off,-3,4),(off,0,1),350,4,(1,.84,.69))
 lamp((-4+off,-1,3),(off,0,1),220,3,(.49,.85,1))
cam=bpy.data.cameras.new('Scout');o=bpy.data.objects.new('Scout',cam);sc.collection.objects.link(o);sc.camera=o
if view in regions:
 runner('Courier',(x,y,69),.14,1,22)
 runner('Pip',(x+214,y-166,47),-.17,.68,-17)
 loc=(x*.01-6.04,y*.01-1.34,2.44);focus=(x*.01+2.7,y*.01+.84,2.68);cam.lens=19
 if view=="depths":
  for part in ("Moth","Lobe","Mirror"):obj(part,(2800,0,285))
  loc=(15.4,0.1,2.18);focus=(28,.2,2.78);cam.lens=24
  lamp((25,1,5),(28,0,3),480,3,(1,.68,.45))
elif view=='portrait':
 runner('Courier',(-48,0,69),-1.17,1,18)
 runner('Pip',(129,46,46),-1.95,.68,-9)
 loc=(1.42,-5.98,1.28);focus=(.04,.14,1.1);cam.lens=44
elif view in ['falls','grotto']:
 x,y=(4310,-550) if view=='falls' else (630,0)
 runner('Courier',(x,y,69),.15,1,18)
 runner('Pip',(x+164,y+169,47),-.4,.68,-12)
 loc=(x*.01-6.1,y*.01-.78,2.94);focus=(x*.01+2,y*.01,2.11);cam.lens=24
elif view=='wash':
 runner('Courier',(0,138,69),-1.57,1,16)
 obj('Cinderhorn',(0,-152,77))
 loc=(-6.2,1.9,2.26);focus=(0,0,1.15);cam.lens=36
else:
 runner('Courier',(0,0,69),0,1,-22)
 runner('Pip',(260,-247,46),-2.75,.68,9)
 loc=(-7.05,.09,4.0);focus=(0,0,1.55);cam.lens=22
o.location=loc;o.rotation_euler=(Vector(focus)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
cam.dof.use_dof=True;cam.dof.focus_distance=(Vector(focus)-Vector(loc)).length;cam.dof.aperture_fstop=1.8
sc.render.filepath=os.path.abspath(os.getenv('OUTPUT',view+'.png'))
bpy.ops.render.render(write_still=True)
