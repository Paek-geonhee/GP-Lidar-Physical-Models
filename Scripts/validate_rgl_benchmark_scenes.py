import unreal


MAPS = (
    "LV_RGL_01_OpenField",
    "LV_RGL_02_SparseCity",
    "LV_RGL_03_DenseCity",
    "LV_RGL_04_StreetCanyon",
    "LV_RGL_05_MultiLevelIntersection",
)

editor_actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def count_matching(actors, token):
    return sum(1 for actor in actors if token in actor.get_actor_label())


for map_name in MAPS:
    path = f"/Game/RGLBenchmarks/Maps/{map_name}"
    if not unreal.EditorLevelLibrary.load_level(path):
        raise RuntimeError(f"Failed to load benchmark map: {path}")

    actors = editor_actors.get_all_level_actors()
    windows = count_matching(actors, "Window")
    floors = count_matching(actors, "Floor")
    vehicles = sum(
        1 for actor in actors
        if any(token in actor.get_actor_label() for token in ("Car_", "Vehicle_"))
        and actor.get_actor_label().endswith("_Body")
    )
    if windows == 0 or floors == 0 or vehicles == 0:
        raise RuntimeError(
            f"{map_name} is missing benchmark detail: "
            f"windows={windows} floors={floors} vehicles={vehicles}"
        )
    unreal.log(
        f"RGL_BENCHMARK_SCENE_VALID map={map_name} actors={len(actors)} "
        f"windows={windows} interior_floors={floors} vehicles={vehicles}"
    )

unreal.log("RGL benchmark scene validation complete: 5 maps")
