import os,json,unreal
root=unreal.Paths.project_dir();level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert level.load_level('/Game/ValePixel/Maps/LV_VilaSombria_Renovada')
report=[]
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if not actor.get_actor_label().startswith('VS '):continue
    comp=actor.get_component_by_class(unreal.PaperSpriteComponent)
    sprite=comp.get_editor_property('source_sprite');assert sprite
    origin,extent=actor.get_actor_bounds(False)
    report.append({'name':actor.get_actor_label(),'sprite':sprite.get_name(),'position':str(actor.get_actor_location()),'bounds':str(extent)})
assert len(report)==5
with open(os.path.join(root,'Saved','Logs','VillageVisualLayers.json'),'w') as f:json.dump(report,f,indent=2)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
state={'captured':False}
def tick(delta):
    w=editor.get_game_world()
    if not w:return
    t=unreal.GameplayStatics.get_time_seconds(w)
    if t>2 and not state['captured']:
        unreal.AutomationLibrary.take_high_res_screenshot(1920,1080,os.path.join(root,'Saved','Logs','VillageFinal1080.png'))
        state['captured']=True
    if t>3:
        unreal.unregister_slate_post_tick_callback(handle);level.editor_request_end_play()
        unreal.EditorPythonScripting.set_keep_python_script_alive(False);unreal.SystemLibrary.quit_editor()
handle=unreal.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
