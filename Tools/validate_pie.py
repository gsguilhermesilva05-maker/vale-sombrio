"""Teste de integração em PIE por APIs do jogo; não simula teclas físicas."""
import json
import os
import time
import traceback
import unreal

level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not level.load_level('/Game/ValeSombrio/Maps/LV_ValeSombrio'):
    raise RuntimeError('Falha ao abrir o mapa.')
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
state = {'stage': 0, 'since': time.monotonic(), 'results': {}, 'max_z': 0.0}


def check(name, condition):
    state['results'][name] = bool(condition)
    if not condition:
        raise AssertionError(name)


def advance():
    state['stage'] += 1
    state['since'] = time.monotonic()


def finish(error=None):
    state['error'] = error
    state['validacao'] = 'APIs em Play In Editor; sem simulação de teclado e sem avaliação visual'
    state['manual'] = ['teclas A/D, Shift, Espaço, Ctrl, E e Esc', 'corrida via binding',
                       'interação com lanterna', 'mensagem de conclusão', 'visual e FPS']
    output = os.path.join(unreal.Paths.project_saved_dir(), 'Logs', 'CodexPIE.json')
    with open(output, 'w', encoding='utf-8') as stream:
        json.dump(state, stream, ensure_ascii=False, indent=2, default=str)
    unreal.log('VALE_PIE_RESULTADO: ' + json.dumps(state, ensure_ascii=False, default=str))
    unreal.unregister_slate_post_tick_callback(callback)
    world = editor.get_game_world()
    if world:
        unreal.GameplayStatics.set_game_paused(world, False)
    level.editor_request_end_play()
    unreal.EditorPythonScripting.set_keep_python_script_alive(False)


def tick(delta):
    try:
        elapsed = time.monotonic() - state['since']
        world = editor.get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
        stage = state['stage']
        if stage == 0:
            if not pawn:
                if elapsed > 45:
                    raise RuntimeError('PIE não criou personagem em 45 segundos.')
                return
            check('classe_personagem', pawn.get_class().get_name() == 'ValeCharacter')
            check('possessao', pawn.get_controller() is not None)
            state['inicio_x'] = pawn.get_actor_location().x
            advance()
        elif stage == 1 and elapsed > 1:
            check('spawn_e_chao', 50 < pawn.get_actor_location().z < 140)
            state['camera_yaw'] = pawn.get_component_by_class(unreal.CameraComponent).get_world_rotation().yaw
            advance()
        elif stage == 2:
            pawn.add_movement_input(unreal.Vector(1, 0, 0), 1.0)
            if elapsed > 1:
                check('movimento_lateral', pawn.get_actor_location().x > state['inicio_x'] + 100)
                check('plano_y', abs(pawn.get_actor_location().y) < 1)
                advance()
        elif stage == 3:
            pawn.add_movement_input(unreal.Vector(-1, 0, 0), 1.0)
            if elapsed > 0.7:
                yaw = pawn.get_component_by_class(unreal.CameraComponent).get_world_rotation().yaw
                check('camera_nao_gira_ao_inverter', abs(yaw - state['camera_yaw']) < 1)
                state['chao_z'] = pawn.get_actor_location().z
                pawn.jump()
                advance()
        elif stage == 4:
            state['max_z'] = max(state['max_z'], pawn.get_actor_location().z)
            if elapsed > 0.2:
                pawn.stop_jumping()
            if elapsed > 1.6 and (not pawn.get_movement_component().is_falling() or elapsed > 5):
                check('salto', state['max_z'] > state['chao_z'] + 50)
                state['aterrissagem_z'] = pawn.get_actor_location().z
                check('aterrissagem', not pawn.get_movement_component().is_falling() and 50 < pawn.get_actor_location().z < 140)
                pawn.crouch()
                advance()
        elif stage == 5 and elapsed > 0.3:
            check('agachamento', pawn.get_component_by_class(unreal.CapsuleComponent).get_unscaled_capsule_half_height() < 70)
            pawn.un_crouch()
            advance()
        elif stage == 6 and elapsed > 0.3:
            check('levantar', pawn.get_component_by_class(unreal.CapsuleComponent).get_unscaled_capsule_half_height() > 80)
            pawn.set_actor_location(unreal.Vector(1210, 0, 110), False, True)
            pawn.get_movement_component().stop_movement_immediately()
            advance()
        elif stage == 7 and elapsed > 0.4:
            pawn.set_actor_location(unreal.Vector(1500, 0, -1000), False, True)
            advance()
        elif stage == 8 and elapsed > 0.6:
            check('checkpoint_e_respawn', abs(pawn.get_actor_location().x - 1210) < 5 and pawn.get_actor_location().z > 50)
            check('pausar_api', unreal.GameplayStatics.set_game_paused(world, True))
            advance()
        elif stage == 9 and elapsed > 0.3:
            check('estado_pausado', unreal.GameplayStatics.is_game_paused(world))
            unreal.GameplayStatics.set_game_paused(world, False)
            check('retomar_api', not unreal.GameplayStatics.is_game_paused(world))
            finish()
    except Exception:
        finish(traceback.format_exc())


callback = unreal.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
