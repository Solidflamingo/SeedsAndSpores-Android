import unreal


start_location = unreal.Vector(0.0, 0.0, 150.0)
start_rotation = unreal.Rotator(0.0, 0.0, 0.0)
player_start = next(
    (
        actor
        for actor in unreal.EditorLevelLibrary.get_all_level_actors()
        if isinstance(actor, unreal.PlayerStart)
    ),
    None,
)

if player_start is None:
    player_start = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PlayerStart,
        start_location,
        start_rotation,
    )
    if player_start is None:
        raise RuntimeError("Could not add PlayerStart to SeedSporeArena.")
    unreal.log("Added SeedSporePlayerStart at the arena center.")
else:
    player_start.set_actor_location(start_location, False, True)
    player_start.set_actor_rotation(start_rotation, False)
    unreal.log("Moved the existing SeedSporePlayerStart to the arena center.")

player_start.set_actor_label("SeedSporePlayerStart")
if not unreal.EditorLevelLibrary.save_current_level():
    raise RuntimeError("Could not save the SeedSporeArena map.")

unreal.log("Saved SeedSporeArena with a valid PlayerStart.")
