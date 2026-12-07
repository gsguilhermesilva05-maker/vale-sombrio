import os,json,unreal
root=unreal.Paths.project_dir()
assets=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
result={}
for source,name in [('Health Bar Empty.png','T_PulseEmpty'),('Health Bar Full.png','T_PulseFull'),('HeartSpriteSheet.png','T_PulseHeart')]:
    task=unreal.AssetImportTask()
    task.filename=os.path.join(root,'Tools','PulseHeartSource',source)
    task.destination_path='/Game/ValeSombrio/UI'
    task.destination_name=name
    task.automated=True;task.save=True;task.replace_existing=False
    tools.import_asset_tasks([task])
    texture=assets.load_asset('/Game/ValeSombrio/UI/'+name)
    assert texture
    texture.set_editor_property('filter',unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('never_stream',True)
    texture.set_editor_property('filter',unreal.TextureFilter.TF_NEAREST)
    assets.save_loaded_asset(texture)
    result[name]=True
with open(os.path.join(root,'Saved','Logs','PulseImport.json'),'w') as f:json.dump(result,f)
unreal.SystemLibrary.quit_editor()
