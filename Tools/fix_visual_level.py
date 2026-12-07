"""Ajustes pontuais nos atores existentes, sem gerar novas peças."""
import unreal

level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not level.load_level('/Game/ValeSombrio/Maps/LV_ValeSombrio'):
    raise RuntimeError('Não foi possível carregar o mapa.')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
for actor in actors:
    label = actor.get_actor_label()
    if label == 'Base continua do vale':
        actor.set_actor_scale3d(unreal.Vector(58, 24, 0.5))
    elif label.startswith('Paralelepipedo '):
        actor.set_actor_scale3d(unreal.Vector(1.19, 3.5, 0.055))
    if isinstance(actor, unreal.PointLight):
        light = actor.get_component_by_class(unreal.PointLightComponent)
        light.set_light_color(unreal.LinearColor(r=1.0, g=0.55, b=0.22, a=1.0))
        light.set_editor_property('intensity_units', unreal.LightUnits.LUMENS)
        light.set_editor_property('intensity', 2200.0 if label.startswith('Luz de lanterna') else 420.0)
    elif isinstance(actor, unreal.DirectionalLight):
        actor.get_component_by_class(unreal.DirectionalLightComponent).set_light_color(
            unreal.LinearColor(r=0.48, g=0.58, b=0.78, a=1.0))
if not level.save_current_level():
    raise RuntimeError('Falha ao salvar os ajustes visuais.')
unreal.log('VALE_VISUAL_SALVO: {} atores preservados.'.format(len(actors)))
