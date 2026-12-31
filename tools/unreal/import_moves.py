"""Bring the figures' further movements (sv-claude's tools/blender/moves.py) onto the skeletons they
already have, and the five everyday ones again. Run inside the editor by .ci/import_unreal_moves.sh.

Only the clips are kept: the mannequin they travelled on is thrown away with its folder.
"""
import os

import unreal

FROM = os.environ["SV_MOVES"]
ONLY = [n for n in os.environ.get("SV_ONLY", "").split(",") if n]  # These clips and no others; without it, all.
# The kills, each half of them (sv-claude's tools/blender/duels.py): the killer's own and what is done to everybody.
WHO = ("Vetraio", "Lucerna", "Pesatore", "Cantatrice", "Cerusico", "Giullare")
KINDS = ("Front", "Back", "RunFront", "RunBack", "Down")
KILLS = tuple("Slay" + k for k in KINDS) + tuple("Slain" + w + k for w in WHO for k in KINDS[:4]) + ("SlainAnyDown", "SlayAbove") + tuple("Slain%sAbove" % w for w in WHO)
KILLS += ("SlayBench", "SlayBehind", "SlainAnyBehind") + tuple("Slain%sBench" % w for w in WHO)
# WallRun before Run: a clip is known by how its name ends.
CLIPS = KILLS + ("Idle", "Walk", "Stroll", "Kill", "Stun", "Fall", "Rise", "Die", "Stagger", "Cough", "SitDown", "Sits", "StandUp",
         "Talk", "Work", "Sit", "WallRun", "Run", "Sprint", "Climb", "TopOut", "Vault", "Air", "Land", "Hang", "LeapUp", "Plunge", "Roll", "LeapLeft", "LeapRight", "BrakeL", "BrakeR")
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def bring(who):
    home = "/Game/Cast/%s/%s/SkeletalMeshes" % (who, who)
    skeleton = unreal.load_asset(home + "/Root_Skeleton")
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    common = pipeline.get_editor_property("common_skeletal_meshes_and_animations_properties")
    common.set_editor_property("import_only_animations", True)
    common.set_editor_property("skeleton", skeleton)
    # As they are made: at the engine's own thirty a second a run is sixteen poses.
    pipeline.get_editor_property("animation_pipeline").set_editor_property("custom_bone_animation_sample_rate", 60)
    task = unreal.AssetImportTask()
    task.filename = "%s/%s.glb" % (FROM, who.upper())
    task.destination_path = "/Game/Import/" + who
    task.automated, task.save, task.replace_existing = True, False, True
    task.options = unreal.InterchangePipelineStackOverride()
    task.options.add_pipeline(pipeline)
    tools.import_asset_tasks([task])
    done = []
    for path in assets.list_assets("/Game/Import/" + who):
        asset = unreal.load_asset(path)
        clip = next((c for c in CLIPS if asset.get_name().endswith(c)), None)
        if not isinstance(asset, unreal.AnimSequence) or clip is None or (ONLY and clip not in ONLY):
            continue
        to = "%s/%s%s" % (home, who, clip)
        if assets.does_asset_exist(to):
            assets.delete_asset(to)
        if assets.rename_asset(asset.get_path_name(), to):
            assets.save_asset(to)
            done.append("%s %.2f" % (clip, asset.get_play_length()))
    unreal.log("SVMOVES %s %d: %s" % (who, len(done), ", ".join(sorted(done))))


for name in sorted(os.listdir(FROM)):
    if name.endswith(".glb"):
        bring(name[:-4].lower())
assets.delete_directory("/Game/Import")
