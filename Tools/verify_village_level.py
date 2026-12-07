import unreal


level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not level.load_level('/Game/ValeSombrio/Maps/LV_ValeSombrio'):
    raise RuntimeError('Não foi possível carregar LV_ValeSombrio.')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
static_mesh_count = 0
player_start_count = 0
checkpoint_count = 0
exit_count = 0
light_count = 0

for actor in actors:
    mesh_component = actor.get_component_by_class(unreal.StaticMeshComponent)
    if mesh_component is not None and mesh_component.get_editor_property("static_mesh") is not None:
        static_mesh_count += 1
    if isinstance(actor, unreal.PlayerStart):
        player_start_count += 1
    if isinstance(actor, unreal.PointLight):
        light_count += 1
    for tag in actor.get_editor_property("tags"):
        if str(tag) == "Checkpoint":
            checkpoint_count += 1
        elif str(tag) == "Exit":
            exit_count += 1

report = (
    "Validacao LV_ValeSombrio: atores={}, meshes={}, PlayerStarts={}, "
    "checkpoints={}, saidas={}, luzes_pontuais={}"
).format(len(actors), static_mesh_count, player_start_count, checkpoint_count, exit_count, light_count)
unreal.log(report)

if len(actors) < 150 or static_mesh_count < 100:
    raise RuntimeError("O mapa foi carregado, mas está incompleto: " + report)
if player_start_count != 1 or checkpoint_count != 1 or exit_count != 1:
    raise RuntimeError("Pontos de jogo ausentes ou duplicados: " + report)
if light_count < 10:
    raise RuntimeError("A iluminação não foi persistida como esperado: " + report)
