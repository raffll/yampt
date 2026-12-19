"""Minimal TES3 plugin reader for the QA case runner: records with their raw sub-records.
Library, imported by run_qa_work_editor_cases.py.
"""
import struct

record_header_size = 16
sub_header_size = 8


def text_of(raw):
    return raw.split(b"\0", 1)[0].decode("cp1252", errors="replace")


def read_plugin(path):
    """Return a list of {"type", "flags", "subs": [(type, bytes)]} in file order."""
    with open(path, "rb") as handle:
        content = handle.read()
    records = []
    position = 0
    while position + record_header_size <= len(content):
        record_type = content[position:position + 4].decode("ascii", errors="replace")
        size, _, flags = struct.unpack_from("<III", content, position + 4)
        body = content[position + record_header_size:position + record_header_size + size]
        subs = []
        offset = 0
        while offset + sub_header_size <= len(body):
            sub_type = body[offset:offset + 4].decode("ascii", errors="replace")
            sub_size = struct.unpack_from("<I", body, offset + 4)[0]
            subs.append((sub_type, body[offset + sub_header_size:offset + sub_header_size + sub_size]))
            offset += sub_header_size + sub_size
        records.append({"type": record_type, "flags": flags, "subs": subs})
        position += record_header_size + size
    return records


def sub_values(record, sub_type):
    return [data for kind, data in record["subs"] if kind == sub_type]


def first_sub(record, sub_type):
    values = sub_values(record, sub_type)
    return values[0] if values else None


def masters_of(records):
    return [text_of(data) for data in sub_values(records[0], "MAST")]


def record_name(record):
    raw = first_sub(record, "NAME")
    return text_of(raw) if raw is not None else ""


def cell_grid(record):
    """(flags, x, y) of a CELL, from its DATA sub-record."""
    return struct.unpack_from("<Iii", first_sub(record, "DATA"))


def find_records(records, record_type):
    return [record for record in records if record["type"] == record_type]


def find_cell(records, name=None, grid=None):
    for record in find_records(records, "CELL"):
        flags, grid_x, grid_y = cell_grid(record)
        exterior = not flags & 1
        if grid is not None and exterior and (grid_x, grid_y) == grid:
            return record
        if name is not None and not exterior and record_name(record) == name:
            return record
    return None


def cell_references(record):
    """List of {"frmr", "object", "owner"} for each placed object of a CELL, in order."""
    references = []
    for kind, data in record["subs"]:
        if kind == "FRMR":
            references.append({"frmr": struct.unpack("<I", data)[0], "object": None, "owner": None})
        elif kind == "NAME" and references and references[-1]["object"] is None and len(references) > 0:
            references[-1]["object"] = text_of(data)
        elif kind == "ANAM" and references:
            references[-1]["owner"] = text_of(data)
    return references


def fog_density(cell):
    ambient = first_sub(cell, "AMBI")
    return None if ambient is None else round(struct.unpack_from("<f", ambient, 12)[0], 4)


def body_parts(record):
    """List of (slot, male, female) for ARMO/CLOT body parts in file order."""
    parts = []
    for kind, data in record["subs"]:
        if kind == "INDX":
            parts.append([data[0], None, None])
        elif kind == "BNAM" and parts:
            parts[-1][1] = text_of(data)
        elif kind == "CNAM" and parts:
            parts[-1][2] = text_of(data)
    return [tuple(part) for part in parts]
