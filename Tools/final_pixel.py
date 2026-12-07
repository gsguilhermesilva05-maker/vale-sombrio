import os,unreal
folder=os.path.join(unreal.Paths.project_dir(),'Tools')
for filename in ('update_pixel_frames.py','repair_pixel_assets.py','preview_pixel.py'):
    exec(compile(open(os.path.join(folder,filename),encoding='utf-8').read(),filename,'exec'))
