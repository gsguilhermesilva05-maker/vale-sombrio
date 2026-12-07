import os, struct
import unreal

PATH='/Game/ValePixel'
MAP=PATH+'/Maps/LV_ValeSombrio_Pixel'
assets=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sprites={}
for filename in sorted(os.listdir(os.path.join(unreal.Paths.project_dir(),'Tools','PixelSource'))):
    if not filename.endswith('.png'): continue
    name=filename[:-4]
    texture=assets.load_asset(PATH+'/Textures/'+name)
    if not texture:
        task=unreal.AssetImportTask()
        task.filename=os.path.join(unreal.Paths.project_dir(),'Tools','PixelSource',filename)
        task.destination_path=PATH+'/Textures';task.automated=True;task.save=True
        tools.import_asset_tasks([task]);texture=assets.load_asset(PATH+'/Textures/'+name)
    texture.set_editor_property('filter',unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    assets.save_loaded_asset(texture)
    sprite=assets.load_asset(PATH+'/Sprites/S_'+name)
    if not sprite:
        factory=unreal.PaperSpriteFactory()
        sprite=tools.create_asset('S_'+name,PATH+'/Sprites',unreal.PaperSprite,factory)
    with open(os.path.join(unreal.Paths.project_dir(),'Tools','PixelSource',filename),'rb') as source:
        source.seek(16); width,height=struct.unpack('!II',source.read(8))
    sprite.set_editor_property('source_texture',texture)
    sprite.set_editor_property('source_dimension',unreal.Vector2D(width,height))
    sprite.set_editor_property('pixels_per_unreal_unit',0.25)
    sprite.set_editor_property('default_material',unreal.load_asset('/Paper2D/MaskedUnlitSpriteMaterial'))
    unreal.ValePixelCharacter.initialize_pixel_sprite(sprite,texture)
    assets.save_loaded_asset(sprite);sprites[name]=sprite
for state,count,fps in [('Idle',4,5),('Walk',6,9),('Run',6,13),('Jump',2,5),('Fall',2,5),('Attack',5,12),('Enemy',4,7)]:
    book=assets.load_asset(PATH+'/Flipbooks/FB_'+state)
    if not book: book=tools.create_asset('FB_'+state,PATH+'/Flipbooks',unreal.PaperFlipbook,unreal.PaperFlipbookFactory())
    frames=[]
    for index in range(count):
        frame=unreal.PaperFlipbookKeyFrame();frame.set_editor_property('sprite',sprites[state+str(index)]);frame.set_editor_property('frame_run',1);frames.append(frame)
    book.set_editor_property('key_frames',frames);book.set_editor_property('frames_per_second',fps)
    assets.save_loaded_asset(book)

if assets.does_asset_exist(MAP):
    raise RuntimeError('Mapa pixel já existe: não será sobrescrito.')
if not level.new_level(MAP): raise RuntimeError('Falha ao criar mapa experimental.')
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.load_class(None,'/Script/VilaSombria.ValePixelGameMode'))

def sprite(name,kind,x,y,z,scale=1):
    obj=actors.spawn_actor_from_class(unreal.PaperSpriteActor,unreal.Vector(x,y,z))
    comp=obj.get_component_by_class(unreal.PaperSpriteComponent)
    comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    comp.set_sprite(sprites[kind]);comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    obj.set_actor_scale3d(unreal.Vector(scale,scale,scale));obj.set_actor_label(name);return obj

def box(name,x,z,w,h):
    obj=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(x,0,z))
    comp=obj.get_component_by_class(unreal.StaticMeshComponent)
    comp.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
    comp.set_collision_profile_name('BlockAll');obj.set_actor_scale3d(unreal.Vector(w/100,2,h/100))
    obj.set_actor_hidden_in_game(True);obj.set_actor_label(name);return obj

for kind,y in [('Far',-600),('Near',-400)]:
    obj=actors.spawn_actor_from_class(unreal.load_class(None,'/Script/VilaSombria.ValePixelParallax'),unreal.Vector(500,y,380))
    obj.get_component_by_class(unreal.PaperSpriteComponent).set_sprite(sprites[kind])
    obj.set_editor_property('tags',[unreal.Name(kind)]);obj.set_actor_label('Parallax '+kind)
for index,x in enumerate((-300,350,1050,1750,2400)):
    sprite('Casa gótica '+str(index),'House',x,-150,288)
for index,x in enumerate((-620,-40,900,1600,2650)):
    sprite('Árvore '+str(index),'Tree',x,-100,288)
for x in (0,1536,3072): sprite('Estrada de pedra','Ground',x,10,-64)
box('Colisão chão',1100,-40,3800,80)
for x,z in ((200,60),(1150,96),(1410,60)):
    sprite('Plataforma','Platform',x,5,z-32)
    box('Colisão plataforma',x,z-32,256,64)
sprite('Ruína do sino','Ruin',1950,-80,224)
for x in (-300,1000,1800):
    sprite('Lanterna','Lantern',x,35,128)
    light=actors.spawn_actor_from_class(unreal.PointLight,unreal.Vector(x,-35,210))
    light.set_editor_property('tags',[unreal.Name('Interactable')])
    light.get_component_by_class(unreal.PointLightComponent).set_light_color(unreal.LinearColor(r=1,g=.4,b=.1))
for name,tag,x in [('Checkpoint do sino','Checkpoint',1580),('Saída da vila','Exit',2580)]:
    obj=actors.spawn_actor_from_class(unreal.TriggerBox,unreal.Vector(x,0,110))
    obj.set_actor_scale3d(unreal.Vector(1.2,2,2));obj.set_editor_property('tags',[unreal.Name(tag)]);obj.set_actor_label(name)
actors.spawn_actor_from_class(unreal.PlayerStart,unreal.Vector(-500,0,95))
actors.spawn_actor_from_class(unreal.load_class(None,'/Script/VilaSombria.ValePixelEnemy'),unreal.Vector(700,-4,88))
if not level.save_current_level(): raise RuntimeError('Falha ao salvar mapa pixel.')
unreal.log('VALE_PIXEL_MAPA_SALVO: {} atores; sprites e flipbooks reais.'.format(len(actors.get_all_level_actors())))
