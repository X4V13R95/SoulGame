from pathlib import Path
import subprocess
import sys

launcher = (
    Path(__file__).resolve().parent
    / "Scripts/SoulGameMultiplayerTestLauncher.py"
)

sys.exit(
    subprocess.call([
        sys.executable,
        str(launcher),
        "--client",
        "--no-steam"
    ])
)
