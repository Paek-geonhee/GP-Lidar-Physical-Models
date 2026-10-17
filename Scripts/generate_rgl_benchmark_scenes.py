import math
import random
import unreal


ROOT = "/Game/RGLBenchmarks"
MAP_ROOT = ROOT + "/Maps"
MATERIAL_ROOT = ROOT + "/Materials"
SEED = 240927

editor_actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
cylinder_mesh = unreal.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")
sphere_mesh = unreal.load_asset("/Engine/BasicShapes/Sphere.Sphere")
lidar_blueprint = unreal.load_asset("/Game/BP_LidarTesterActor.BP_LidarTesterActor")


def make_unlit_material(name, color):
    asset_path = f"{MATERIAL_ROOT}/{name}"
    existing = unreal.load_asset(asset_path)
    if existing:
        return existing

    material = asset_tools.create_asset(
        name, MATERIAL_ROOT, unreal.Material, unreal.MaterialFactoryNew()
    )
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", False)
    expression = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -300, 0
    )
    expression.set_editor_property("constant", unreal.LinearColor(*color, 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(
        expression, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR
    )
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


materials = {
    "ground": make_unlit_material("M_Unlit_Ground", (0.055, 0.065, 0.075)),
    "road": make_unlit_material("M_Unlit_Road", (0.025, 0.028, 0.032)),
    "building": make_unlit_material("M_Unlit_Building", (0.42, 0.47, 0.52)),
    "accent": make_unlit_material("M_Unlit_Accent", (0.72, 0.22, 0.08)),
    "target": make_unlit_material("M_Unlit_Target", (0.78, 0.78, 0.72)),
    "window": make_unlit_material("M_Unlit_Window", (0.025, 0.11, 0.18)),
    "interior": make_unlit_material("M_Unlit_Interior", (0.16, 0.17, 0.18)),
    "vehicle": make_unlit_material("M_Unlit_Vehicle", (0.12, 0.28, 0.62)),
    "tire": make_unlit_material("M_Unlit_Tire", (0.012, 0.014, 0.018)),
}


def spawn_mesh(mesh, label, location, dimensions, material, rotation=None, folder="Geometry"):
    rotation = rotation or unreal.Rotator(0.0, 0.0, 0.0)
    actor = editor_actors.spawn_actor_from_object(mesh, unreal.Vector(*location), rotation)
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    actor.set_actor_scale3d(
        unreal.Vector(dimensions[0] / 100.0, dimensions[1] / 100.0, dimensions[2] / 100.0)
    )
    component = actor.static_mesh_component
    component.set_material(0, material)
    component.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    return actor


def cube(label, x, y, z, sx, sy, sz, material="building", folder="Geometry"):
    return spawn_mesh(cube_mesh, label, (x, y, z), (sx, sy, sz), materials[material], folder=folder)


def cylinder(label, x, y, z, radius, height, material="accent", folder="Geometry"):
    return spawn_mesh(
        cylinder_mesh, label, (x, y, z), (radius * 2.0, radius * 2.0, height),
        materials[material], folder=folder
    )


def sphere(label, x, y, z, diameter, material="target", folder="Geometry"):
    return spawn_mesh(
        sphere_mesh, label, (x, y, z), (diameter, diameter, diameter),
        materials[material], folder=folder
    )


def add_ground(size=30000.0):
    cube("Ground", 0, 0, -25, size, size, 50, "ground", "Environment")


def add_sensor(x=0.0, y=0.0, z=250.0, yaw=0.0):
    if lidar_blueprint:
        actor = editor_actors.spawn_actor_from_object(
            lidar_blueprint, unreal.Vector(x, y, z), unreal.Rotator(0.0, yaw, 0.0)
        )
        actor.set_actor_label("BP_LidarBenchmark")
        actor.set_folder_path("Sensors")


def begin_map(name):
    path = f"{MAP_ROOT}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not unreal.EditorLevelLibrary.load_level(path):
            raise RuntimeError(f"Failed to load existing level: {path}")
        for actor in editor_actors.get_all_level_actors():
            editor_actors.destroy_actor(actor)
    elif not unreal.EditorLevelLibrary.new_level(path):
        raise RuntimeError(f"Failed to create level: {path}")
    return path


def finish_map(path):
    if not unreal.EditorLevelLibrary.save_current_level():
        raise RuntimeError(f"Failed to save level: {path}")
    unreal.log(f"RGL benchmark map saved: {path}")


def build_open_field():
    path = begin_map("LV_RGL_01_OpenField")
    add_ground(30000)
    add_sensor(0, 0, 250)
    distances = [1500, 3000, 5000, 7500, 10000]
    for ring, distance in enumerate(distances):
        for index in range(8):
            angle = math.radians(index * 45 + ring * 7)
            x, y = math.cos(angle) * distance, math.sin(angle) * distance
            if index % 3 == 0:
                cylinder(f"TargetCylinder_{ring}_{index}", x, y, 150, 120, 300)
            elif index % 3 == 1:
                sphere(f"TargetSphere_{ring}_{index}", x, y, 140, 280)
            else:
                cube(f"TargetBox_{ring}_{index}", x, y, 175, 250, 250, 350, "target")
    field_rng = random.Random(SEED + 10)
    add_building("FieldOperationsBuilding", 6200, -5200, 2200, 1600, 1500, field_rng)
    add_building("FieldGarage", -6500, 4800, 2600, 1800, 1100, field_rng)
    for index in range(8):
        add_vehicle(f"FieldVehicle_{index}", -2800 + index * 800,
                    3500 + (index % 2) * 420, 0.0 if index % 2 == 0 else 180.0)
    finish_map(path)


def add_building(prefix, x, y, width, depth, height, rng):
    wall = 45.0
    floor_height = 360.0
    floor_count = max(1, min(10, int(height / floor_height)))
    folder = f"Buildings/{prefix}"

    # Four thin walls replace the old solid box. The split front wall leaves a
    # real entrance opening so LiDAR rays can reach the interior floor plates.
    cube(f"{prefix}_RearWall", x, y + depth / 2 - wall / 2, height / 2,
         width, wall, height, "building", folder)
    cube(f"{prefix}_LeftWall", x - width / 2 + wall / 2, y, height / 2,
         wall, depth, height, "building", folder)
    cube(f"{prefix}_RightWall", x + width / 2 - wall / 2, y, height / 2,
         wall, depth, height, "building", folder)
    entrance_width = min(360.0, width * 0.28)
    side_width = (width - entrance_width) / 2
    cube(f"{prefix}_FrontLeft", x - (entrance_width + side_width) / 2,
         y - depth / 2 + wall / 2, height / 2, side_width, wall, height,
         "building", folder)
    cube(f"{prefix}_FrontRight", x + (entrance_width + side_width) / 2,
         y - depth / 2 + wall / 2, height / 2, side_width, wall, height,
         "building", folder)

    # Floors, a central divider, and the open entrance provide simple interior
    # geometry without replacing the benchmark's primitive-mesh character.
    for floor in range(floor_count + 1):
        floor_z = min(height - 20.0, floor * floor_height + 20.0)
        cube(f"{prefix}_Floor_{floor}", x, y, floor_z,
             width - wall * 2, depth - wall * 2, 35, "interior", folder)
    if floor_count > 1:
        cube(f"{prefix}_InteriorDivider", x, y + depth * 0.08, height * 0.42,
             wall, depth * 0.58, height * 0.84, "interior", folder)

    # Dark inset window panels and mullions make each facade readable as a
    # building while keeping every part a basic cube.
    window_rows = min(8, floor_count)
    window_columns = max(2, min(5, int(width / 450.0)))
    usable_width = width - 180.0
    panel_width = usable_width / window_columns * 0.68
    for row in range(window_rows):
        z = min(height - 150.0, 185.0 + row * floor_height)
        for column in range(window_columns):
            wx = x - usable_width / 2 + usable_width * (column + 0.5) / window_columns
            cube(f"{prefix}_WindowFront_{row}_{column}", wx,
                 y - depth / 2 - 7, z, panel_width, 14, 155, "window", folder)
            cube(f"{prefix}_WindowRear_{row}_{column}", wx,
                 y + depth / 2 + 7, z, panel_width, 14, 155, "window", folder)
        side_panel_depth = max(160.0, (depth - 220.0) * 0.42)
        cube(f"{prefix}_WindowLeft_{row}", x - width / 2 - 7, y, z,
             14, side_panel_depth, 155, "window", folder)
        cube(f"{prefix}_WindowRight_{row}", x + width / 2 + 7, y, z,
             14, side_panel_depth, 155, "window", folder)

    cube(f"{prefix}_Roof", x, y, height - 15, width, depth, 30, "building", folder)
    if height > 1400:
        cube(f"{prefix}_RoofUnit", x + width * 0.18, y, height + 90,
             min(320.0, width * 0.25), min(360.0, depth * 0.25), 180,
             "interior", folder)


def add_vehicle(prefix, x, y, yaw=0.0, color="vehicle"):
    folder = "Vehicles"
    rotation = unreal.Rotator(0.0, yaw, 0.0)
    spawn_mesh(cube_mesh, f"{prefix}_Body", (x, y, 85), (430, 185, 85),
               materials[color], rotation, folder)
    spawn_mesh(cube_mesh, f"{prefix}_Cabin", (x - 20, y, 155), (220, 165, 75),
               materials["window"], rotation, folder)
    for longitudinal in (-135, 135):
        for lateral in (-98, 98):
            radians = math.radians(yaw)
            wheel_x = x + math.cos(radians) * longitudinal - math.sin(radians) * lateral
            wheel_y = y + math.sin(radians) * longitudinal + math.cos(radians) * lateral
            spawn_mesh(cube_mesh, f"{prefix}_Wheel_{longitudinal}_{lateral}",
                       (wheel_x, wheel_y, 48), (72, 34, 72), materials["tire"],
                       rotation, folder)


def add_city_block(prefix, cx, cy, block_size, density, rng, height_range):
    margin = 250.0
    slots = max(1, density)
    cell = (block_size - margin * 2.0) / slots
    for ix in range(slots):
        for iy in range(slots):
            width = cell * rng.uniform(0.55, 0.82)
            depth = cell * rng.uniform(0.55, 0.82)
            height = rng.uniform(*height_range)
            x = cx - block_size / 2 + margin + cell * (ix + 0.5)
            y = cy - block_size / 2 + margin + cell * (iy + 0.5)
            add_building(f"{prefix}_{ix}_{iy}", x, y, width, depth, height, rng)


def build_city_grid(name, grid_count, block_size, road_width, density, height_range, seed_offset):
    path = begin_map(name)
    extent = grid_count * block_size + (grid_count + 1) * road_width
    add_ground(extent + 3000)
    rng = random.Random(SEED + seed_offset)
    pitch = block_size + road_width
    origin = -((grid_count - 1) * pitch) / 2
    for ix in range(grid_count):
        for iy in range(grid_count):
            add_city_block(
                f"Building_{ix}_{iy}", origin + ix * pitch, origin + iy * pitch,
                block_size, density, rng, height_range
            )
    vehicle_count = 10 if density == 1 else 24
    for index in range(vehicle_count):
        road_index = rng.randrange(grid_count + 1)
        along = rng.uniform(-extent * 0.42, extent * 0.42)
        road_axis = origin - pitch / 2 + road_index * pitch
        if index % 2 == 0:
            add_vehicle(f"CityCar_{index}", along, road_axis + rng.choice((-280, 280)), 0.0)
        else:
            add_vehicle(f"CityCar_{index}", road_axis + rng.choice((-280, 280)), along, 90.0)
    add_sensor(0, 0, 300)
    finish_map(path)


def build_street_canyon():
    path = begin_map("LV_RGL_04_StreetCanyon")
    add_ground(32000)
    cube("Road", 0, 0, 5, 26000, 2200, 10, "road", "Roads")
    rng = random.Random(SEED + 40)
    for side in (-1, 1):
        for index in range(18):
            x = -12750 + index * 1500
            width = 1250
            depth = rng.uniform(1800, 2800)
            height = rng.uniform(2500, 8500)
            y = side * (1100 + depth / 2 + 180)
            add_building(f"Canyon_{side}_{index}", x, y, width, depth, height, rng)
    for index in range(12):
        x = -11000 + index * 2000
        cylinder(f"StreetPole_L_{index}", x, -850, 300, 35, 600)
        cylinder(f"StreetPole_R_{index}", x, 850, 300, 35, 600)
    for index in range(14):
        add_vehicle(f"CanyonCar_{index}", -11200 + index * 1700,
                    -430 if index % 2 == 0 else 430, 0.0 if index % 3 else 180.0)
    add_sensor(-10500, 0, 260)
    finish_map(path)


def build_multilevel_intersection():
    path = begin_map("LV_RGL_05_MultiLevelIntersection")
    add_ground(30000)
    cube("Road_X", 0, 0, 5, 26000, 2600, 10, "road", "Roads")
    cube("Road_Y", 0, 0, 7, 2600, 26000, 14, "road", "Roads")
    cube("OverpassDeck", 0, 0, 700, 22000, 1500, 120, "target", "Infrastructure")
    for x in range(-9000, 9001, 3000):
        cube(f"BridgePier_{x}", x, 0, 350, 350, 900, 700, "building", "Infrastructure")
    for quadrant_x in (-1, 1):
        for quadrant_y in (-1, 1):
            for ix in range(3):
                for iy in range(3):
                    width = 1200
                    depth = 1200
                    height = 1800 + (ix + iy) * 550
                    x = quadrant_x * (3200 + ix * 1450)
                    y = quadrant_y * (3200 + iy * 1450)
                    add_building(f"Corner_{quadrant_x}_{quadrant_y}_{ix}_{iy}",
                                 x, y, width, depth, height,
                                 random.Random(SEED + 50 + ix * 7 + iy))
    for index in range(16):
        lane = -520 if index % 2 == 0 else 520
        offset = -9000 + index * 1200
        if index < 8:
            add_vehicle(f"IntersectionCar_X_{index}", offset, lane, 0.0)
        else:
            add_vehicle(f"IntersectionCar_Y_{index}", lane, offset - 9600, 90.0)
    add_sensor(-3200, -3200, 300, 45)
    finish_map(path)


def main():
    if not all((cube_mesh, cylinder_mesh, sphere_mesh)):
        raise RuntimeError("One or more Engine basic-shape meshes could not be loaded")

    build_open_field()
    build_city_grid("LV_RGL_02_SparseCity", 4, 4200, 1800, 1, (900, 2800), 20)
    build_city_grid("LV_RGL_03_DenseCity", 6, 3200, 1200, 2, (1200, 5200), 30)
    build_street_canyon()
    build_multilevel_intersection()
    unreal.EditorAssetLibrary.save_directory(ROOT, True, True)
    unreal.log("RGL benchmark scene generation complete: 5 maps")


main()
