from pathlib import Path
import subprocess

project_root = Path(__file__).resolve().parent.parent
output_file = project_root / "Source" / "SoulGame" / "BuildInfo.h"

try:
    git_commit = subprocess.check_output(
        ["git", "rev-parse", "--short", "HEAD"],
        cwd=project_root,
        text=True,
        stderr=subprocess.DEVNULL
    ).strip()
except Exception:
    git_commit = "nogit"

output_file.write_text(
f"""#pragma once

#define SOULGAME_BUILD_INFO_GENERATED 1

#define SOULGAME_GAME_ID TEXT("SoulGame")
#define SOULGAME_GIT_COMMIT TEXT("{git_commit}")
""",
encoding="utf-8"
)

print(f"Generated: {output_file}")
print(f"Git commit: {git_commit}")