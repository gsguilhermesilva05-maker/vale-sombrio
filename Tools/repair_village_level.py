"""Correção pontual e idempotente do nível existente; preserva os outros atores."""
import unreal

level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not level.load_level('/Game/ValeSombrio/Maps/LV_ValeSombrio'):
    raise RuntimeError('Não foi possível carregar o mapa existente.')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
bases = [actor for actor in actors if actor.get_actor_label() == 'Base continua do vale']
if len(bases) != 1:
    raise RuntimeError('A base deve ser única; nenhuma alteração foi salva.')
# O cubo básico mede 100 cm: escala 30 cobria somente metade do percurso.
bases[0].set_actor_scale3d(unreal.Vector(58.0, 24.0, 0.5))
if not level.save_current_level():
    raise RuntimeError('Falha ao salvar a correção da base.')
unreal.log('VALE_REPARO_OK: base contínua ampliada para 5800 cm; mapa salvo.')
exec(compile(open(unreal.Paths.project_dir() + 'Tools/verify_village_level.py', encoding='utf-8').read(), 'verify_village_level.py', 'exec'))
