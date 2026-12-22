import glob
import os

import unreal


project_dir = unreal.Paths.project_dir()
generated_audio_dir = os.path.join(project_dir, "Content", "Audio", "Generated")
audio_paths = sorted(glob.glob(os.path.join(generated_audio_dir, "*.wav")))

if not audio_paths:
    raise RuntimeError(f"No generated WAV audio files found: {generated_audio_dir}")

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
for audio_path in audio_paths:
    filename = os.path.basename(audio_path)
    destination_path = "/Game/Audio/Ambience" if filename.startswith("AMB_") else "/Game/Audio/SFX"
    asset_name = os.path.splitext(filename)[0]

    task = unreal.AssetImportTask()
    task.filename = audio_path
    task.destination_path = destination_path
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    asset_tools.import_asset_tasks([task])

    asset_path = f"{destination_path}/{asset_name}"
    imported_asset = unreal.EditorAssetLibrary.load_asset(asset_path)
    if not isinstance(imported_asset, unreal.SoundWave):
        raise RuntimeError(f"Failed to import audio asset: {asset_path}")

unreal.EditorAssetLibrary.save_directory("/Game/Audio")
unreal.log(f"Imported {len(audio_paths)} generated audio files.")
