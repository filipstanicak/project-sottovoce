"""The four faces a contract is shown by, into the content repository's /Game/Ui.

Taken by the game itself, a picture each, standing in the sun:

    UnrealEditor.exe Sottovoce.uproject -game -windowed -ResX=512 -ResY=512 -SvPortrait
        -SvWear=vetraio -SvWalk=<empty file> -SvShots=<folder> -SvEvery=1

    SV_FACES=<folder with face_vetraio.png ...> UnrealEditor-Cmd ... -run=pythonscript -script=this
"""

import glob
import os

import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
for path in sorted(glob.glob(os.environ["SV_FACES"] + "/face_*.png")):
    name = os.path.splitext(os.path.basename(path))[0]
    task = unreal.AssetImportTask()
    task.filename, task.destination_path = path, "/Game/Ui"
    task.automated = task.replace_existing = True
    task.save = False
    tools.import_asset_tasks([task])
    face = unreal.load_asset("/Game/Ui/" + name)
    face.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
    face.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    face.set_editor_property("srgb", True)
    unreal.EditorAssetLibrary.save_loaded_asset(face)
    unreal.log("SVFACES " + name)
