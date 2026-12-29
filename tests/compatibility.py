"""Optional read-only build check. Requires Python and pefile, never starts the game."""
import json
import re
import struct
import sys
from pathlib import Path

import pefile

ROOT = Path(__file__).resolve().parents[1]
sources = (ROOT / "src/vice.hpp").read_text(encoding="utf-8")
layout = (ROOT / "src/lanes.hpp").read_text(encoding="utf-8")


def exports(path):
    pe = pefile.PE(str(path), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    assert pe.FILE_HEADER.Machine == 0x8664
    available = {exp.name.decode() for exp in pe.DIRECTORY_ENTRY_EXPORT.symbols if exp.name}
    needed = set(re.findall(r'bind\("(\w+)"', sources))
    assert needed and needed <= available, needed - available
    print(f"{path.name}: all {len(needed)} ViceHook exports present")


def image(path, native_db):
    pe = pefile.PE(str(path), fast_load=True)
    assert pe.FILE_HEADER.Machine == 0x8664
    assert pe.FILE_HEADER.TimeDateStamp == 1794606036
    assert pe.OPTIONAL_HEADER.SizeOfImage == 0x0B06D000
    entries = re.findall(r"constexpr Entry (\w+)\{(0x\w+),\{([^}]+)\}", layout)
    assert {name for name, _, _ in entries} == {"resolve", "mind", "audio", "hornPlaying", "checksSource"}
    sites = {name: int(addr, 16) for name, addr, _ in entries}
    for name, addr, values in entries:
        expected = bytes(int(x, 16) for x in values.split(","))
        assert pe.get_data(int(addr, 16), len(expected)) == expected, name
    ids = {k: int(h, 16) for k, h in re.findall(r"(\w+)=(0x[\dA-F]{16})", sources)}
    assert len(ids) == 24
    by_id = {int(v["id"], 16): v for v in native_db.values()}
    for key, num in ids.items():
        addr = int(by_id[num]["rva"], 16)
        assert struct.pack("<Q", num) in pe.get_data(addr, 176), key
    # The label in the native database is inferred. Verify the setter and
    # the AI state used for ownership checks in each actual game image.
    def destination(rva, opcode):
        instruction = pe.get_data(rva, 5)
        assert instruction[0] == opcode, hex(rva)
        return rva + 5 + struct.unpack_from("<i", instruction, 1)[0]

    def word(rva):
        return struct.unpack("<I", pe.get_data(rva, 4))[0]

    # Player horn start/stop and the audio status query must refer to the
    # same component. A button or enabled horn alone is not playback.
    for operand, call in ((0x382261C, 0x3822623), (0x38227DA, 0x38227E4), (0x382278D, 0x3822794)):
        assert word(operand) == 18
        assert destination(call, 0xE8) == 0x4EC35B0
    assert destination(0x4EC35C6, 0xE8) == sites["audio"]
    assert destination(0x4EC35D8, 0xE8) == 0x4EC35F0
    assert pe.get_data(0x4EC3611, 1) == b"\x18"
    assert destination(0x3822613, 0xE8) == destination(0x38227EE, 0xE8) == 0x3822800
    assert destination(0x382279E, 0xE8) == destination(0x4A9A7A2, 0xE9) == 0x158B360
    # Player and scripted horns share a routine but use different sources.
    assert destination(0x3822836, 0xE9) == destination(0x4AA592F, 0xE9) == 0x56C7140
    assert word(0x382282C) == word(0x56C723D) == 1 and word(0x4AA5924) == 2
    get_audio = destination(0x56C721D, 0xE8)
    component = destination(get_audio, 0xE9)
    assert component == 0x4DD3120 and destination(component + 4, 0xE8) == sites["audio"]
    assert pe.get_data(component + 17, 1) == b"\x28"
    assert destination(0x56C7225, 0xE8) == destination(sites["hornPlaying"] + 8, 0xE8) == 0xAC7E80
    assert destination(0x56C724F, 0xE8) == 0x15093C0
    assert word(0x1509499) == word(sites["checksSource"] + 2) == 0xA0
    assert word(sites["hornPlaying"] + 0x15) == 0x98
    assert destination(sites["hornPlaying"] + 0x1C, 0xE8) == 0x4DA31B0
    print(f"{path.name}: driver request, horn voice check and sound source matched")

    # Verify both stages of the highway check. The link finder supplies
    # two node positions and the property handler tests road class zero.
    segment = by_id[ids["segment"]]
    properties = by_id[ids["properties"]]
    assert segment["args"] == 10 and properties["args"] == 4
    assert destination(int(segment["rva"], 16) + 0x45, 0xE8) == 0x4485E80
    assert destination(int(properties["rva"], 16) + 0x36, 0xE8) == 0x4482EC0
    assert pe.get_data(0x4485FC9, 5) == bytes.fromhex("440fb6401b")
    assert pe.get_data(0x4485FEA, 8) == bytes.fromhex("c4c1781007c5f829")
    assert pe.get_data(0x4482EF8, 8) == bytes.fromhex("41c7471066661e41")
    assert pe.get_data(0x4482F84, 3) == bytes.fromhex("8a482b")
    assert pe.get_data(0x4482FAF, 7) == bytes.fromhex("84c97503800e40")
    print(f"{path.name}: closest road endpoints and node flag 0x40 matched")

    priority = int(by_id[ids["priority"]]["rva"], 16)
    wrapper = destination(priority + 0x35, 0xE8)
    assert destination(wrapper + 0x22, 0xE8) == 0x00D35050
    setter = destination(wrapper + 0x36, 0xE9)
    assert destination(setter + 0x11, 0xE8) == 0x04E24670
    assert pe.get_data(setter + 0x1B, 8) == bytes.fromhex("8b481089ca80e201")
    assert pe.get_data(setter + 0x33, 3) == bytes.fromhex("895010")
    assert destination(setter + 0x5C, 0xE9) == 0x019B8420
    assert destination(setter + 0x68, 0xE9) == 0x019B8F10
    print(f"{path.name}: traffic priority on/off handlers and AI state matched")
    print(f"{path.name}: 1.0.2.1, {len(entries)} layout checks and {len(ids)} native IDs matched")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run without -O so that compatibility assertions are enabled.")
    if len(sys.argv) < 4:
        raise SystemExit("usage: compatibility.py ViceHook.dll natives-1794606036.json game_image [...]")
    exports(Path(sys.argv[1]))
    db = json.loads(Path(sys.argv[2]).read_bytes())["natives"]
    for name in sys.argv[3:]:
        image(Path(name), db)
