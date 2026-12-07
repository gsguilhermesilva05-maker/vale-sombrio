import os,json,unreal
root=unreal.Paths.project_dir();assets=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools()
base='/Game/ValePixel/CeifadorSombrio';result={}
for state,fps in [('Idle',6),('Walk',10),('Attack',8),('Hurt',20),('Death',8)]:
    frames=[]
    for i in range(6):
        name=state+str(i);task=unreal.AssetImportTask()
        task.filename=os.path.join(root,'Tools','ReaperSource',name+'.png')
        task.destination_path=base+'/Textures';task.destination_name=name
        task.automated=True;task.save=True;task.replace_existing=False
        tools.import_asset_tasks([task])
        texture=assets.load_asset(base+'/Textures/'+name)
        texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
        texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property('filter',unreal.TextureFilter.TF_NEAREST)
        assets.save_loaded_asset(texture)
        sprite=tools.create_asset('S_'+name,base+'/Sprites',unreal.PaperSprite,unreal.PaperSpriteFactory())
        unreal.ValePixelCharacter.initialize_hunter_sprite(sprite,texture)
        sprite.set_editor_property('pivot_mode',unreal.SpritePivotMode.CENTER_CENTER)
        assets.save_loaded_asset(sprite)
        frame=unreal.PaperFlipbookKeyFrame();frame.set_editor_property('sprite',sprite);frame.set_editor_property('frame_run',1);frames.append(frame)
    book=tools.create_asset('FB_'+state,base+'/Flipbooks',unreal.PaperFlipbook,unreal.PaperFlipbookFactory())
    book.set_editor_property('key_frames',frames);book.set_editor_property('frames_per_second',fps);assets.save_loaded_asset(book)
    result[state]=book.get_num_frames()
    assert result[state]==6
with open(os.path.join(root,'Saved','Logs','ReaperImport.json'),'w') as f:json.dump(result,f)
unreal.SystemLibrary.quit_editor()
