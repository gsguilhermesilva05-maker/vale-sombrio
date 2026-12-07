import os,time,traceback,json
import unreal
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
level.load_level('/Game/ValePixel/Maps/LV_ValeSombrio_Pixel')
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
state={'stage':0,'time':time.monotonic()};busy=False
def tick_impl(delta):
    world=editor.get_game_world();pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
    elapsed=time.monotonic()-state['time']
    if elapsed>40: raise RuntimeError('Timeout visual')
    if not pawn:return
    if state['stage']==0:
        pawn.set_actor_location(unreal.Vector(350,0,95),False,True)
        pawn.set_actor_rotation(unreal.Rotator(0,0,0),False)
        state['stage']=1;state['time']=time.monotonic()
    elif state['stage']==1 and elapsed>3:
        state['stage']=2;state['time']=time.monotonic()
        camera=pawn.get_component_by_class(unreal.CameraComponent)
        state['ortho_width']=camera.ortho_width
        state['actor_yaw']=pawn.get_actor_rotation().yaw
        state['camera_yaw']=camera.get_world_rotation().yaw
        state['sprite_scale']=pawn.get_component_by_class(unreal.PaperFlipbookComponent).get_relative_transform().scale3d.x
        unreal.AutomationLibrary.take_high_res_screenshot(1536,864,os.path.abspath(os.path.join(unreal.Paths.project_saved_dir(),'Screenshots','WindowsEditor','Vale_Pixel.png')))
    elif state['stage']==2 and elapsed>2:
        with open(os.path.join(unreal.Paths.project_saved_dir(),'Logs','CodexPixelVisual.json'),'w') as f:json.dump(state,f)
        unreal.unregister_slate_post_tick_callback(callback)
        level.editor_request_end_play();unreal.EditorPythonScripting.set_keep_python_script_alive(False)
def tick(delta):
    global busy
    if busy:return
    busy=True
    try:tick_impl(delta)
    except Exception:
        unreal.log_error(traceback.format_exc());unreal.unregister_slate_post_tick_callback(callback)
        level.editor_request_end_play();unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    finally:busy=False
callback=unreal.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
