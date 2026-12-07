import os,json,time,traceback,unreal
root=unreal.Paths.project_dir()
report={'checks':{},'error':None}
for name in ['T_PulseEmpty','T_PulseFull','T_PulseHeart']:
    texture=unreal.EditorAssetLibrary.load_asset('/Game/ValeSombrio/UI/'+name)
    assert texture
    texture.set_editor_property('filter',unreal.TextureFilter.TF_NEAREST)
    unreal.EditorAssetLibrary.save_loaded_asset(texture,False)
    report['checks'][name]=texture.get_editor_property('filter')==unreal.TextureFilter.TF_NEAREST
    assert report['checks'][name]
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert level.load_level('/Game/ValePixel/Maps/LV_ValeSombrio_Pixel')
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
state={'phase':0,'since':0};busy=False
def check(k,v):
    report['checks'][k]=bool(v)
    assert v,k
def finish(error=None):
    report['error']=error
    with open(os.path.join(root,'Saved','Logs','PulseValidation.json'),'w') as f:json.dump(report,f,indent=2)
    unreal.unregister_slate_post_tick_callback(handle)
    level.editor_request_end_play()
    unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    unreal.SystemLibrary.quit_editor()
def tick(delta):
    global busy
    if busy:return
    busy=True
    try:
        w=editor.get_game_world()
        p=unreal.GameplayStatics.get_player_character(w,0) if w else None
        if not p:return
        t=unreal.GameplayStatics.get_time_seconds(w)
        hud=unreal.GameplayStatics.get_player_controller(w,0).get_hud()
        phase=state['phase'];elapsed=t-state['since']
        if phase==0 and t>2:
            for e in unreal.GameplayStatics.get_all_actors_of_class(w,unreal.load_class(None,'/Script/VilaSombria.ValePixelEnemy')):e.set_actor_tick_enabled(False)
            check('vida_cheia',abs(hud.get_health_fraction()-1)<.001)
            state['xp']=p.get_editor_property('experience')
            state['abissal']=p.get_editor_property('abyss_charge')
            unreal.AutomationLibrary.take_high_res_screenshot(1920,1080,os.path.join(root,'Saved','Logs','PulseHUD1080.png'))
            unreal.GameplayStatics.apply_damage(p,2,None,None,unreal.DamageType)
            state['phase']=1;state['since']=t
        elif phase==1 and elapsed>.4:
            check('dano_real',p.get_health()==3)
            check('barra_60_porcento',abs(hud.get_health_fraction()-.6)<.001)
            unreal.AutomationLibrary.take_high_res_screenshot(1920,1080,os.path.join(root,'Saved','Logs','PulseHUDDamage1080.png'))
            state['phase']=2;state['since']=t
        elif phase==2 and elapsed>1.2:
            unreal.GameplayStatics.apply_damage(p,99,None,None,unreal.DamageType)
            check('barra_zero',abs(hud.get_health_fraction())<.001)
            state['phase']=3;state['since']=t
        elif phase==3 and elapsed>1.2:
            check('vida_recuperada_respawn',p.get_health()==p.get_editor_property('max_health'))
            check('barra_recuperada',abs(hud.get_health_fraction()-1)<.001)
            check('xp_preservado',p.get_editor_property('experience')==state['xp'])
            check('abissal_separado',p.get_editor_property('abyss_charge')==state['abissal'])
            finish()
        if t>18:raise RuntimeError('Tempo limite')
    except Exception:finish(traceback.format_exc())
    finally:busy=False
handle=unreal.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
