from pathlib import Path

import ctypes
import pytest
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))


@pytest.fixture(scope="session")
def compile_c(tmp_path_factory):
    """Compile some of the game's plain C for this computer, and load it."""
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if not compiler:
        pytest.skip("no C compiler")

    def build(*sources):
        out = tmp_path_factory.mktemp("lib") / "game.so"
        flags = ["-std=c11", "-Wall", "-Werror", "-shared", "-fPIC"]
        files = [ROOT / source for source in sources]
        subprocess.run([compiler, *flags, "-o", out, *files], check=True)
        return ctypes.CDLL(str(out))

    return build
