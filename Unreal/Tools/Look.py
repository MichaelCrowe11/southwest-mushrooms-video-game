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
obj("Basin")
sky=obj("Sky")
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
lamp((-4,5,5),(0,0,0),6,0,(1,.65,.335),True)
lamp((2,-3,4),(0,0,1),495,4,(1,.84,.69))
lamp((-4,-1,3),(0,0,1),180,3,(.49,.85,1))
view=os.getenv('VIEW','portrait')
if view!='portrait':lamp((-4,1,5),(0,0,1),820,5,(1,.78,.55))
cam=bpy.data.cameras.new('Scout');o=bpy.data.objects.new('Scout',cam);sc.collection.objects.link(o);sc.camera=o
if view=='portrait':
 runner('Courier',(-48,0,69),-1.17,1,18)
 runner('Pip',(129,46,46),-1.95,.68,-9)
 loc=(1.42,-5.98,1.28);focus=(.04,.14,1.1);cam.lens=44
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
