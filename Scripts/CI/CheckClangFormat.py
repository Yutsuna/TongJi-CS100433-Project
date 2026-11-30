from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Shared import LUMINA_REPO_ROOT

from ThirdParty.LumenEngine.Scripts.CI.CheckClangFormat import CheckClangFormat

if __name__ == "__main__":
    sys.exit(CheckClangFormat().main([*sys.argv[1:], "--root", str(LUMINA_REPO_ROOT)]))
