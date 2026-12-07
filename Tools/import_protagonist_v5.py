from pathlib import Path
import unreal

assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
base = '/Game/ValeSombrio/Characters/ProtagonistV5'
source = Path(unreal.Paths.project_dir()) / 'Tools' / 'ProtagonistV5Frames'
states = (
    ('Idle', 8, 7), ('Walk', 12, 28), ('Run', 12, 36),
    ('Jump', 6, 24), ('Fall', 5, 18), ('Land', 5, 30),
    ('CrouchDown', 7, 25), ('CrouchIdle', 6, 7), ('CrouchWalk', 10, 18),
    ('Hurt', 8, 30), ('Death', 12, 15),
)

def get_or_create(name, folder, asset_class, factory):
    directory = base + '/' + folder
    path = directory + '/' + name
    if assets.does_asset_exist(path):
        result = assets.load_asset(path)
    else:
        result = tools.create_asset(name, directory, asset_class, factory)
    assert result, path
    return result

def import_frames():
    tasks = []
    for state, count, _ in states:
        for i in range(count):
            name = f'{state}{i}'
            task = unreal.AssetImportTask()
            task.filename = str((source / f'{name}.png').resolve())
            task.destination_path = base + '/Textures'
            task.automated = True
            task.replace_existing = True
            task.factory = unreal.TextureFactory()
            tasks.append(task)
    tools.import_asset_tasks(tasks)
    for task in tasks:
        assert len(task.imported_object_paths) == 1, task.filename
        name = Path(task.filename).stem
        texture = assets.load_asset(task.imported_object_paths[0])
        texture.set_editor_property('filter', unreal.TextureFilter.TF_BILINEAR)
        texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        assert assets.save_loaded_asset(texture), name
        sprite = get_or_create('S_' + name, 'Sprites', unreal.PaperSprite, unreal.PaperSpriteFactory())
        unreal.ValePixelCharacter.initialize_pixel_sprite(sprite, texture)
        sprite.set_editor_property('pixels_per_unreal_unit', 1.0)
        sprite.set_editor_property('pivot_mode', unreal.SpritePivotMode.CUSTOM)
        sprite.set_editor_property('custom_pivot_point', unreal.Vector2D(128, 208))
        assert assets.save_loaded_asset(sprite), name

def save_book(name, sprites, fps):
    book = get_or_create('FB_' + name, 'Flipbooks', unreal.PaperFlipbook, unreal.PaperFlipbookFactory())
    keys = []
    for sprite in sprites:
        assert sprite, name
        key = unreal.PaperFlipbookKeyFrame()
        key.set_editor_property('sprite', sprite)
        key.set_editor_property('frame_run', 1)
        keys.append(key)
    book.set_editor_property('key_frames', keys)
    book.set_editor_property('frames_per_second', fps)
    assert assets.save_loaded_asset(book), name
    assert book.get_num_frames() == len(keys), name

import_frames()
for state, count, fps in states:
    sprites = [assets.load_asset(f'{base}/Sprites/S_{state}{i}') for i in range(count)]
    save_book(state, sprites, fps)
    if state == 'CrouchDown':
        save_book('CrouchUp', list(reversed(sprites)), fps)

unreal.log('PROTAGONIST_V5_IMPORT_OK')

# Consulta antes de arquivar recursos da ofensiva anterior.
import re
import json
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
roots = ('/Game/ValePixel', '/Game/ValePixel/Hunter')
names = r'(?:FB_|S_|T_)?(?:Attack|Punch|SwordImpact|VioletBlade|LaminaVioleta)\d*'
candidates = set()
for root in roots:
    for folder in ('Flipbooks', 'Sprites', 'Textures', 'CombatFX'):
        for asset in registry.get_assets_by_path(root + '/' + folder, recursive=True):
            if re.fullmatch(names, str(asset.asset_name), re.IGNORECASE):
                candidates.add(str(asset.package_name))
options = unreal.AssetRegistryDependencyOptions(
    include_soft_package_references=True, include_hard_package_references=True,
    include_searchable_names=True, include_soft_management_references=True,
    include_hard_management_references=True)
references = {p: set(map(str, registry.get_referencers(p, options) or [])) for p in candidates}
safe = set(candidates)
while True:
    remaining = {p for p in safe if references[p] <= safe}
    if remaining == safe:
        break
    safe = remaining
report = {'arquivar': sorted(safe), 'preservar': {p: sorted(references[p]) for p in sorted(candidates-safe)}}
audit_path = Path(unreal.Paths.project_log_dir()) / 'V5AssetAudit.json'
if candidates or not audit_path.exists():
    audit_path.write_text(json.dumps(report, indent=2), encoding='utf-8')
