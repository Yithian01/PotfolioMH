import bpy as b,random,math
from mathutils import Vector
from pathlib import Path
D=Path(__file__).parent;r=random.Random(45)
def mat(n,col):
 m=b.data.materials.new(n);m.diffuse_color=(*col,1);return m
def start():b.ops.wm.read_factory_settings(use_empty=True)
def part(n,m):
 o=b.context.object;o.name=n;o.data.materials.append(m);return o
def cube(n,p,s,m):
 b.ops.mesh.primitive_cube_add(size=1,location=p);o=part(n,m);o.dimensions=s;return o
def cylinder(n,a,z,rad,m):
 v=Vector(z)-Vector(a);b.ops.mesh.primitive_cylinder_add(vertices=9,radius=rad,depth=v.length,location=(Vector(z)+Vector(a))/2);o=part(n,m);o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
def export(n):
 b.ops.object.select_all(action='SELECT');b.context.view_layer.objects.active=b.context.selected_objects[0];b.ops.object.join();o=b.context.object;b.context.scene.cursor.location=(0,0,0);b.ops.object.origin_set(type='ORIGIN_CURSOR');b.ops.object.transform_apply(location=True,rotation=True,scale=True);o.name=n
 b.ops.export_scene.fbx(filepath=str(D/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False)
start();wood=mat('WeatheredWood',(.19,.10,.044));iron=mat('Iron',(.065,.071,.062))
for i in range(9):cube('plank',(-.8+i*.2,0,.34),(.195,.89,.65),wood)
for i in range(9):
 a=i*math.pi/8
 if i==0:continue
 p=(i-.5)*math.pi/8
 o=cube('lid',(0,.44*math.cos(p),.65+.25*math.sin(p)),(1.8,.19,.07),wood);o.rotation_euler.x=math.atan2(.25*math.cos(p),-.44*math.sin(p))
for x in (-.65,.65):
 for y in (-.45,.45):cube('strap',(x,y,.36),(.12,.04,.68),iron)
 for i in range(10):
  def pos(j):return (x,.465*math.cos(j*math.pi/10),.65+.28*math.sin(j*math.pi/10))
  cylinder('band',pos(i),pos(i+1),.055,iron)
cube('lock',(0,-.48,.61),(.19,.065,.21),iron);export('SM_CampStash')
start();stone=mat('FireStone',(.19,.18,.16));log=mat('Charcoal',(.077,.046,.027));flame=mat('Ember',(.95,.23,.018))
for i in range(12):
 a=i*math.tau/12;b.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1,location=(1.05*math.cos(a),1.05*math.sin(a),.13));part('ring',stone).scale=(.31,.27,.22)
for i in range(9):
 a=i*math.tau/9;cylinder('wood',(.83*math.cos(a),.83*math.sin(a),.1),(-.16*math.cos(a),-.16*math.sin(a),.58),.105,log)
for i in range(12):
 x=r.uniform(-.35,.35);y=r.uniform(-.35,.35);h=r.uniform(.45,1.0);b.ops.mesh.primitive_cone_add(vertices=5,radius1=.16,depth=h,location=(x,y,.22+h/2));o=part('fire',flame);o.rotation_euler.y=r.uniform(-.3,.3)
export('SM_Campfire')
start();m=mat('MoorGrass',(.14,.15,.062));v=[];f=[]
for i in range(35):
 a=r.random()*math.tau;rad=r.random()*.50;x=rad*math.cos(a);y=rad*math.sin(a);ang=r.random()*math.tau;dx,dy=.025*math.cos(ang),.025*math.sin(ang);h=r.uniform(.22,.54);k=len(v)
 v.extend([(x-dx,y-dy,0),(x+dx,y+dy,0),(x+dx+rad*.16*math.cos(a),y+dy+rad*.16*math.sin(a),h*.55),(x-dx+rad*.16*math.cos(a),y-dy+rad*.16*math.sin(a),h*.55),(x+.16*math.cos(a),y+.16*math.sin(a),h)])
 f.extend([(k,k+1,k+2,k+3),(k+3,k+2,k+4)])
me=b.data.meshes.new('Tuft');me.from_pydata(v,[],f);o=b.data.objects.new('Tuft',me);b.context.collection.objects.link(o);me.materials.append(m);export('SM_MoorGrass')
