"""Inspeção somente de leitura do mapa existente, sem salvar o pacote."""
import collections
import json
import os
import unreal

exec(compile(open(os.path.join(unreal.Paths.project_dir(), 'Tools', 'verify_village_level.py'), encoding='utf-8').read(), 'verify_village_level.py', 'exec'))
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
fingerprints = collections.defaultdict(list)
starts = []
for actor in actors:
    if isinstance(actor, unreal.PlayerStart):
        starts.append(str(actor.get_actor_location()))
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    if component and component.static_mesh:
        location = actor.get_actor_location()
        rotation = actor.get_actor_rotation()
        scale = actor.get_actor_scale3d()
        key = (component.static_mesh.get_path_name(), location.x, location.y, location.z,
               rotation.pitch, rotation.yaw, rotation.roll, scale.x, scale.y, scale.z)
        fingerprints[key].append(actor.get_actor_label())
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
mode = world.get_world_settings().get_editor_property('default_game_mode')
report = {
    'atores': len(actors),
    'player_starts': starts,
    'game_mode_override': mode.get_path_name() if mode else None,
    'meshes_com_mesmo_asset_e_transform': [labels for labels in fingerprints.values() if len(labels) > 1],
}
output = os.path.join(unreal.Paths.project_saved_dir(), 'Logs', 'CodexInspecaoMapa.json')
with open(output, 'w', encoding='utf-8') as stream:
    json.dump(report, stream, ensure_ascii=False, indent=2)
unreal.log('VALE_INSPECAO_OK: ' + json.dumps(report, ensure_ascii=False))
