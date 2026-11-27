"""Check onboard LED behavior with simulated Zephyr APIs for both halves."""

from pathlib import Path
import subprocess
import tempfile


def main():
    tests = Path(__file__).resolve().parent
    root = tests.parents[1]
    sources = [root / f"src/{name}" for name in
               ("status_led.c", "status_led.h", "behavior_status_led.c")]
    with tempfile.TemporaryDirectory(prefix="osk54-led-check-") as directory:
        scratch = Path(directory)
        # The harness supplies the simulated APIs; empty headers satisfy the
        # firmware includes without requiring a Zephyr SDK for this check.
        for line in "\n".join(source.read_text() for source in sources).splitlines():
            if line.startswith("#include <"):
                header = line.split("<", 1)[1].split(">", 1)[0]
                if header.startswith(("zephyr/", "zmk/", "drivers/")):
                    stub = scratch / header
                    stub.parent.mkdir(parents=True, exist_ok=True)
                    stub.write_text("")
        # Zephyr preprocesses the keymap before Kconfig provides CONFIG_ macros.
        # Empty key headers are sufficient to exercise that preprocessor path.
        keymap = root / "config/osk54.keymap"
        for line in keymap.read_text().splitlines():
            if line.startswith("#include <"):
                header = line.split("<", 1)[1].split(">", 1)[0]
                stub = scratch / header
                stub.parent.mkdir(parents=True, exist_ok=True)
                stub.write_text("")
        preprocessed = subprocess.run([
            "cc", "-E", "-P", "-x", "assembler-with-cpp", "-I", str(scratch),
            str(keymap),
        ], check=True, capture_output=True, text=True).stdout
        assert 'compatible = "osk54,behavior-status-led";' in preprocessed
        assert preprocessed.count("<&status_led>") == 2
        assert "bindings = <&magic_layer>, <&kp>;" in preprocessed
        assert "&magic_thumb 17 RET" in preprocessed
        print("keymap: status behavior survives preprocessing before Kconfig")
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
