"""A step of `make release`: the About page shows the version, so gen/ changes."""

import subprocess


def assets(step_id, title, settings, state, **kwargs):
    if state.dry_run:
        print("   - Would run make assets")
        return True
    return subprocess.run(["make", "assets"], check=False).returncode == 0
