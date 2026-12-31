#!/usr/bin/env python3
"""Assemble a static Stochesia playtest from the local repository."""

import argparse
import csv
import json
import re
import shutil
from pathlib import Path


def copy(source, destination):
    if not source.is_file():
        raise FileNotFoundError(source)
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, destination)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("repo", type=Path, help="Path to the Stochesia repository")
    parser.add_argument("--binary", required=True, type=Path,
                        help="Freshly compiled stochesia-binary.js")
    args = parser.parse_args()

    repo = args.repo.resolve()
    website = repo / "web"
    library = repo / "map_tile_library"
    dist = Path(__file__).resolve().parent / "dist"
    dist.mkdir(exist_ok=True)

    for name in ("index.html", "style.css", "app.js", "animation-view.js",
                 "assets/river-basin.webp"):
        copy(website / name, dist / name)
    copy(args.binary, dist / "stochesia-binary.js")

    # Static hosts ignore query strings when looking up a file. Give each
    # catalogue its own path instead of using the local Node server's endpoint.
    script = dist / "animation-view.js"
    source = script.read_text()
    old = '"runtime-assets/catalogue.json?theme=" + theme'
    new = '"runtime-assets/catalogue-" + theme + ".json"'
    if old not in source:
        raise RuntimeError("Catalogue fetch changed. Review the packaging script.")
    script.write_text(source.replace(old, new))

    # Keep the playtest clearly labelled while the real game loop is in progress.
    index = dist / "index.html"
    html = index.read_text()
    old_note = "<p>Explore the field and see what each click sends to the game.</p>"
    new_note = "<p>Prototype board and animation preview. Game rules are still being connected.</p>"
    if old_note not in html:
        raise RuntimeError("Homepage content changed. Review the prototype label.")
    index.write_text(html.replace(old_note, new_note))

    visual_source = (library / "src/fe8_unit_visuals.cpp").read_text()
    sheets = set(re.findall(
        r'"(graphics/unit_icon/(?:move|wait)/[^"]+\.png)"', visual_source
    ))
    if not sheets:
        raise RuntimeError("No unit sprite sheets found.")
    for sheet in sorted(sheets):
        copy(library / "assets/fe8" / sheet,
             dist / "runtime-assets/assets/fe8" / sheet)

    for name in ("player", "enemy", "npc", "p4"):
        relative = f"graphics/unit_icon/palette/unit_icon_pal_{name}.agbpal"
        copy(library / "assets/fe8" / relative,
             dist / "runtime-assets/assets/fe8" / relative)

    themes = {"4": [], "19": []}
    with (library / "data/catalogue.tsv").open(newline="") as source_file:
        for row in csv.DictReader(source_file, delimiter="\t"):
            theme = row["theme_id"]
            if theme not in themes:
                continue
            asset = row["relative_png"]
            if not re.fullmatch(r"assets/theme_[\w/-]+\.png", asset):
                raise ValueError(f"Unexpected asset path: {asset}")
            themes[theme].append([
                int(row["class_id"]), int(row["subclass_id"]),
                int(row["orientation_id"]), asset
            ])
            copy(library / asset, dist / "runtime-assets" / asset)

    for theme, entries in themes.items():
        if not entries:
            raise RuntimeError(f"Missing terrain theme {theme}.")
        destination = dist / f"runtime-assets/catalogue-{theme}.json"
        destination.write_text(json.dumps(entries, separators=(",", ":")))
    print(f"Prepared {len(sheets)} unit sheets and "
          f"{sum(map(len, themes.values()))} terrain tiles in {dist}.")


if __name__ == "__main__":
    main()
