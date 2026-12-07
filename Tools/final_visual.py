import os
import unreal

tools = os.path.join(unreal.Paths.project_dir(), 'Tools')
exec(compile(open(os.path.join(tools, 'fix_visual_level.py'), encoding='utf-8').read(), 'fix_visual_level.py', 'exec'))
exec(compile(open(os.path.join(tools, 'validate_controls_visual.py'), encoding='utf-8').read(), 'validate_controls_visual.py', 'exec'))
