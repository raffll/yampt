"""Generate three synthetic plugins that reproduce the CELL "absent sub-record" merge bug.

Load order: CellAbsent_A.esm (INTV, AMBI) -> CellAbsent_B.esp (WHGT, AMBI, NAM0) -> CellAbsent_C.esp (NAM0 only).
Each plugin holds only the interior CELL "Bthuand". Standalone, no Morrowind.esm master.

Run:  py scripts/build/make_cell_absent_fixture.py [output_folder]
Default output: C:\\OMEN\\Morrowind\\tests\\cell_absent_subrecords
"""
import os
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_merge_fixtures import sub, record, zstr, u32, stamp_order, write_plugin

defaultFolder = r"C:\OMEN\Morrowind\tests\cell_absent_subrecords"
cellName = "Bthuand"
interiorFlag = 0x1
hasWaterFlag = 0x2


def header(description, masters, isMaster, recordCount):
    hedr = struct.pack("<fI", 1.3, 1 if isMaster else 0)
    hedr += b"yampt test".ljust(32, b"\x00")
    hedr += description.encode("ascii").ljust(256, b"\x00")
    hedr += u32(recordCount)
    body = sub("HEDR", hedr)
    for master, size in masters:
        body += sub("MAST", zstr(master)) + sub("DATA", struct.pack("<Q", size))
    return record("TES3", body)


def cellData(flags):
    return sub("DATA", struct.pack("<iii", flags, 0, 0))


def ambi(ambient, sunlight, fog, density):
    return sub("AMBI", bytes(ambient) + b"\x00" + bytes(sunlight) + b"\x00" + bytes(fog) + b"\x00" + struct.pack("<f", density))


def cell(subRecords):
    return record("CELL", sub("NAME", zstr(cellName)) + subRecords)


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else defaultFolder
    cellA = cell(cellData(interiorFlag | hasWaterFlag) + sub("INTV", struct.pack("<i", 100))
                 + ambi((200, 40, 40), (40, 200, 40), (40, 40, 200), 0.25))
    cellB = cell(cellData(interiorFlag | hasWaterFlag) + sub("WHGT", struct.pack("<f", 250.5))
                 + ambi((10, 20, 230), (230, 220, 10), (120, 0, 120), 0.75) + sub("NAM0", u32(0)))
    cellC = cell(cellData(interiorFlag | hasWaterFlag) + sub("NAM0", u32(0)))
    sizeA = 0
    paths = []
    paths.append(write_plugin(folder, "CellAbsent_A.esm", [header("CELL absent A", [], True, 1), cellA]))
    sizeA = os.path.getsize(paths[0])
    paths.append(write_plugin(folder, "CellAbsent_B.esp", [header("CELL absent B", [("CellAbsent_A.esm", sizeA)], False, 1), cellB]))
    sizeB = os.path.getsize(paths[1])
    paths.append(write_plugin(folder, "CellAbsent_C.esp", [header("CELL absent C", [("CellAbsent_A.esm", sizeA), ("CellAbsent_B.esp", sizeB)], False, 1), cellC]))
    stamp_order(paths)
    for path in paths:
        print(path)


if __name__ == "__main__":
    main()
