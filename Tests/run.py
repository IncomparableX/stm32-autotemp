"""Build and run all host-side tests without a connected STM32."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TESTS = {
    "control": ["App/control.c"],
    "oled": ["App/oled_ui.c", "App/control.c"],
    "dht11": [],  # Includes the driver with simulated GPIO and timing.
}


def main():
    gcc = shutil.which("gcc")
    if not gcc:
        sys.exit("Native gcc not found. Add your host GCC to PATH and try again.")
    flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-IApp"]
    with tempfile.TemporaryDirectory(prefix="autotemp-") as directory:
        for name, sources in TESTS.items():
            print(f"Testing {name}...", flush=True)
            exe = Path(directory) / ("test_" + name + (".exe" if os.name == "nt" else ""))
            command = [gcc, *flags, f"Tests/test_{name}.c", *sources, "-o", str(exe)]
            subprocess.run(command, cwd=ROOT, check=True)
            subprocess.run([str(exe)], cwd=ROOT, check=True)
    print("All 3 host tests passed.")


if __name__ == "__main__":
    main()
