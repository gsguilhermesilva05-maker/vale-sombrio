import os,json,unreal
root=unreal.Paths.project_dir();level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert level.load_level('/Game/ValePixel/Maps/LV_VilaSombria_Renovada')
report=[]
for actor in actors.get_all_level_actors():
    label=actor.get_actor_label()
    if not label.startswith('VS '):continue
    comp=actor.get_component_by_class(unreal.PaperSpriteComponent)
    previous=comp.get_editor_property('source_sprite')
    kind='Far' if label.startswith('VS Fundo') else 'Bridge' if label.startswith('VS Ponte') else 'Village'
    sprite=unreal.EditorAssetLibrary.load_asset('/Game/ValePixel/Remodel/Sprites/S_'+kind)
    assert sprite
    comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    comp.set_sprite(None);comp.set_sprite(sprite)
    comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    origin,extent=actor.get_actor_bounds(False)
    assert extent.x>100 and extent.z>100
    report.append({'label':label,'previous_sprite':previous.get_name() if previous else None,'sprite':sprite.get_name(),'extent':str(extent)})
assert len(report)==5 and level.save_current_level()
with open(os.path.join(root,'Saved','Logs','VillageSpriteRepair.json'),'w') as f:json.dump(report,f,indent=2)
unreal.SystemLibrary.quit_editor()
