from pathlib import Path
import json
import unreal

assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
base = '/Game/ValeSombrio/Characters/Kiro'
source = Path(unreal.Paths.project_dir()) / 'Tools' / 'KiroAtlases'

def create_or_load(name, folder, cls, factory):
    directory = f'{base}/{folder}'
    path = f'{directory}/{name}'
    result = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name, directory, cls, factory)
    assert result, path
    return result

def import_strip(name, count, pivot_x=128, heights=None):
    task = unreal.AssetImportTask()
    task.filename = str(source / f'{name}.png')
    task.destination_path = base + '/Textures'
    task.automated = True
    task.replace_existing = True
    task.factory = unreal.TextureFactory()
    tools.import_asset_tasks([task])
    assert len(task.imported_object_paths) == 1, name
    texture = assets.load_asset(task.imported_object_paths[0])
    texture.set_editor_property('filter', unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    assert assets.save_loaded_asset(texture), name
    sprites = []
    for index in range(count):
        sprite = create_or_load(f'S_{name}_{index:03}', 'Sprites', unreal.PaperSprite, unreal.PaperSpriteFactory())
        unreal.ValePixelCharacter.initialize_kiro_sprite(sprite, texture, index, pivot_x, heights[index] if heights else 174)
        assert assets.save_loaded_asset(sprite), sprite.get_name()
        sprites.append(sprite)
    return sprites

def save_book(name, sprites, fps, last_hold=1):
    book = create_or_load(f'FB_{name}', 'Flipbooks', unreal.PaperFlipbook, unreal.PaperFlipbookFactory())
    keys = []
    for index, sprite in enumerate(sprites):
        key = unreal.PaperFlipbookKeyFrame()
        key.set_editor_property('sprite', sprite)
        key.set_editor_property('frame_run', last_hold if index == len(sprites) - 1 else 1)
        keys.append(key)
    book.set_editor_property('key_frames', keys)
    book.set_editor_property('frames_per_second', fps)
    assert assets.save_loaded_asset(book), name
    assert book.get_num_frames() == len(keys) - 1 + last_hold, name

for name, count, fps, pivot in (('idle', 97, 30, 128), ('walk', 26, 32, 128),
                                ('run', 15, 30, 140), ('intro', 110, 36, 128),
                                ('hit', 19, 25, 128)):
    save_book('Attack' if name == 'hit' else name.title(), import_strip(name, count, pivot), fps)

sword = import_strip('sword_draw', 56)
save_book('Draw', sword[:33], 65)
save_book('Sheathe', sword[33:], 50)

jump = import_strip('jump', 18, heights=(174, 174, 174, 174, 174, 162, 145, 143, 142, 149, 174, 174, 174, 174, 174, 174, 174, 174))
save_book('Jump', jump[:9], 30)
save_book('Fall', jump[9:11], 12)
save_book('Land', jump[11:], 36)

hurt = import_strip('hurt', 10)
save_book('Hurt', hurt, 28)
# The original pack has no death strip. Hold the recoil pose during the game's death transition.
save_book('Death', hurt[:5], 24, last_hold=14)

registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
old = '/Game/ValeSombrio/Characters/HeroKnight2'
options = unreal.AssetRegistryDependencyOptions(
    include_soft_package_references=True, include_hard_package_references=True,
    include_searchable_names=True, include_soft_management_references=True,
    include_hard_management_references=True)
external = {}
for asset in registry.get_assets_by_path(old, recursive=True):
    refs = [str(ref) for ref in registry.get_referencers(asset.package_name, options) or []
            if not str(ref).startswith(old + '/')]
    if refs:
        external[str(asset.package_name)] = refs
report = Path(unreal.Paths.project_log_dir()) / 'KiroOldReferences.json'
report.write_text(json.dumps(external, indent=2), encoding='utf-8')
unreal.log('KIRO_IMPORT_OK')
