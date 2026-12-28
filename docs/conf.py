"""Sphinx configuration for the LETRASOL documentation.

Build it with `make docs`, or `make docs-live` while writing.
"""

from datetime import date
from pathlib import Path

import sys


DOCS = Path(__file__).parent
ROOT = DOCS.parent
SITE = "https://ericof.github.io/letrasol/"
REPOSITORY = "https://github.com/ericof/letrasol"

project = "LETRASOL"
author = "Érico Andrei"
copyright = f"{date.today().year}, {author}"  # noqa: A001
release = version = (ROOT / "version.txt").read_text(encoding="utf-8").strip()

extensions = [
    "myst_parser",
    "sphinx_copybutton",
    "sphinx_design",
    "sphinxext.opengraph",
]

exclude_patterns = ["_build", "_generated"]
suppress_warnings = ["myst.header"]

# -- MyST ------------------------------------------------------------------

myst_enable_extensions = ["attrs_inline", "colon_fence", "deflist"]
myst_heading_anchors = 3

# tools/pages.py writes these at deploy time, with the list of releases and the
# commit of the development build. A local build says where to find them.
GENERATED = DOCS / "_generated"
FALLBACKS = {
    "releases.md": f"This copy was built without the list of releases. "
    f"See [the releases on GitHub]({REPOSITORY}/releases).\n",
    "development.md": "Built from the latest commit on `main`.\n",
}
GENERATED.mkdir(exist_ok=True)
for name, text in FALLBACKS.items():
    if not (GENERATED / name).exists():
        (GENERATED / name).write_text(text, encoding="utf-8")

# The palette, by day and by night, from tools/art.py.
sys.path.insert(0, str(ROOT / "tools"))
import art  # noqa: E402


ROLES = [
    "See-through",
    "Panel, empty tile",
    "Grey tile",
    "Green tile",
    "Yellow tile",
    "Text",
    *[f"Sky {n}" for n in range(1, 6)],
    "Sun",
    "Far mountains",
    "Near mountains",
    "Sea",
    "Silhouettes",
]


def swatch(rgb):
    """A cell with the colour and its HTML code. MSX levels go from 0 to 7."""
    colour = "#" + "".join(f"{round(v * 255 / 7):02x}" for v in rgb)
    square = f'<span class="ls-swatch" style="background:{colour}"></span>'
    return f"<td>{square}<code>{colour}</code></td>"


def palette_table():
    days, nights = art.palette(), art.palette(night=True)
    rows = [
        f"<tr><td>{n}</td><td>{role}</td>{swatch(day)}{swatch(night)}</tr>"
        for n, (role, day, night) in enumerate(zip(ROLES, days, nights, strict=True))
    ]
    head = "<tr><th>#</th><th>Use</th><th>Day</th><th>Night</th></tr>"
    body = "\n".join(rows)
    table = f"<thead>{head}</thead><tbody>\n{body}\n</tbody>"
    return f'<table class="ls-palette">{table}</table>\n'


(GENERATED / "palette.md").write_text(palette_table(), encoding="utf-8")

# -- HTML ------------------------------------------------------------------

html_theme = "furo"
html_title = "LETRASOL"
html_baseurl = SITE
html_static_path = ["_static"]
html_css_files = [
    "https://fonts.googleapis.com/css2?family=Press+Start+2P&display=swap",
    "letrasol.css",
]
html_logo = "_static/screens/logo.png"
html_favicon = "_static/screens/icon.png"
html_show_sourcelink = False
html_theme_options = {
    "sidebar_hide_name": True,
    "source_repository": f"{REPOSITORY}/",
    "source_branch": "main",
    "source_directory": "docs/",
    "top_of_page_buttons": ["edit"],
    # The game's sunset: pink and orange by day, the sun's yellow by night.
    "light_css_variables": {
        "color-brand-primary": "#a3266a",
        "color-brand-content": "#a3266a",
        "color-brand-visited": "#7b2a8f",
        "color-admonition-background": "#fdf1ec",
    },
    "dark_css_variables": {
        "color-brand-primary": "#ffb46d",
        "color-brand-content": "#ffb46d",
        "color-brand-visited": "#e39bd0",
        "color-background-primary": "#140c26",
        "color-background-secondary": "#1d1236",
        "color-background-hover": "#2a1a4a",
        "color-background-border": "#3a2760",
        "color-sidebar-background": "#1d1236",
        "color-card-background": "#1d1236",
    },
    "footer_icons": [
        {
            "name": "GitHub",
            "url": REPOSITORY,
            "html": '<svg stroke="currentColor" fill="currentColor" stroke-width="0" '
            'viewBox="0 0 16 16"><path fill-rule="evenodd" d="M8 0C3.58 0 0 3.58 0 '
            "8c0 3.54 2.29 6.53 5.47 7.59.4.07.55-.17.55-.38 0-.19-.01-.82-.01-1.49"
            "-2.01.37-2.53-.49-2.69-.94-.09-.23-.48-.94-.82-1.13-.28-.15-.68-.52-.01"
            "-.53.63-.01 1.08.58 1.23.82.72 1.21 1.87.87 2.33.66.07-.52.28-.87.51-1.07"
            "-1.78-.2-3.64-.89-3.64-3.95 0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 "
            "0 0 .67-.21 2.2.82.64-.18 1.32-.27 2-.27.68 0 1.36.09 2 .27 1.53-1.04 "
            "2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 1.27.82 2.15 0 3.07-1.87 "
            "3.75-3.65 3.95.29.25.54.73.54 1.48 0 1.07-.01 1.93-.01 2.2 0 .21.15.46.55"
            '.38A8.013 8.013 0 0016 8c0-4.42-3.58-8-8-8z"></path></svg>',
            "class": "",
        },
    ],
}

# -- Link previews and checks ----------------------------------------------

ogp_site_url = SITE
ogp_image = f"{SITE}_static/screens/round.gif"
ogp_description_length = 200

linkcheck_ignore = [
    # The development build and the latest release exist only once deployed.
    rf"{SITE}.*",
    r"https://webmsx\.org/.*",
    # Anchors on GitHub are made in the browser.
    r"https://github\.com/.*#.*",
]
# A release download always redirects to GitHub's file storage.
linkcheck_allowed_redirects = {
    r"https://github\.com/ericof/letrasol/releases/.*": (
        r"https://release-assets\.githubusercontent\.com/.*"
    ),
}
