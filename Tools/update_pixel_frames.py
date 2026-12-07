import os,unreal
assets=unreal.EditorAssetLibrary
for name in ('Jump0','Jump1','Fall0','Fall1'):
    task=unreal.AssetImportTask()
    task.filename=os.path.join(unreal.Paths.project_dir(),'Tools','PixelSource',name+'.png')
    task.destination_path='/Game/ValePixel/Textures';task.replace_existing=True;task.automated=True;task.save=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture=assets.load_asset('/Game/ValePixel/Textures/'+name)
    texture.set_editor_property('filter',unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    assets.save_loaded_asset(texture)
