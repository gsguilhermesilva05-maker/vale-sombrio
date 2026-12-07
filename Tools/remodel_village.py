import os,json,struct,unreal
root=unreal.Paths.project_dir();assets=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools()
base='/Game/ValePixel/Remodel';source='/Game/ValePixel/Maps/LV_ValeSombrio_Pixel';target='/Game/ValePixel/Maps/LV_VilaSombria_Renovada'
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sprites={};sizes={}
for name in ['Far','Village','Bridge']:
    filename=os.path.join(root,'Tools','VillageRemodelSource',name+'.png')
    with open(filename,'rb') as f:f.seek(16);sizes[name]=struct.unpack('!II',f.read(8))
    texture=assets.load_asset(base+'/Textures/T_'+name)
    if not texture:
        task=unreal.AssetImportTask();task.filename=filename;task.destination_path=base+'/Textures';task.destination_name='T_'+name
        task.automated=True;task.save=True;task.replace_existing=False;tools.import_asset_tasks([task])
        texture=assets.load_asset(base+'/Textures/T_'+name)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('filter',unreal.TextureFilter.TF_NEAREST)
    assets.save_loaded_asset(texture)
    sprite=assets.load_asset(base+'/Sprites/S_'+name)
    if not sprite:sprite=tools.create_asset('S_'+name,base+'/Sprites',unreal.PaperSprite,unreal.PaperSpriteFactory())
    unreal.ValePixelCharacter.initialize_pixel_sprite(sprite,texture)
    sprite.set_editor_property('pivot_mode',unreal.SpritePivotMode.CENTER_CENTER)
    assets.save_loaded_asset(sprite);sprites[name]=sprite
assert not assets.does_asset_exist(target),'Mapa renovado ja existe; nao sobrescrever.'
assert level.load_level(source)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
removed=[]
for actor in actors.get_all_level_actors():
    label=actor.get_actor_label()
    if isinstance(actor,unreal.PaperSpriteActor) or actor.get_class().get_name()=='ValePixelParallax' or (isinstance(actor,unreal.StaticMeshActor) and 'plataforma' in label.casefold()):
        removed.append(label);actors.destroy_actor(actor)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.load_class(None,'/Script/VilaSombria.ValePixelGameMode'))
decor=[]
def layer(name,kind,x,y,z,width,height,parallax=False,mirror=False):
    cls=unreal.load_class(None,'/Script/VilaSombria.ValePixelParallax') if parallax else unreal.PaperSpriteActor
    actor=actors.spawn_actor_from_class(cls,unreal.Vector(x,y,z))
    comp=actor.get_component_by_class(unreal.PaperSpriteComponent)
    comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    comp.set_sprite(sprites[kind]);comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    comp.set_cast_shadow(False)
    w,h=sizes[kind]
    actor.set_actor_scale3d(unreal.Vector((-1 if mirror else 1)*width/(w*4),1,height/(h*4)))
    actor.set_actor_label(name)
    actor.set_editor_property('tags',[unreal.Name('Far' if parallax else 'DecoracaoSemColisao')])
    decor.append(name)
    return actor
layer('VS Fundo catedral lua e cachoeiras','Far',100,-700,320,2880,960,True)
layer('VS Casas portal e escadaria inicial','Village',0,-180,276,1800,600)
layer('VS Distrito apos a ponte','Village',1900,-220,276,1800,600,mirror=True)
for x in [0,2048]:
    height=2048/3
    layer('VS Ponte de pedra '+str(x),'Bridge',x,-12,(80/724-.5)*height,2048,height)
all_actors=actors.get_all_level_actors()
floor=[a for a in all_actors if isinstance(a,unreal.StaticMeshActor) and ('chão' in a.get_actor_label().casefold() or 'chao' in a.get_actor_label().casefold())]
checkpoints=[a for a in all_actors if a.actor_has_tag('Checkpoint')]
exits=[a for a in all_actors if a.actor_has_tag('Exit')]
assert floor and checkpoints and exits
assert unreal.EditorLoadingAndSavingUtils.save_map(world,target)
report={'map':target,'original_preserved':assets.does_asset_exist(source),'decor_layers':decor,'old_decor_removed':len(removed),'solid_floor':len(floor),'checkpoints':len(checkpoints),'exits':len(exits),'sizes':sizes}
with open(os.path.join(root,'Saved','Logs','VillageRemodel.json'),'w') as f:json.dump(report,f,indent=2)
unreal.SystemLibrary.quit_editor()
