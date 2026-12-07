import unreal
for name in ('M_Cloth', 'M_Wood_Aged', 'M_Stone_Damp', 'M_Road_Wet'):
    material = unreal.load_asset('/Game/ValeSombrio/Materials/' + name)
    node = unreal.MaterialEditingLibrary.get_material_property_input_node(material, unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.log('VALE_MATERIAL {}: {}'.format(name, node.get_editor_property('constant') if node else 'SEM CONEXAO'))
