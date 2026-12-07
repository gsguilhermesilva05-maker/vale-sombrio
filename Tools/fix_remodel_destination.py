import os,json,unreal
root=unreal.Paths.project_dir();level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
original='/Game/ValePixel/Maps/LV_ValeSombrio_Pixel'
renewed='/Game/ValePixel/Maps/LV_VilaSombria_Renovada'
backup='/Game/ValePixel/Maps/LV_VilaSombria_Anterior'
def labels():return [a.get_actor_label() for a in actors.get_all_level_actors()]
assert level.load_level(renewed)
assert not any(s.startswith('VS Fundo') for s in labels()),'A copia ja esta renovada: nao restaurar ao contrario.'
assert unreal.EditorLoadingAndSavingUtils.save_map(editor.get_editor_world(),backup)
assert level.load_level(original)
assert any(s.startswith('VS Fundo') for s in labels())
assert unreal.EditorLoadingAndSavingUtils.save_map(editor.get_editor_world(),renewed)
assert level.load_level(backup)
assert unreal.EditorLoadingAndSavingUtils.save_map(editor.get_editor_world(),original)
assert level.load_level(renewed)
names=labels();assert any(s.startswith('VS Fundo') for s in names)
assert len([s for s in names if s.startswith('VS ')])==5
report={'renewed':renewed,'original_restored':True,'original_backup_map':backup,'decor_layers':len([s for s in names if s.startswith('VS ')])}
with open(os.path.join(root,'Saved','Logs','VillageMapDestination.json'),'w') as f:json.dump(report,f,indent=2)
unreal.SystemLibrary.quit_editor()
