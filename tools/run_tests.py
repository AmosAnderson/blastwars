"""Run native game logic tests on the host with Python 3 and a C11 compiler."""
from pathlib import Path
import subprocess
import tempfile

TOOLS = Path(__file__).resolve().parent
ENGINE = TOOLS.parent / "plugins/terminal/engine"

# Use GBDK's button values and byte-aligned structs. Tests exercise game logic,
# not display hardware, real cartridge RAM, or the bank-switching ABI.
GB_H = """
#define BANKED
#define NONBANKED
#define OLDCALL
#define ENABLE_RAM_MBC5 ((void)0)
#define SWITCH_RAM_MBC5(bank) ((void)0)
#define DIV_REG 0
#define J_RIGHT 1
#define J_LEFT 2
#define J_UP 4
#define J_DOWN 8
#define J_A 16
#define J_B 32
#define J_SELECT 64
#define J_START 128
#define vsync() ((void)0)
#define joypad() 0
"""

with tempfile.TemporaryDirectory(prefix="blast-wars-tests-") as tmp:
    work = Path(tmp)
    (work / "gb").mkdir()
    (work / "gb/gb.h").write_text(GB_H)
    (work / "gb/cgb.h").touch()
    (work / "vm.h").write_text("typedef int SCRIPT_CTX;")
    for test in sorted(TOOLS.glob("test_*.c")):
        subprocess.run([
            "cc", "-std=c11", "-fpack-struct=1",
            "-I.", "-I", ENGINE / "include", "-I", ENGINE / "src/core",
            test, "-o", test.stem,
        ], cwd=work, check=True)
        subprocess.run([work / test.stem], cwd=work, check=True)
        print(f"{test.name} passed")
