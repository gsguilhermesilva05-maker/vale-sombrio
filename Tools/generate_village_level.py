import unreal


MAP_PATH = "/Game/ValeSombrio/Maps/LV_ValeSombrio"
MATERIAL_PATH = "/Game/ValeSombrio/Materials"

if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    raise RuntimeError("O mapa já existe; o gerador não o substituirá para preservar edições manuais.")

if not unreal.EditorLevelLibrary.new_level(MAP_PATH):
    raise RuntimeError("Não foi possível criar o mapa LV_ValeSombrio.")

editor_library = unreal.EditorLevelLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
unreal.EditorAssetLibrary.make_directory(MATERIAL_PATH)
cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube")
cylinder_mesh = unreal.load_asset("/Engine/BasicShapes/Cylinder")
sphere_mesh = unreal.load_asset("/Engine/BasicShapes/Sphere")
cone_mesh = unreal.load_asset("/Engine/BasicShapes/Cone")

if any(mesh is None for mesh in (cube_mesh, cylinder_mesh, sphere_mesh, cone_mesh)):
    raise RuntimeError("Não foi possível carregar uma ou mais meshes básicas da Unreal.")


def create_material(name, color, roughness, emission=None):
    asset_path = MATERIAL_PATH + "/" + name
    existing = unreal.EditorAssetLibrary.load_asset(asset_path)
    if existing is not None:
        return existing

    material = asset_tools.create_asset(
        name,
        MATERIAL_PATH,
        unreal.Material,
        unreal.MaterialFactoryNew(),
    )
    if material is None:
        raise RuntimeError("Falha ao criar o material " + name)

    base = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionConstant3Vector,
        -400,
        0,
    )
    base.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(
        base,
        "",
        unreal.MaterialProperty.MP_BASE_COLOR,
    )

    roughness_node = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionConstant,
        -400,
        160,
    )
    roughness_node.set_editor_property("r", roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        roughness_node,
        "",
        unreal.MaterialProperty.MP_ROUGHNESS,
    )

    if emission is not None:
        emission_node = unreal.MaterialEditingLibrary.create_material_expression(
            material,
            unreal.MaterialExpressionConstant3Vector,
            -400,
            320,
        )
        emission_node.set_editor_property(
            "constant",
            unreal.LinearColor(emission[0], emission[1], emission[2], 1.0),
        )
        unreal.MaterialEditingLibrary.connect_material_property(
            emission_node,
            "",
            unreal.MaterialProperty.MP_EMISSIVE_COLOR,
        )

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


stone = create_material("M_Stone_Damp", (0.085, 0.105, 0.12), 0.9)
stone_light = create_material("M_Stone_Light", (0.16, 0.17, 0.16), 0.88)
wood = create_material("M_Wood_Aged", (0.13, 0.075, 0.045), 0.82)
wood_light = create_material("M_Wood_Beams", (0.21, 0.12, 0.065), 0.78)
roof = create_material("M_Roof_Slate", (0.045, 0.065, 0.08), 0.76)
road = create_material("M_Road_Wet", (0.075, 0.09, 0.105), 0.26)
road_alt = create_material("M_Road_Stone", (0.13, 0.14, 0.15), 0.32)
mud = create_material("M_Mud", (0.035, 0.045, 0.05), 0.38)
water = create_material("M_Puddle", (0.025, 0.055, 0.075), 0.12)
bark = create_material("M_Tree_Bark", (0.07, 0.045, 0.03), 0.93)
foliage = create_material("M_Forest_Dark", (0.018, 0.05, 0.045), 0.95)
window = create_material("M_Window_Warm", (0.9, 0.42, 0.11), 0.42, (4.0, 1.35, 0.25))
lantern_glow = create_material("M_Lantern_Glow", (0.95, 0.48, 0.12), 0.36, (5.0, 1.8, 0.3))
iron = create_material("M_Iron", (0.075, 0.085, 0.095), 0.48)
cloth = create_material("M_Cloth", (0.035, 0.045, 0.06), 0.92)


def spawn_mesh(name, location, scale, material, mesh=cube_mesh, rotation=None, folder=""):
    actor = editor_library.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(location[0], location[1], location[2]),
        rotation or unreal.Rotator(0.0, 0.0, 0.0),
    )
    if actor is None:
        raise RuntimeError("Falha ao criar o objeto " + name)
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    component.set_static_mesh(mesh)
    component.set_material(0, material)
    component.set_collision_profile_name("BlockAll")
    component.set_mobility(unreal.ComponentMobility.STATIC)
    actor.set_actor_scale3d(unreal.Vector(scale[0], scale[1], scale[2]))
    actor.set_actor_label(name)
    if folder:
        actor.set_folder_path(folder)
    return actor


def spawn_light(name, location, intensity=2200.0, radius=650.0, color=(1.0, 0.55, 0.22), tagged=False):
    actor = editor_library.spawn_actor_from_class(
        unreal.PointLight,
        unreal.Vector(location[0], location[1], location[2]),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    if actor is None:
        raise RuntimeError("Falha ao criar a luz " + name)
    light_component = actor.get_component_by_class(unreal.PointLightComponent)
    light_component.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
    light_component.set_editor_property("intensity", intensity)
    light_component.set_editor_property("attenuation_radius", radius)
    light_component.set_editor_property(
        "light_color",
        unreal.Color(
            r=round(color[0] * 255.0),
            g=round(color[1] * 255.0),
            b=round(color[2] * 255.0),
            a=255,
        ),
    )
    light_component.set_editor_property("cast_shadows", False)
    actor.set_actor_label(name)
    actor.set_folder_path("04 - Lanternas")
    if tagged:
        actor.set_editor_property("tags", [unreal.Name("Interactable")])
    return actor


def spawn_tree(x, y, height, index):
    spawn_mesh(
        "Tronco floresta {:02d}".format(index),
        (x, y, height * 0.5),
        (0.42, 0.42, height / 100.0),
        bark,
        cylinder_mesh,
        folder="01 - Floresta",
    )
    for level in range(3):
        canopy_height = height * (0.36 + level * 0.19)
        canopy_scale = (1.45 - level * 0.24, 1.35 - level * 0.2, 1.6 - level * 0.23)
        spawn_mesh(
            "Copa floresta {:02d}-{}".format(index, level + 1),
            (x, y, canopy_height),
            canopy_scale,
            foliage,
            cone_mesh,
            folder="01 - Floresta",
        )


def spawn_house(name, x, y, width, height, with_stone=True):
    wall_material = stone if with_stone else wood
    spawn_mesh(name + " paredes", (x, y, height * 0.5), (width / 100.0, 2.1, height / 100.0), wall_material, folder="02 - Casas")
    spawn_mesh(name + " madeira vertical", (x - width * 0.42, y - 110.0, height * 0.5), (0.16, 0.18, height / 100.0), wood_light, folder="02 - Casas")
    spawn_mesh(name + " madeira vertical", (x + width * 0.42, y - 110.0, height * 0.5), (0.16, 0.18, height / 100.0), wood_light, folder="02 - Casas")
    spawn_mesh(name + " madeira transversal", (x, y - 112.0, height * 0.77), (width / 100.0, 0.18, 0.16), wood_light, folder="02 - Casas")
    for side in (-1.0, 1.0):
        spawn_mesh(
            name + " telhado",
            (x + side * width * 0.25, y, height + 42.0),
            (width * 0.63 / 100.0, 2.55, 0.19),
            roof,
            cube_mesh,
            unreal.Rotator(side * 31.0, 0.0, 0.0),
            "02 - Casas",
        )
    spawn_mesh(name + " porta", (x, y - 116.0, 73.0), (0.48, 0.08, 1.45), wood, folder="02 - Casas")
    for window_x in (x - width * 0.28, x + width * 0.28):
        spawn_mesh(name + " janela", (window_x, y - 121.0, height * 0.62), (0.34, 0.055, 0.42), window, folder="02 - Casas")


def spawn_trigger(name, tag, location, scale):
    trigger = editor_library.spawn_actor_from_class(
        unreal.TriggerBox,
        unreal.Vector(location[0], location[1], location[2]),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    if trigger is None:
        raise RuntimeError("Falha ao criar o gatilho " + name)
    trigger.set_actor_scale3d(unreal.Vector(scale[0], scale[1], scale[2]))
    trigger.set_editor_property("tags", [unreal.Name(tag)])
    trigger.set_actor_label(name)
    trigger.set_folder_path("06 - Jogabilidade")
    return trigger


# Base contínua com calçada modular e rua central molhada.
spawn_mesh("Base continua do vale", (0.0, 0.0, -50.0), (58.0, 24.0, 0.5), mud, folder="00 - Terreno")
for index, x in enumerate(range(-2700, 2701, 120)):
    tile_material = road if index % 3 else road_alt
    spawn_mesh(
        "Paralelepipedo {:02d}".format(index + 1),
        (float(x), 0.0, 2.0),
        (1.19, 3.5, 0.055),
        tile_material,
        folder="00 - Terreno",
    )

# Floresta inicial e árvores de fundo.
tree_positions = [
    (-2700, 300, 360), (-2450, 560, 470), (-2200, 360, 390),
    (-1930, 620, 480), (-1690, 380, 420), (-1380, 680, 500),
    (-900, 600, 440), (-450, 700, 520), (50, 650, 420),
    (520, 720, 500), (1100, 600, 440), (1560, 720, 520),
    (1930, 480, 450), (2230, 700, 520), (2520, 520, 420),
    (2780, 760, 500),
]
for tree_index, (tree_x, tree_y, tree_height) in enumerate(tree_positions, 1):
    spawn_tree(tree_x, tree_y, tree_height, tree_index)

# Casas de entrada, miolo da vila e construções próximas à passagem.
spawn_house("Casa da entrada", -1710.0, 390.0, 300.0, 230.0, False)
spawn_house("Casa da ponteira", -1250.0, 540.0, 360.0, 275.0, True)
spawn_house("Casa do ferreiro", -610.0, 460.0, 420.0, 310.0, True)
spawn_house("Casa da praça", -100.0, 570.0, 500.0, 360.0, False)
spawn_house("Casa da roda d'agua", 500.0, 450.0, 440.0, 300.0, True)
spawn_house("Casa do arco", 1050.0, 540.0, 380.0, 280.0, True)
spawn_house("Casa abandonada", 1710.0, 470.0, 340.0, 250.0, False)

# Obstáculos e pequenas plataformas no plano de movimento.
spawn_mesh("Caixote salto 1", (-1640.0, 0.0, 38.0), (0.55, 1.25, 0.38), wood, folder="03 - Obstaculos")
spawn_mesh("Caixote salto 2", (-980.0, 0.0, 45.0), (0.62, 1.3, 0.45), wood_light, folder="03 - Obstaculos")
spawn_mesh("Plataforma ponte 1", (700.0, 0.0, 42.0), (0.72, 1.5, 0.42), stone_light, folder="03 - Obstaculos")
spawn_mesh("Plataforma ponte 2", (900.0, 0.0, 78.0), (0.72, 1.5, 0.78), stone, folder="03 - Obstaculos")
spawn_mesh("Plataforma ponte 3", (1100.0, 0.0, 42.0), (0.72, 1.5, 0.42), stone_light, folder="03 - Obstaculos")

# Carroca, rodas, barris e caixotes nos planos laterais.
spawn_mesh("Carroca corpo", (-360.0, 245.0, 92.0), (1.65, 1.0, 0.72), wood, folder="05 - Detalhes")
spawn_mesh("Carroca eixo", (-360.0, 245.0, 44.0), (1.75, 0.12, 0.12), iron, folder="05 - Detalhes")
for wheel_x in (-445.0, -275.0):
    spawn_mesh(
        "Roda carroca",
        (wheel_x, 245.0, 50.0),
        (0.48, 0.18, 0.48),
        wood_light,
        cylinder_mesh,
        unreal.Rotator(90.0, 0.0, 0.0),
        "05 - Detalhes",
    )
for prop_x, prop_y in ((-760.0, 160.0), (-690.0, 180.0), (280.0, 240.0), (1430.0, 150.0), (1830.0, 210.0)):
    spawn_mesh("Barril", (prop_x, prop_y, 48.0), (0.48, 0.48, 0.48), wood_light, cylinder_mesh, folder="05 - Detalhes")
    spawn_mesh("Tampa barril", (prop_x, prop_y, 97.0), (0.38, 0.38, 0.055), wood, cylinder_mesh, folder="05 - Detalhes")
for prop_x, prop_y in ((-1450.0, 200.0), (-520.0, 280.0), (320.0, 300.0), (1390.0, 220.0)):
    spawn_mesh("Caixa madeira", (prop_x, prop_y, 42.0), (0.62, 0.62, 0.42), wood, folder="05 - Detalhes")

# Poças rasas com material de baixa rugosidade e reflexo pontual.
for puddle_x, puddle_y, puddle_scale in (
    (-2320.0, -120.0, (1.25, 1.7, 0.018)),
    (-720.0, -180.0, (1.8, 2.0, 0.018)),
    (140.0, -210.0, (1.3, 1.75, 0.018)),
    (1320.0, -160.0, (1.7, 1.6, 0.018)),
    (2180.0, -90.0, (1.4, 1.8, 0.018)),
):
    spawn_mesh("Poca na rua", (puddle_x, puddle_y, 5.2), puddle_scale, water, folder="00 - Terreno")

# Passagem antiga em pedra com arco lateral e tabuleiro.
spawn_mesh("Arco coluna esquerda", (850.0, 330.0, 160.0), (0.68, 0.8, 3.2), stone, folder="03 - Ponte antiga")
spawn_mesh("Arco coluna direita", (1120.0, 330.0, 160.0), (0.68, 0.8, 3.2), stone, folder="03 - Ponte antiga")
spawn_mesh("Arco topo", (985.0, 330.0, 318.0), (2.05, 0.8, 0.55), stone_light, folder="03 - Ponte antiga")
spawn_mesh("Tabuleiro da ponte", (985.0, 170.0, 12.0), (2.0, 1.35, 0.18), stone, folder="03 - Ponte antiga")

# Poste de entrada, lanternas e pontos de luz interativos.
for lamp_index, (lamp_x, lamp_y) in enumerate(((-2250.0, -100.0), (-1500.0, -120.0), (-780.0, -130.0), (80.0, -130.0), (640.0, -110.0), (1200.0, -100.0), (1940.0, -110.0)), 1):
    spawn_mesh("Poste de lanterna {:02d}".format(lamp_index), (lamp_x, lamp_y, 145.0), (0.13, 0.13, 2.9), wood_light, cylinder_mesh, folder="04 - Lanternas")
    spawn_mesh("Lanterna {:02d}".format(lamp_index), (lamp_x, lamp_y, 292.0), (0.22, 0.22, 0.3), lantern_glow, folder="04 - Lanternas")
    spawn_light("Luz de lanterna {:02d}".format(lamp_index), (lamp_x, lamp_y, 280.0), tagged=lamp_index in (2, 5))

# Janelas e iluminação ambiente.
for house_x, house_y, house_height in (
    (-1710.0, 390.0, 230.0), (-1250.0, 540.0, 275.0),
    (-610.0, 460.0, 310.0), (-100.0, 570.0, 360.0),
    (500.0, 450.0, 300.0), (1050.0, 540.0, 280.0),
    (1710.0, 470.0, 250.0),
):
    spawn_light("Brilho de janela", (house_x, house_y - 150.0, house_height * 0.68), 420.0, 260.0, (1.0, 0.48, 0.2))

directional = editor_library.spawn_actor_from_class(
    unreal.DirectionalLight,
    unreal.Vector(0.0, 0.0, 1000.0),
    unreal.Rotator(-32.0, -28.0, 0.0),
)
directional.set_actor_label("Luz fria da noite")
directional_component = directional.get_component_by_class(unreal.DirectionalLightComponent)
directional_component.set_editor_property("intensity", 0.55)
directional_component.set_editor_property("light_color", unreal.Color(r=122, g=148, b=199, a=255))

sky = editor_library.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 600.0), unreal.Rotator(0.0, 0.0, 0.0))
sky.set_actor_label("Ambiente frio")
sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
sky_component.set_editor_property("intensity", 0.22)
sky_component.set_editor_property("cast_shadows", False)

fog = editor_library.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
fog.set_actor_label("Neblina azulada do vale")
fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
fog_component.set_editor_property("fog_density", 0.018)
fog_component.set_editor_property("fog_height_falloff", 0.28)
fog_component.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.16, 0.22, 0.32, 1.0))
fog_component.set_editor_property("start_distance", 900.0)
fog_component.set_editor_property("fog_max_opacity", 0.68)

# Placa da vila, checkpoint e saída com volumes de sobreposição.
spawn_mesh("Placa Vale Sombrio", (-2040.0, 60.0, 150.0), (1.8, 0.15, 0.58), wood, folder="01 - Floresta")
spawn_mesh("Marco checkpoint", (1210.0, 280.0, 105.0), (0.35, 0.35, 1.05), stone_light, folder="06 - Jogabilidade")
spawn_trigger("Checkpoint da ponte", "Checkpoint", (1210.0, 0.0, 110.0), (1.1, 1.4, 1.2))
spawn_mesh("Portal da saida", (2640.0, 300.0, 170.0), (0.42, 0.55, 3.4), stone, folder="06 - Jogabilidade")
spawn_trigger("Conclusao do Vale", "Exit", (2680.0, 0.0, 110.0), (1.35, 1.5, 1.3))

player_start = editor_library.spawn_actor_from_class(
    unreal.PlayerStart,
    unreal.Vector(-2600.0, 0.0, 95.0),
    unreal.Rotator(0.0, 0.0, 0.0),
)
if player_start is None:
    raise RuntimeError("Não foi possível criar o ponto inicial do jogador.")
player_start.set_actor_label("Inicio - Floresta")
player_start.set_folder_path("06 - Jogabilidade")

if not editor_library.save_current_level():
    raise RuntimeError("A Unreal não conseguiu salvar LV_ValeSombrio.")

unreal.log("LV_ValeSombrio criado e salvo com geometria, iluminação, PlayerStart, checkpoint e gatilho final.")
