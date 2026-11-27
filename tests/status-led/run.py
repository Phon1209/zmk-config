"""Check onboard LED behavior with simulated Zephyr APIs for both halves."""

from pathlib import Path
import subprocess
import tempfile


def main():
    tests = Path(__file__).resolve().parent
    source = tests.parents[1] / "src/status_led.c"
    with tempfile.TemporaryDirectory(prefix="osk54-led-check-") as directory:
        scratch = Path(directory)
        # The harness supplies the simulated APIs; empty headers satisfy the
        # firmware includes without requiring a Zephyr SDK for this check.
        for line in source.read_text().splitlines():
            if line.startswith("#include <"):
                header = line.split("<", 1)[1].split(">", 1)[0]
                if header.startswith(("zephyr/", "zmk/", "drivers/")):
                    stub = scratch / header
                    stub.parent.mkdir(parents=True, exist_ok=True)
                    stub.write_text("")
        for half, central in [("left", 1), ("right", 0)]:
            binary = scratch / half
            subprocess.run([
                "cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                "-I", str(scratch),
                f"-DCONFIG_ZMK_SPLIT_ROLE_CENTRAL={central}",
                str(tests / "test.c"), "-o", str(binary),
            ], check=True)
            subprocess.run([str(binary)], check=True)
            print(f"{half}: LED checks passed")


if __name__ == "__main__":
    main()
