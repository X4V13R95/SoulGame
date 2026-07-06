#
# SoulGame Multiplayer Test Launcher
#
# Utility script used to quickly launch SoulGame for local multiplayer testing.
#
# Features:
# - Automatically discovers the .uproject located in the same directory as this script.
# - Launches either a dedicated server (--server) or a game client (--client/--game).
# - Automatically uses UnrealEditor from PATH when available.
# - Prompts for UnrealEditor with a file picker when it is not found.
# - Allows overriding the UnrealEditor location.
# - Supports common dedicated server command line settings:
#     --server-location
#     --num-public-connections
#     --match-time
#     --pre-match-time
#     --post-match-time
#     --item-respawn-delay-min
#     --item-respawn-delay-max
#     --points-lost-after-death
#     --items-pickup-policy
# - Optional Steam disabling through --no-steam.
# - Optional debugger synchronization through --wait-for-attach.
#
# Examples:
#
# Launch a dedicated server:
# python SoulGameMultiplayerTestLauncher.py --server
#
# Launch a dedicated server with location:
# python SoulGameMultiplayerTestLauncher.py --server --server-location IT
#
# Launch a standalone client:
# python SoulGameMultiplayerTestLauncher.py --client
#

from pathlib import Path
import argparse
import os
import shlex
import shutil
import subprocess
import sys


WINDOWED_GAME_WIDTH_FRACTION = 0.85
WINDOWED_GAME_HEIGHT_FRACTION = 0.75
WINDOWED_GAME_MIN_WIDTH = 960
WINDOWED_GAME_MIN_HEIGHT = 540
WINDOWED_GAME_SCREEN_MARGIN = 80


def editor_executable_name() -> str:
    return "UnrealEditor.exe" if sys.platform == "win32" else "UnrealEditor"


def editor_executable_names() -> list[str]:
    if sys.platform == "win32":
        return ["UnrealEditor.exe"]

    return ["UnrealEditor", "UnrealEditor.exe"]


def is_unreal_editor_executable(path: Path) -> bool:
    return path.is_file() and path.name in editor_executable_names()


def resolve_editor_path(path: Path) -> Path:
    if path.is_dir():
        candidates = [
            path / editor_executable_name(),
            path / "Contents" / "MacOS" / "UnrealEditor",
        ]

        for candidate in candidates:
            if is_unreal_editor_executable(candidate):
                return candidate

    if is_unreal_editor_executable(path):
        return path

    raise FileNotFoundError(f"UnrealEditor executable not found: {path}")


def is_path_entry_present(directory: Path, path_value: str) -> bool:
    wanted = os.path.normcase(os.path.normpath(str(directory)))

    for entry in path_value.split(os.pathsep):
        if not entry:
            continue

        if os.path.normcase(os.path.normpath(entry)) == wanted:
            return True

    return False


def add_directory_to_current_process_path(directory: Path) -> bool:
    if is_path_entry_present(directory, os.environ.get("PATH", "")):
        return False

    os.environ["PATH"] = f"{directory}{os.pathsep}{os.environ.get('PATH', '')}"
    return True


def add_directory_to_windows_user_path(directory: Path) -> bool:
    import ctypes
    import winreg

    directory_value = str(directory)

    with winreg.OpenKey(
        winreg.HKEY_CURRENT_USER,
        "Environment",
        0,
        winreg.KEY_READ | winreg.KEY_WRITE,
    ) as key:
        try:
            current_path, value_type = winreg.QueryValueEx(key, "Path")
        except FileNotFoundError:
            current_path = ""
            value_type = winreg.REG_EXPAND_SZ

        if is_path_entry_present(directory, current_path):
            return False

        new_path = (
            f"{current_path}{os.pathsep}{directory_value}"
            if current_path
            else directory_value
        )
        winreg.SetValueEx(key, "Path", 0, value_type, new_path)

    if not is_path_entry_present(directory, os.environ.get("PATH", "")):
        os.environ["PATH"] = f"{directory_value}{os.pathsep}{os.environ.get('PATH', '')}"

    hwnd_broadcast = 0xFFFF
    wm_settingchange = 0x001A
    smto_abortifhung = 0x0002
    result = ctypes.c_ulong()
    ctypes.windll.user32.SendMessageTimeoutW(
        hwnd_broadcast,
        wm_settingchange,
        0,
        "Environment",
        smto_abortifhung,
        5000,
        ctypes.byref(result),
    )

    return True


def get_unix_shell_profile_path() -> Path:
    shell_name = Path(os.environ.get("SHELL", "")).name

    if shell_name == "zsh":
        return Path.home() / (".zprofile" if sys.platform == "darwin" else ".zshrc")

    if shell_name == "bash":
        return Path.home() / (".bash_profile" if sys.platform == "darwin" else ".bashrc")

    return Path.home() / ".profile"


def add_directory_to_unix_user_path(directory: Path) -> tuple[bool, Path]:
    profile_path = get_unix_shell_profile_path()
    directory_value = str(directory)
    quoted_directory = shlex.quote(directory_value)
    export_line = f"export PATH={quoted_directory}:$PATH"

    profile_text = ""

    if profile_path.exists():
        profile_text = profile_path.read_text(encoding="utf-8")

        if directory_value in profile_text:
            add_directory_to_current_process_path(directory)
            return False, profile_path

    prefix = "\n" if profile_text and not profile_text.endswith("\n") else ""
    newline = "\n" if profile_text else ""
    profile_path.write_text(
        f"{profile_text}{prefix}{newline}"
        "# Added by SoulGame multiplayer test launcher\n"
        f"{export_line}\n",
        encoding="utf-8",
    )
    add_directory_to_current_process_path(directory)

    return True, profile_path


def add_directory_to_user_path(directory: Path) -> tuple[bool, str]:
    if sys.platform == "win32":
        added = add_directory_to_windows_user_path(directory)
        return added, "your user PATH"

    added, profile_path = add_directory_to_unix_user_path(directory)
    return added, str(profile_path)


def format_editor_name_for_message() -> str:
    return "UnrealEditor.exe" if sys.platform == "win32" else "UnrealEditor"


def format_path_update_message(target: str, added: bool) -> str:
    editor_name = format_editor_name_for_message()

    if added:
        return (
            f"The {editor_name} directory was added to {target}. "
            "New terminals may need to be reopened."
        )

    return f"The {editor_name} directory is already in {target}."


def ask_to_add_editor_to_path(root, messagebox, editor_path: Path) -> None:
    editor_name = format_editor_name_for_message()

    if not messagebox.askyesno(
        "Update PATH",
        f"Do you want to add the {editor_name} directory to the PATH environment variable?",
        parent=root,
    ):
        return

    try:
        added, target = add_directory_to_user_path(editor_path.parent)
    except Exception as exc:
        messagebox.showerror(
            "Update PATH",
            f"Could not update PATH:\n\n{exc}",
            parent=root,
        )
        return

    messagebox.showinfo(
        "Update PATH",
        format_path_update_message(target, added),
        parent=root,
    )


def add_selected_editor_directory_to_current_path(path: Path) -> None:
    add_directory_to_current_process_path(path.parent)


def select_editor_exe_with_dialog() -> Path:
    import tkinter as tk
    from tkinter import filedialog, messagebox

    editor_name = editor_executable_name()
    dialog_title = f"Select {editor_name}"

    root = tk.Tk()
    root.withdraw()
    root.attributes("-topmost", True)

    messagebox.showinfo(
        dialog_title,
        f"{editor_name} was not found in PATH.\n\nPlease select {editor_name}.",
        parent=root,
    )

    selected = filedialog.askopenfilename(
        title=dialog_title,
        filetypes=[
            (editor_name, editor_name),
            ("Executable files", "*.exe"),
            ("All files", "*.*"),
        ],
        parent=root,
    )

    if not selected:
        root.destroy()
        raise FileNotFoundError("UnrealEditor executable not selected.")

    try:
        path = resolve_editor_path(Path(selected))
    except FileNotFoundError as exc:
        messagebox.showerror(dialog_title, str(exc), parent=root)
        root.destroy()
        raise

    ask_to_add_editor_to_path(root, messagebox, path)
    add_selected_editor_directory_to_current_path(path)

    root.destroy()
    return path


def resolve_editor_exe(editor_exe: str | None) -> Path:
    if editor_exe:
        return resolve_editor_path(Path(editor_exe))

    found = next(
        (
            found_editor
            for editor_name in editor_executable_names()
            if (found_editor := shutil.which(editor_name))
        ),
        None,
    )

    if found:
        return Path(found)

    return select_editor_exe_with_dialog()



def ensure_steam_appid_file(editor_exe: Path) -> None:
    steam_appid_path = editor_exe.parent / "steam_appid.txt"

    if steam_appid_path.exists():
        return

    steam_appid_path.write_text("480\n", encoding="ascii")
    print(f"Created Steam AppID file: {steam_appid_path}")


def find_uproject(script_dir: Path) -> Path:
    projects = list(script_dir.glob("*.uproject"))

    if not projects:
        raise FileNotFoundError(f"No .uproject file found in {script_dir}")

    if len(projects) > 1:
        raise RuntimeError(f"Multiple .uproject files found in {script_dir}")

    return projects[0]


def get_primary_display_size() -> tuple[int, int]:
    try:
        import tkinter as tk

        root = tk.Tk()
        root.withdraw()
        width = root.winfo_screenwidth()
        height = root.winfo_screenheight()
        root.destroy()

        if width > 0 and height > 0:
            return width, height
    except Exception:
        pass

    return 1280, 720


def get_windowed_game_size() -> tuple[int, int]:
    screen_width, screen_height = get_primary_display_size()
    available_width = max(screen_width - WINDOWED_GAME_SCREEN_MARGIN, 1)
    available_height = max(screen_height - WINDOWED_GAME_SCREEN_MARGIN, 1)
    target_width = int(screen_width * WINDOWED_GAME_WIDTH_FRACTION)
    target_height = int(screen_height * WINDOWED_GAME_HEIGHT_FRACTION)

    width = min(max(target_width, WINDOWED_GAME_MIN_WIDTH), available_width)
    height = min(max(target_height, WINDOWED_GAME_MIN_HEIGHT), available_height)
    return width, height


def extend_windowed_game_args(unreal_args: list[str]) -> None:
    window_width, window_height = get_windowed_game_size()
    unreal_args.extend([
        "-windowed",
        f"-ResX={window_width}",
        f"-ResY={window_height}",
    ])


def main() -> int:
    parser = argparse.ArgumentParser(
        description="SoulGame multiplayer test launcher."
    )

    parser.add_argument("--editor-exe", dest="editor_exe")
    parser.add_argument("--server", action="store_true")
    parser.add_argument("--client", action="store_true")
    parser.add_argument("--game", action="store_true")
    parser.add_argument("--no-steam", action="store_true")
    parser.add_argument("--wait-for-attach", action="store_true")

    parser.add_argument("--server-location", default="ND")
    parser.add_argument("--num-public-connections", type=int, default=100)
    parser.add_argument("--match-time", type=float, default=600)
    parser.add_argument("--pre-match-time", type=float, default=15)
    parser.add_argument("--post-match-time", type=float, default=30)
    parser.add_argument("--item-respawn-delay-min", type=float, default=60)
    parser.add_argument("--item-respawn-delay-max", type=float, default=120)
    parser.add_argument("--points-lost-after-death", type=int, default=2)
    parser.add_argument("--items-pickup-policy", default="AutoPickup")

    args = parser.parse_args()

    launch_modes = [args.server, args.client, args.game]

    if sum(1 for enabled in launch_modes if enabled) > 1:
        print("Specify only one of --server, --client, or --game.", file=sys.stderr)
        return 1

    if not any(launch_modes):
        print("Specify one of --server, --client, or --game.", file=sys.stderr)
        return 1

    script_dir = Path(__file__).resolve().parent.parent

    try:
        editor_exe = resolve_editor_exe(args.editor_exe)
        ensure_steam_appid_file(editor_exe)
        project_path = find_uproject(script_dir)
    except Exception as exc:
        print(exc, file=sys.stderr)
        return 1

    unreal_args = [
        str(project_path),
        "-log",
    ]

    if args.no_steam:
        unreal_args.append("-nosteam")

    if args.wait_for_attach:
        unreal_args.append("-waitforattach")

    if args.server:
        unreal_args.extend([
            "/Game/SoulGame/LobbyLevel",
            "-server",
            f"--serverLocation={args.server_location}",
            f"--numPublicConnections={args.num_public_connections}",
            f"--matchTime={args.match_time}",
            f"--preMatchTime={args.pre_match_time}",
            f"--postMatchTime={args.post_match_time}",
            f"--itemRespawnDelayMin={args.item_respawn_delay_min}",
            f"--itemRespawnDelayMax={args.item_respawn_delay_max}",
            f"--pointsLostAfterDeath={args.points_lost_after_death}",
            f"--itemsPickupPolicy={args.items_pickup_policy}",
        ])
    elif args.client:
        unreal_args.extend([
            "-game",
            "-clientonly",
        ])
        extend_windowed_game_args(unreal_args)
    elif args.game:
        unreal_args.extend([
            "-game",
        ])
        extend_windowed_game_args(unreal_args)

    return subprocess.call([str(editor_exe), *unreal_args])


if __name__ == "__main__":
    raise SystemExit(main())
