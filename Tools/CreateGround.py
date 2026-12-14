"""UE Python commandlet. Refuse to replace an existing level."""
import unreal as ue

path = "/Game/Maps/L_CricketGround"
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
if ue.EditorAssetLibrary.does_asset_exist(path):
    raise RuntimeError("Level already exists")
if not levels.new_level(path):
    raise RuntimeError("Could not create map")
for cls, point in [(ue.CricketGround, ue.Vector(0, 0, 0)), (ue.PlayerStart, ue.Vector(0, 0, 300))]:
    if not actors.spawn_actor_from_class(cls, point):
        raise RuntimeError(str(cls))
if not levels.save_current_level():
    raise RuntimeError("Could not save ground")
ue.log("GROUND_MAP_SAVED")
