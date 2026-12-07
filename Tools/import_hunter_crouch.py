import os
import unreal


assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
base = '/Game/ValePixel/Hunter'
source = os.path.join(unreal.Paths.project_dir(), 'Tools', 'HunterCrouch')


def create_asset(name, directory, asset_class, factory):
    path = directory + '/' + name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    result = tools.create_asset(name, directory, asset_class, factory)
    assert result, path
    return result


def import_frame(name):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(source, name + '.png')
    task.destination_path = base + '/Textures/Crouch'
    task.replace_existing = True
    task.automated = True
    task.factory = unreal.TextureFactory()
    tools.import_asset_tasks([task])
    assert len(task.imported_object_paths) == 1, name
    texture = assets.load_asset(task.imported_object_paths[0])
    texture.set_editor_property('filter', unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    assert assets.save_loaded_asset(texture), name

    sprite = create_asset('S_' + name, base + '/Sprites/Crouch', unreal.PaperSprite, unreal.PaperSpriteFactory())
    unreal.ValePixelCharacter.initialize_hunter_sprite(sprite, texture)
    sprite.set_editor_property('pivot_mode', unreal.SpritePivotMode.CENTER_CENTER)
    assert assets.save_loaded_asset(sprite), name
    return sprite


def save_flipbook(name, sprites, fps):
    frames = []
    for sprite in sprites:
        key = unreal.PaperFlipbookKeyFrame()
        key.set_editor_property('sprite', sprite)
        key.set_editor_property('frame_run', 1)
        frames.append(key)
    book = create_asset('FB_' + name, base + '/Flipbooks', unreal.PaperFlipbook, unreal.PaperFlipbookFactory())
    book.set_editor_property('key_frames', frames)
    book.set_editor_property('frames_per_second', fps)
    assert assets.save_loaded_asset(book), name
    assert book.get_num_frames() == len(sprites), name


down = [import_frame('CrouchDown' + str(i)) for i in range(6)]
save_flipbook('CrouchDown', down, 24)
save_flipbook('CrouchUp', list(reversed(down)), 24)
for state, count, fps in [('CrouchIdle', 6, 6), ('CrouchWalk', 8, 12)]:
    save_flipbook(state, [import_frame(state + str(i)) for i in range(count)], fps)

unreal.log('HUNTER_CROUCH_IMPORT_OK')
