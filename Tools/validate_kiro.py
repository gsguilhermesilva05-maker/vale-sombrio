"""Valida o mapa de producao com o protagonista V5 em PIE."""
import json
from pathlib import Path
import time
import traceback
import unreal

level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
logs = Path(unreal.Paths.project_log_dir()).resolve()
checks = {}
context = {}
map_path = '/Game/ValePixel/Maps/LV_VilaSombria_Renovada'
extra = '-KiroExtraRegression' in unreal.SystemLibrary.get_command_line()
stage = 'posicionar_ceifador' if extra else 'inicio'
started = time.monotonic()

def check(name, value):
    checks[name] = bool(value)
    assert value, name

def advance(next_stage):
    global stage, started
    stage = next_stage
    started = time.monotonic()

def finish(error=None):
    (logs / ('KiroRegressao.json' if extra else 'KiroPIE.json')).write_text(json.dumps({'checks': checks, 'erro': error}, indent=2), encoding='utf-8')
    unreal.unregister_slate_post_tick_callback(callback)
    level.editor_request_end_play()
    unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    unreal.SystemLibrary.quit_editor()

def drive():
    elapsed = time.monotonic() - started
    if elapsed > 45:
        raise RuntimeError(f'Tempo limite em {stage}')
    world = editor.get_game_world()
    player = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if stage in ('espada', 'menu'):
        log = (logs / 'KiroPIE.log').read_text(encoding='utf-8', errors='replace')
        name = 'EspadaKiro' if stage == 'espada' else 'MenuEsc'
        completed = [line for line in log.splitlines() if 'Test Completed.' in line and 'Name={' + name + '}' in line]
        if completed and not player:
            check(name, 'Result={Success}' in completed[-1])
            if stage == 'espada':
                unreal.SystemLibrary.execute_console_command(editor.get_editor_world(), 'Automation RunTests VilaSombria.MenuEsc')
                advance('menu')
            else:
                level.editor_request_begin_play()
                advance('checkpoint')
        elif not player and not context.get('pie_' + stage) and 'Test Started. Name={' + name + '}' in log:
            level.editor_request_begin_play()
            context['pie_' + stage] = True
        return
    if not player:
        return
    pc = player.get_controller()
    body = player.get_component_by_class(unreal.PaperFlipbookComponent)
    if stage == 'posicionar_ceifador' and elapsed > .7:
        enemy_class = unreal.load_class(None, '/Script/VilaSombria.CeifadorSombrio')
        enemy = unreal.GameplayStatics.get_all_actors_of_class(world, enemy_class)[0]
        context['enemy'] = enemy
        context['vida'] = player.get_health()
        enemy_pos = enemy.get_actor_location()
        player.set_actor_location(unreal.Vector(enemy_pos.x-75, 0, 92.2), False, True)
        player.get_movement_component().stop_movement_immediately()
        advance('ataque_ceifador')
    elif stage == 'ataque_ceifador':
        enemy = context['enemy']
        if elapsed > 8:
            check('ataque_real_do_ceifador', False)
        if player.get_health() < context['vida']:
            check('ataque_real_do_ceifador', enemy.get_editor_property('attack_hit_count') > 0)
            context['xp'] = player.get_editor_property('experience')
            reward = enemy.get_editor_property('xp_reward')
            health = enemy.get_editor_property('health')
            unreal.GameplayStatics.apply_damage(enemy, health, pc, player, None)
            check('xp_por_evento_de_dano', player.get_editor_property('experience') == context['xp'] + reward)
            context['abyss'] = player.get_editor_property('abyss_charge')
            context['orb_class'] = unreal.load_class(None, '/Script/VilaSombria.ValeEssenceOrb')
            advance('orbe')
    elif stage == 'orbe':
        orbs = unreal.GameplayStatics.get_all_actors_of_class(world, context['orb_class'])
        if elapsed > 5:
            check('orbe_criado', False)
        if orbs:
            check('orbe_criado', len(orbs) == 1)
            pos = orbs[0].get_actor_location()
            player.set_actor_location(unreal.Vector(pos.x, 0, 92.2), False, True)
            player.get_movement_component().stop_movement_immediately()
            advance('coleta')
    elif stage == 'coleta' and elapsed > .75:
        check('orbe_carrega_barra', player.get_editor_property('abyss_charge') > context['abyss'])
        check('orbe_consumido', not unreal.GameplayStatics.get_all_actors_of_class(world, context['orb_class']))
        check('despertar_inativo', player.get_editor_property('abyss_remaining') == 0)
        context['x'] = player.get_actor_location().x
        advance('esquerda')
    elif stage == 'esquerda':
        if elapsed < .45:
            player.add_movement_input(unreal.Vector(-1, 0, 0), 1, True)
        else:
            check('caminhada_e_direcao_esquerda',
                  player.get_actor_location().x < context['x']-40 and player.get_actor_forward_vector().x < -.9 and
                  body.get_flipbook().get_name() == 'FB_Walk')
            context['virada_x'] = player.get_actor_location().x
            advance('direita')
    elif stage == 'direita':
        if elapsed < .4:
            player.add_movement_input(unreal.Vector(1, 0, 0), 1, True)
        else:
            check('direcao_direita', player.get_actor_forward_vector().x > .9 and player.get_actor_location().x > context['virada_x'])
            player.jump()
            advance('queda')
    elif stage == 'queda':
        name = body.get_flipbook().get_name()
        if name == 'FB_Fall':
            checks['queda'] = True
        if name == 'FB_Jump':
            checks['salto'] = True
        if player.get_movement_component().is_moving_on_ground() and checks.get('queda'):
            checks['aterrissagem'] = True
        if elapsed > 1.65:
            check('salto', checks.get('salto'))
            check('queda', checks.get('queda'))
            check('aterrissagem', checks.get('aterrissagem'))
            finish()
    elif stage == 'inicio' and body.get_flipbook():
        if body.get_flipbook().get_name() == 'FB_Intro':
            checks['intro'] = True
            return
        if elapsed < 2:
            return
        check('intro', checks.get('intro'))
        check('classe_do_protagonista', player.get_class().get_name() == 'ValePixelCharacter')
        check('flipbook_kiro', '/Kiro/' in body.get_flipbook().get_path_name())
        check('sprite_sem_colisao', body.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION)
        check('componente_visual_unico', len(player.get_components_by_class(unreal.PaperFlipbookComponent)) == 1)
        check('idle', body.get_flipbook().get_name() == 'FB_Idle')
        check('hud', pc.get_hud().get_class().get_name() == 'ValeHUD')
        check('camera', player.get_component_by_class(unreal.CameraComponent))
        enemy_class = unreal.load_class(None, '/Script/VilaSombria.CeifadorSombrio')
        enemies = unreal.GameplayStatics.get_all_actors_of_class(world, enemy_class)
        check('spawn_ceifador', len(enemies) == 1)
        context['enemy'] = enemies[0]
        unreal.AutomationLibrary.take_high_res_screenshot(1280, 720, str(logs / 'KiroPIE_Idle.png'))
        advance('captura')
    elif stage == 'captura' and elapsed > 2:
        unreal.SystemLibrary.execute_console_command(world, 'Automation RunTests VilaSombria.EspadaKiro')
        advance('espada')
    elif stage == 'checkpoint' and elapsed > .6:
        enemy_class = unreal.load_class(None, '/Script/VilaSombria.CeifadorSombrio')
        context['enemy'] = unreal.GameplayStatics.get_all_actors_of_class(world, enemy_class)[0]
        context['enemy'].set_actor_tick_enabled(False)
        triggers = unreal.GameplayStatics.get_all_actors_with_tag(world, 'Checkpoint')
        check('checkpoint_no_mapa', bool(triggers))
        goal = max(triggers, key=lambda a: a.get_actor_location().x).get_actor_location()
        context['checkpoint'] = goal
        player.set_actor_location(goal, False, True)
        player.get_movement_component().stop_movement_immediately()
        advance('salvar')
    elif stage == 'salvar' and elapsed > .35:
        check('checkpoint_ativado', 'Checkpoint' in player.get_pixel_message())
        enemy = context['enemy']
        damage = unreal.GameplayStatics.apply_damage(player, 1, None, enemy, None)
        check('dano_recebido', damage == 1 and player.get_health() == player.get_editor_property('max_health') - 1)
        advance('dano')
    elif stage == 'dano':
        if elapsed < .18:
            if body.get_flipbook().get_name() == 'FB_Hurt':
                checks['hurt'] = True
        elif elapsed > 1.15:
            check('hurt', checks.get('hurt'))
            player.set_actor_location(unreal.Vector(700, 0, 92.2), False, True)
            health = player.get_health()
            unreal.GameplayStatics.apply_damage(player, health, None, context['enemy'], None)
            check('morte', player.get_health() == 0)
            advance('morte')
    elif stage == 'morte':
        if body.get_flipbook().get_name() == 'FB_Death':
            checks['death'] = True
        if elapsed > 1.1:
            check('death', checks.get('death'))
            check('respawn_no_checkpoint', player.get_health() == player.get_editor_property('max_health') and
                  abs(player.get_actor_location().x-context['checkpoint'].x) < 20)
            finish()

busy = False
def tick(delta):
    global busy
    if busy:
        return
    busy = True
    try:
        drive()
    except Exception:
        finish(traceback.format_exc())
    finally:
        busy = False

assert level.load_level(map_path)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
callback = unreal.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
