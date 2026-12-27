"""
E2E tests for handing Log Files over from a secondary to the primary instance.

Each test starts its own primary instance with its own settings, Session and
single-instance lock (see isolated_instance.py), so a LogSquirl the user runs
is not involved.
"""

import contextlib
import platform
import re
import signal
import subprocess
import sys
import time
from pathlib import Path

import pytest

from isolated_instance import IsolatedLogSquirl, supported

pytestmark = [
    pytest.mark.slow,
    pytest.mark.skipif(not supported(), reason="isolated instances need macOS, Linux or Windows"),
]


@pytest.fixture
def instances(logsquirl_binary):
    with IsolatedLogSquirl(logsquirl_binary) as env:
        env.start_primary()
        yield env


@pytest.fixture
def log_file(instances):
    path = instances.root / "handed_over.log"
    path.write_text("first line\nsecond line\n")
    return path


def test_secondary_instance_hands_log_file_to_primary(instances, log_file):
    secondary = instances.launch_secondary(str(log_file))

    assert secondary.wait(timeout=15) == 0
    instances.wait_for_primary_line(instances.opened_line(log_file), timeout=15)


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="Windows has no SIGSTOP/SIGCONT to pause a process",
)
def test_handover_while_primary_instance_is_busy(instances, log_file):
    # A stopped process is as busy as a primary can get: its event loop runs
    # no code at all while the secondary sends.
    instances.primary.send_signal(signal.SIGSTOP)
    try:
        secondary = instances.launch_secondary(str(log_file))
        assert secondary.wait(timeout=15) == 0
    finally:
        instances.primary.send_signal(signal.SIGCONT)

    instances.wait_for_primary_line(instances.opened_line(log_file), timeout=15)


@pytest.mark.skipif(not Path("/dev/fd").is_dir(), reason="no /dev/fd")
def test_process_substitution_is_refused_by_the_secondary_instance(instances):
    # /dev/fd/N is a pipe of the secondary instance: the primary would find
    # nothing there and open an empty Log File (#1086).
    # Standard input is a pipe here, so /dev/fd/0 names one.
    result = subprocess.run(
        [str(instances.binary), "/dev/fd/0"],
        input="test line\n",
        capture_output=True,
        env=instances.env,
        text=True,
        timeout=15,
    )
    assert result.returncode != 0
    assert "/dev/fd/0 is not a regular file" in result.stderr


def test_secondary_instance_does_not_start_like_a_primary(instances, log_file):
    secondary = instances.launch_secondary("-d", "2", str(log_file))
    output, _ = secondary.communicate(timeout=15)

    assert secondary.returncode == 0
    assert "Handing over 1 file(s) to the primary instance" in output
    # Logged by a primary once the crash handler runs and translations are in.
    assert "LogSquirl instance" not in output
    assert "Configuration::retrieveFromStorage" not in output


def test_secondary_instance_knows_the_process_id_of_the_primary(instances, log_file):
    # On Windows it passes the right to come to the front to that process.
    secondary = instances.launch_secondary("-d", "2", str(log_file))
    output, _ = secondary.communicate(timeout=15)

    assert secondary.returncode == 0
    assert re.search(rf"Found another logsquirl, pid {instances.primary.pid}\b", output), output


# Stands in for the Explorer: a process whose window is in the foreground and
# that starts LogSquirl with a Log File. Windows gives a process the right to
# come to the front only when it was started by the one in the foreground, so
# the test cannot start the secondary instance itself. The Alt key pressed here
# is what lets this window, started by a process in the background, come to the
# front, and as the last input it is what the foreground lock counts from.
_OPENER = """
import ctypes, os, subprocess, sys, time, tkinter

user32 = ctypes.WinDLL("user32")
user32.GetForegroundWindow.restype = ctypes.c_void_p
user32.GetWindowThreadProcessId.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_ulong)]
user32.SetForegroundWindow.argtypes = [ctypes.c_void_p]
user32.GetAncestor.argtypes = [ctypes.c_void_p, ctypes.c_uint]
user32.GetAncestor.restype = ctypes.c_void_p

def is_foreground():
    pid = ctypes.c_ulong()
    user32.GetWindowThreadProcessId(user32.GetForegroundWindow(), ctypes.byref(pid))
    return pid.value == os.getpid()

window = tkinter.Tk()
window.update()
VK_MENU, KEYUP, GA_ROOT = 0x12, 2, 2
deadline = time.monotonic() + 15
while not is_foreground():
    if time.monotonic() > deadline:
        sys.exit("the opener's window did not come to the front")
    user32.keybd_event(VK_MENU, 0, 0, 0)
    user32.SetForegroundWindow(user32.GetAncestor(window.winfo_id(), GA_ROOT))
    user32.keybd_event(VK_MENU, 0, KEYUP, 0)
    window.update()
    time.sleep(0.05)

lock_timeout = ctypes.c_uint()
SPI_GETFOREGROUNDLOCKTIMEOUT = 0x2000
user32.SystemParametersInfoW(SPI_GETFOREGROUNDLOCKTIMEOUT, 0, ctypes.byref(lock_timeout), 0)
if lock_timeout.value == 0:
    sys.exit("any process may come to the front here: the test would show nothing")

print("foreground", flush=True)
subprocess.Popen(sys.argv[1:])
window.mainloop()
"""


def _foreground_process_id() -> int:
    import ctypes

    user32 = ctypes.WinDLL("user32")
    user32.GetForegroundWindow.restype = ctypes.c_void_p
    user32.GetWindowThreadProcessId.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_ulong)]
    pid = ctypes.c_ulong()
    user32.GetWindowThreadProcessId(user32.GetForegroundWindow(), ctypes.byref(pid))
    return pid.value


@pytest.mark.skipif(
    platform.system() != "Windows",
    reason="only Windows keeps a process in the background from coming to the front",
)
def test_window_of_the_primary_comes_to_the_front_on_a_hand_over(logsquirl_binary):
    with IsolatedLogSquirl(logsquirl_binary) as env:
        # Real windows: offscreen ones are not known to Windows.
        env.env["QT_QPA_PLATFORM"] = "windows"
        log_file = env.root / "handed_over.log"
        log_file.write_text("first line\nsecond line\n")
        env.start_primary()

        opener = subprocess.Popen(
            [sys.executable, "-c", _OPENER, str(env.binary), str(log_file)],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            env=env.env,
            text=True,
        )
        try:
            line = opener.stdout.readline()
            assert line.strip() == "foreground", line + opener.stdout.read()

            env.wait_for_primary_line(env.opened_line(log_file), timeout=15)
            deadline = time.monotonic() + 15
            while _foreground_process_id() != env.primary.pid:
                assert time.monotonic() < deadline, "the primary's window stayed in the background"
                time.sleep(0.05)
        finally:
            opener.kill()
            opener.wait(timeout=10)


# -- standard input handed over (#623) ---------------------------------------

_SPOOL_OPENED = re.compile(r'Success loading file "(.*stream\.log)"')


def _wait_for_spool_opened(instances, known: set[str], timeout: float = 15) -> str:
    """The spool file of standard input the primary opens next, as a path."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        for line in list(instances.log_lines):
            match = _SPOOL_OPENED.search(line)
            if match and match.group(1) not in known:
                return match.group(1)
        time.sleep(0.05)
    raise TimeoutError("primary instance did not open a spool file of standard input")


def _wait_for_content(path: Path, content: str, timeout: float = 15) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if path.exists() and path.read_text() == content:
            return
        time.sleep(0.05)
    raise TimeoutError(f"{path} never held {content!r}")


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="standard input redirected into the Windows GUI executable is not verified",
)
def test_piped_standard_input_opens_in_the_running_instance_as_it_arrives(instances):
    secondary = instances.launch_secondary("-", stdin=subprocess.PIPE)
    try:
        secondary.stdin.write("1\n")
        secondary.stdin.flush()

        spool = Path(_wait_for_spool_opened(instances, set()))
        _wait_for_content(spool, "1\n")
        # The primary took the spool file over, and the secondary is still
        # reading for it.
        assert (spool.parent / "adopted").exists()
        assert secondary.poll() is None

        secondary.stdin.write("2\n3\n4\n5\n")
        secondary.stdin.close()
        assert secondary.wait(timeout=15) == 0
        # The primary owns the file: it stays with its tab.
        assert spool.read_text() == "1\n2\n3\n4\n5\n"
    finally:
        if secondary.poll() is None:
            secondary.kill()


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="standard input redirected into the Windows GUI executable is not verified",
)
def test_piped_standard_input_twice_opens_two_tabs_beside_a_log_file(instances, log_file):
    spools = set()
    for content in ("first\n", "second\n"):
        secondary = instances.launch_secondary(str(log_file), "-", stdin=subprocess.PIPE)
        secondary.communicate(input=content, timeout=15)
        assert secondary.returncode == 0
        spool = _wait_for_spool_opened(instances, spools)
        _wait_for_content(Path(spool), content)
        spools.add(spool)

    assert len(spools) == 2
    instances.wait_for_primary_line(instances.opened_line(log_file), timeout=15)


# -- handed over while the splash screen shows (#1063) -----------------------

_WINDOW_CREATED = re.compile(r"Window .* created")


@contextlib.contextmanager
def _primary_stopped_before_its_splash_screen(env):
    """Starts a primary that shows the splash screen and keeps it stopped.

    "LogSquirl instance" is logged once the primary listens for secondary
    instances and before it shows the splash screen. What is handed over while
    it is stopped waits on its socket, and the splash screen reads it when it
    processes events, before the first window exists.
    """
    env.change_settings({"view.showSplashScreen": "true"})
    env.start_primary(ready="LogSquirl instance")
    env.primary.send_signal(signal.SIGSTOP)
    try:
        yield
    finally:
        env.primary.send_signal(signal.SIGCONT)


def _windows_created(env) -> list[str]:
    # The start is over once this is logged: every window it makes is there.
    env.wait_for_primary_line("startBackgroundTasks", timeout=60)
    return [line for line in env.log_lines if _WINDOW_CREATED.search(line)]


def _wait_for_opened(env, log_file: Path) -> None:
    if not any(env.opened_line(log_file) in line for line in env.log_lines):
        env.wait_for_primary_line(env.opened_line(log_file), timeout=15)


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="Windows has no SIGSTOP/SIGCONT to pause a process",
)
@pytest.mark.parametrize("load_last_session", ["false", "true"])
def test_log_file_handed_over_behind_the_splash_screen_opens_no_second_window(
    logsquirl_binary, load_last_session
):
    # A double-click on macOS reaches the primary the same way, as a
    # QFileOpenEvent the splash screen processes.
    with IsolatedLogSquirl(logsquirl_binary) as env:
        env.change_settings({"session.loadLast": load_last_session})
        log_file = env.root / "handed_over.log"
        log_file.write_text("first line\nsecond line\n")

        with _primary_stopped_before_its_splash_screen(env):
            secondary = env.launch_secondary(str(log_file))
            assert secondary.wait(timeout=15) == 0

        windows = _windows_created(env)
        _wait_for_opened(env, log_file)
        assert len(windows) == 1, windows


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="Windows has no SIGSTOP/SIGCONT, and standard input redirected into the "
    "Windows GUI executable is not verified",
)
def test_standard_input_handed_over_behind_the_splash_screen_opens_no_second_window(
    logsquirl_binary,
):
    with IsolatedLogSquirl(logsquirl_binary) as env:
        log_file = env.root / "handed_over.log"
        log_file.write_text("first line\nsecond line\n")
        spool_folder = env.root / "t"

        with _primary_stopped_before_its_splash_screen(env):
            secondary = env.launch_secondary(str(log_file), "-", stdin=subprocess.PIPE)
            # The secondary makes its spool file and then hands it over; it
            # waits seconds for the primary to take it over.
            deadline = time.monotonic() + 15
            while not list(spool_folder.rglob("*stream.log")):
                assert time.monotonic() < deadline, "the secondary made no spool file"
                time.sleep(0.05)
            time.sleep(0.5)

        try:
            output, _ = secondary.communicate(input="from standard input\n", timeout=15)
            assert secondary.returncode == 0, output
        finally:
            if secondary.poll() is None:
                secondary.kill()

        windows = _windows_created(env)
        _wait_for_spool_opened(env, set())
        _wait_for_opened(env, log_file)
        assert len(windows) == 1, windows
