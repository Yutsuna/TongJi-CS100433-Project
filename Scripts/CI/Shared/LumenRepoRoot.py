import sys
from pathlib import Path

__all__ = ["LUMEN_ENGINE_REPO_ROOT", "LUMEN_ENGINE_SCRIPTS_CI_ROOT", "LUMEN_ENGINE_SCRIPTS_ROOT", "LUMINA_REPO_ROOT"]

LUMINA_REPO_ROOT = Path(__file__).resolve().parents[3]
LUMEN_ENGINE_REPO_ROOT = LUMINA_REPO_ROOT / "ThirdParty" / "LumenEngine"
LUMEN_ENGINE_SCRIPTS_ROOT = LUMEN_ENGINE_REPO_ROOT / "Scripts"
LUMEN_ENGINE_SCRIPTS_CI_ROOT = LUMEN_ENGINE_SCRIPTS_ROOT / "CI"


for _entry in ( str( LUMINA_REPO_ROOT ), str( LUMEN_ENGINE_SCRIPTS_CI_ROOT ) ):

    if _entry not in sys.path:
        sys.path.insert( 0, _entry )
