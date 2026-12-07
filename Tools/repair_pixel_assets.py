import os,json
import unreal
assets=unreal.EditorAssetLibrary
for path in assets.list_assets('/Game/ValePixel/Sprites',recursive=False):
    sprite=assets.load_asset(path)
    name=sprite.get_name()[2:]
    texture=assets.load_asset('/Game/ValePixel/Textures/'+name)
    unreal.ValePixelCharacter.initialize_pixel_sprite(sprite,texture)
    assets.save_loaded_asset(sprite)
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/ValePixel/Maps/LV_ValeSombrio_Pixel')
result=[]
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    position=actor.get_actor_location()
    if abs(position.x-1150)<1 and actor.get_actor_label().startswith(('Plataforma','Colisão plataforma')):
        position.z=64
        actor.set_actor_location(position,False,True)
    if isinstance(actor,unreal.PaperSpriteActor):
        label=actor.get_actor_label()
        position.y=abs(position.y) if label.startswith(('Estrada','Plataforma','Lanterna')) else -abs(position.y)
        actor.set_actor_location(position,False,True)
    elif actor.get_class().get_name()=='ValePixelParallax':
        position.y=-abs(position.y);actor.set_actor_location(position,False,True)
    component=actor.get_component_by_class(unreal.PaperSpriteComponent)
    if component:
        sprite=component.get_editor_property('source_sprite')
        if not sprite:
            label=actor.get_actor_label()
            for prefix,kind in [('Casa','House'),('Árvore','Tree'),('Estrada','Ground'),('Plataforma','Platform'),('Ruína','Ruin'),('Lanterna','Lantern')]:
                if label.startswith(prefix):
                    sprite=assets.load_asset('/Game/ValePixel/Sprites/S_'+kind)
                    break
        component.set_mobility(unreal.ComponentMobility.MOVABLE)
        component.set_sprite(None);component.set_sprite(sprite)
        origin,extent=actor.get_actor_bounds(False)
        result.append({'ator':actor.get_actor_label(),'extent':str(extent),'sprite':sprite.get_name() if sprite else None})
assert level.save_current_level()
with open(os.path.join(unreal.Paths.project_saved_dir(),'Logs','CodexPixelSprites.json'),'w') as f: json.dump(result,f,indent=2)
unreal.log('VALE_PIXEL_GEOMETRIA_OK: sprites reconstruídos; mapa salvo.')
