"""Executa apenas os testes pendentes e captura o visual renderizado em PIE."""
import json
import os
import time
import traceback
import unreal

level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
root = unreal.Paths.project_saved_dir()
result_path = os.path.join(root, 'Logs', 'CodexControles.txt')
controls_done = os.path.exists(result_path) and 'RESULTADO: SUCESSO' in open(result_path, encoding='utf-8-sig').read()
if os.path.exists(result_path) and not controls_done:
    os.rename(result_path, result_path + '.' + str(int(time.time())) + '.anterior')
level.load_level('/Game/ValeSombrio/Maps/LV_ValeSombrio')
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
state = {'phase': 1 if controls_done else 0, 'since': time.monotonic(), 'frames': [], 'captures': []}


def finish(error=None):
    state['error'] = error
    frames = state.pop('frames')
    if frames:
        state['fps_editor_indicativo'] = len(frames) / sum(frames)
        state['amostras'] = len(frames)
    with open(os.path.join(root, 'Logs', 'CodexVisual.json'), 'w', encoding='utf-8') as stream:
        json.dump(state, stream, indent=2, ensure_ascii=False)
    unreal.unregister_slate_post_tick_callback(callback)
    level.editor_request_end_play()
    unreal.EditorPythonScripting.set_keep_python_script_alive(False)


def tick_impl(delta):
    try:
        elapsed = time.monotonic() - state['since']
        world = editor.get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
        phase = state['phase']
        if elapsed > 90:
            raise RuntimeError('Tempo limite da etapa: ' + str(phase))
        if phase == 0:
            log_path = os.path.join(root, 'Logs', 'CodexControlesVisual.log')
            with open(log_path, 'rb') as stream:
                stream.seek(max(0, os.path.getsize(log_path) - 16000))
                started = b'Test Started. Name={Controles}' in stream.read()
            if started:
                level.editor_request_begin_play()
                state['phase'] = 1
                state['since'] = time.monotonic()
            return
        if not pawn:
            return
        if phase == 1 and os.path.exists(result_path):
            state['controles'] = open(result_path, encoding='utf-8-sig').read()
            pawn.set_actor_location(unreal.Vector(-2300, 0, 100), False, True)
            pawn.get_movement_component().stop_movement_immediately()
            state['phase'] = 2
            state['since'] = time.monotonic()
        elif phase in (2, 3, 4) and elapsed > 3:
            name = ['Floresta', 'Centro', 'Ponte'][phase - 2]
            path = os.path.abspath(os.path.join(root, 'Screenshots', 'WindowsEditor', 'Vale_' + name + '.png'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            if path not in state['captures']:
                unreal.AutomationLibrary.take_high_res_screenshot(1920, 1080, path)
                state['captures'].append(path)
            if elapsed < 4:
                return
            pawn.set_actor_location(unreal.Vector([0, 980, 980][phase - 2], 0, 180), False, True)
            pawn.get_movement_component().stop_movement_immediately()
            state['phase'] += 1
            state['since'] = time.monotonic()
        elif phase == 5:
            if elapsed > 2 and delta > 0:
                state['frames'].append(delta)
            if elapsed > 7:
                finish()
    except Exception:
        finish(traceback.format_exc())


busy = False
def tick(delta):
    global busy
    if busy:
        return
    busy = True
    try:
        tick_impl(delta)
    finally:
        busy = False

callback = unreal.register_slate_post_tick_callback(tick)
if controls_done:
    level.editor_request_begin_play()
else:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(), 'Automation RunTests VilaSombria.Controles')
