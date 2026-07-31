"""Create the startup-level assets used by the game-mode coordinator fallback."""

import unreal


def create_level(level_name):
    asset_path = f"/Game/{level_name}"

    # The game mode creates the coordinator at runtime. Persisting only a blank
    # map avoids the editor scripting crash caused by spawning the C++ actor.
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.EditorAssetLibrary.delete_asset(asset_path)
    unreal.EditorLoadingAndSavingUtils.new_blank_map(False)

    world = unreal.EditorLevelLibrary.get_editor_world()
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, asset_path):
        raise RuntimeError(f"Failed to save {asset_path}")
    unreal.log(f"Saved startup level: {asset_path}")


def main():
    create_level("MapSelection")
    create_level("CameraMode")
    unreal.SystemLibrary.quit_game(unreal.EditorLevelLibrary.get_editor_world())


if __name__ == "__main__":
    main()
