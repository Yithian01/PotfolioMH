import unreal as u, random, math, traceback
from collections import Counter
from pathlib import Path
D=Path(__file__).parent
MAP='/Game/Maps/Act_1/L_Act1_BloodMoor'
A='/Game/Maps/Act_1/Assets'
F=A+'/Forage'
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
E=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
def plants():
 return [c for a in E.get_all_level_actors() if isinstance(a,u.InstancedFoliageActor) for c in a.get_components_by_class(u.InstancedStaticMeshComponent) if c.static_mesh]
def counts():
 out=Counter()
 for c in plants():out[c.static_mesh.get_path_name()]+=c.get_instance_count()
 return out
def onroad(x,y,path,width):
 for (a,b),(c,d) in zip(path,path[1:]):
  t=max(0,min(1,((x-a)*(c-a)+(y-b)*(d-b))/((c-a)**2+(d-b)**2)))
  if math.hypot(x-a-t*(c-a),y-b-t*(d-b))<width:return True
 return False
def build():
 assert world.get_path_name()==MAP+'.L_Act1_BloodMoor'
 before=counts();old=u.load_asset(A+'/FT_Grass');key=u.load_asset(A+'/SM_MoorGrass').get_path_name()
 assert old.get_editor_property('mesh').get_path_name()==key and before[key]>0,before
 for c in plants():
  if c.get_instance_count() and c.static_mesh.get_path_name()!=key:assert c.static_mesh.get_name()=='SM_CaveRock_01',c.static_mesh
 rockxy=[]
 for c in plants():
  if c.static_mesh.get_name()=='SM_CaveRock_01':
   for i in range(c.get_instance_count()):
    q=c.get_instance_transform(i,world_space=True).translation;rockxy.append((q.x/100,q.y/100))
 conf=[('Grass_01',6800,9000),('Grass_05',6800,9000),('Bush_03',9000,12500)]
 trees={};transforms={n:[] for n,_,_ in conf}
 for name,near,far in conf:
  ftpath=F+'/FT_'+name
  ft=u.load_asset(ftpath) if u.EditorAssetLibrary.does_asset_exist(ftpath) else u.AssetToolsHelpers.get_asset_tools().create_asset('FT_'+name,F,u.load_class(None,'/Script/Foliage.FoliageType_InstancedStaticMesh'),u.new_object(u.load_class(None,'/Script/FoliageEdit.FoliageType_InstancedStaticMeshFactory')))
  mesh=u.load_asset(F+'/Meshes/SM_'+name);assert mesh
  ft.set_editor_property('mesh',mesh);interval=ft.get_editor_property('cull_distance');interval.set_editor_property('min',near);interval.set_editor_property('max',far);ft.set_editor_property('cull_distance',interval)
  ft.set_editor_property('cast_shadow',False);ft.set_editor_property('world_position_offset_disable_distance',3500 if name.startswith('Grass') else 5000)
  assert u.EditorAssetLibrary.save_loaded_asset(ft);trees[name]=ft
 main=[(40,172),(64,172),(92,158),(126,132),(170,140),(208,126),(224,120),(252,111)]
 side=[(126,132),(141,100),(160,70)]
 actors=E.get_all_level_actors();ignore=[a for a in actors if not isinstance(a,u.LandscapeProxy)]
 r=random.Random(9351);cells={};centres=[]
 def allowed(x,y,bush):
  if not(8<x<244 and 24<y<220) or ((x-127)/118)**2+((y-122)/98)**2>1:return False
  if x<68 and x>11 and 150.5<y<193.5:return False
  if math.hypot(x-160,y-70)<(11 if bush else 7) or any(math.hypot(x-a,y-b)<2.2 for a,b in rockxy):return False
  if onroad(x,y,main,6 if bush else 4.0) or onroad(x,y,side,5 if bush else 3.0):return False
  for a,b,rr in [(84,148,8),(118,155,9),(170,118,12)]:
   if math.hypot(x-a,y-b)<(rr+1 if bush else rr*.63):return False
  return True
 def place(name,x,y):
  bush=name=='Bush_03'
  if not allowed(x,y,bush):return False
  k=(int(x//2),int(y//2))
  for i in range(k[0]-1,k[0]+2):
   for j in range(k[1]-1,k[1]+2):
    for px,py,b in cells.get((i,j),[]):
     if math.hypot(x-px,y-py)<(1.75 if b or bush else .88):return False
  hit=u.SystemLibrary.line_trace_single(world,u.Vector(x*100,y*100,1800),u.Vector(x*100,y*100,-200),u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,ignore,u.DrawDebugTrace.NONE,True)
  if not hit or not hit.to_tuple()[0]:return False
  z=hit.to_tuple()[5].z;sc=r.uniform(.63,.94) if bush else r.uniform(.66,1.08)
  transforms[name].append(u.Transform(location=[100*x,100*y,z-1.5],rotation=[0,0,r.uniform(-180,180)],scale=[sc,sc,sc*r.uniform(.88,1.04)]))
  cells.setdefault(k,[]).append((x,y,bush));return True
 for _ in range(20000):
  if len(centres)>=330:break
  x,y=r.uniform(10,243),r.uniform(25,218)
  if not allowed(x,y,False) or any(math.hypot(x-a,y-b)<6.0 for a,b in centres):continue
  centres.append((x,y));primary=r.choice(['Grass_01','Grass_05'])
  for i in range(r.randint(8,13)):
   angle=r.random()*math.tau;radius=3.6*math.sqrt(r.random())
   place(primary if r.random()<.79 else ('Grass_05' if primary=='Grass_01' else 'Grass_01'),x+radius*math.cos(angle),y+radius*.8*math.sin(angle))
  if len(transforms['Bush_03'])<60 and r.random()<.31:place('Bush_03',x+3.3,y-2.3)
 assert len(centres)==330 and all(len(ts)>20 for ts in transforms.values())
 assert sum(map(len,transforms.values())) < 3300
 # Add and verify each replacement type before removing the original grass.
 for n,ts in transforms.items():u.InstancedFoliageActor.add_instances(world,trees[n],ts)
 mid=counts()
 for n,ts in transforms.items():assert mid[trees[n].get_editor_property('mesh').get_path_name()]==len(ts)
 u.InstancedFoliageActor.remove_all_instances(world,old)
 after=counts();assert not after[key]
 for k,v in before.items():
  if k!=key:assert after[k]==v
 assert L.save_current_level()
 (D/'PlacementCheck.txt').write_text('BEFORE '+str(before)+'\nAFTER '+str(after)+'\nCLUSTERS '+str(len(centres)),encoding='utf8')
try:build()
except:(D/'PlacementError.txt').write_text(traceback.format_exc(),encoding='utf8');raise
