# Copyright (c) 2026 Bullet.S. MIT License.
#
# Sample content for the Fab gallery pictures (`.\Dev.ps1 gallery`), run INSIDE the Unreal Editor:
# a small project folder with the kind of mistakes a real one collects, under /Game/Demo, then its HTML report
# in <out dir>.
#
#   py "Tools/gallery_content.py" "<out dir>"   (or the folder in the ASSETDOCTOR_GALLERY_DIR environment variable)
#
# Every line it prints starts with "[gallery]". It recreates /Game/Demo only if it made that folder itself
# (a marker file in Content/Demo); a project's own Demo folder is left alone and the script stops.

import os
import sys

import unreal

ROOT = "/Game/Demo"
MARKER = os.path.join(unreal.Paths.project_content_dir(), "Demo", ".assetdoctor-gallery")


def log(message):
    unreal.log("[gallery] " + message)


def make(name, folder, asset_class, factory):
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory)
    if asset is None:
        log("could not create %s/%s" % (folder, name))
    return asset


def blueprint(name, folder, parent):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    return make(name, folder, unreal.Blueprint, factory)


def run(out_dir):
    library = unreal.EditorAssetLibrary
    if library.does_directory_exist(ROOT):
        if not os.path.exists(MARKER):
            log("FAIL /Game/Demo belongs to the project; use a blank project for the gallery")
            return
        library.delete_directory(ROOT)

    # Environment: materials without a prefix, with the wrong casing, a hyphen, a non-English name.
    for name in ("rock_mossy", "Wall-Old", "M_Concrete_Wet", "bark", "M_Ground", "M_metal_panel"):
        make(name, ROOT + "/Environment/Materials", unreal.Material, unreal.MaterialFactoryNew())
    make("石头", ROOT + "/Environment/Materials", unreal.Material, unreal.MaterialFactoryNew())
    for name in ("MI_Rock_Mossy", "rock_mossy_inst", "Ground_Dirt"):
        make(name, ROOT + "/Environment/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())

    # Characters and gameplay: Blueprints named after what they are, not their type.
    blueprint("Enemy", ROOT + "/Characters/Enemy", unreal.Character)
    blueprint("BP_Player", ROOT + "/Characters/Player", unreal.Character)
    blueprint("HealthComponent", ROOT + "/Characters/Player", unreal.ActorComponent)
    blueprint("door", ROOT + "/Gameplay", unreal.Actor)
    blueprint("BP_Pickup_Coin", ROOT + "/Gameplay", unreal.Actor)
    blueprint("spawnerVolume", ROOT + "/Gameplay", unreal.Actor)

    # Audio: a cue without its prefix.
    make("Footstep_Grass", ROOT + "/Audio", unreal.SoundCue, unreal.SoundCueFactoryNew())
    make("SC_Ambience_Forest", ROOT + "/Audio", unreal.SoundCue, unreal.SoundCueFactoryNew())

    # Folders: lowercase, a space, an empty one.
    make("M_Leaf", ROOT + "/Environment/foliage", unreal.Material, unreal.MaterialFactoryNew())
    make("M_Old_Sign", ROOT + "/Environment/Old Props", unreal.Material, unreal.MaterialFactoryNew())
    library.make_directory(ROOT + "/Environment/Unused")

    library.save_directory(ROOT)
    with open(MARKER, "w") as marker:
        marker.write("Made by Tools/gallery_content.py; deleted and recreated by it.\n")
    log("created %d assets under %s" % (len(library.list_assets(ROOT, True, False)), ROOT))

    # The HTML report of this folder before the fix.
    os.makedirs(out_dir, exist_ok=True)
    report = os.path.join(out_dir, "report.html")
    unreal.AssetDoctorLibrary.scan_to_html([ROOT], False, report, "")
    log("wrote " + report)

run(sys.argv[1] if len(sys.argv) > 1 else os.environ.get("ASSETDOCTOR_GALLERY_DIR") or os.path.join(unreal.Paths.project_saved_dir(), "Gallery"))
