r"""Checks the Windows program files (.exe, .dll) of a folder for a damaged import table before they are packed.

0.8.0 shipped a converter whose program file was built damaged: Windows loaded it and it crashed at once (exit code
-1073741819). package_release.py refuses to pack a folder with such a file. A file counts as damaged when its import
table can't be read the way Windows reads it: entries that point outside the file, DLL or function names that aren't
plain text, or an import address table on disk that differs from the import list (unbound files only).

    python tools/pe_iat_check.py <folder or file> [...]     (prints every damaged file; exit code 1 if any)

Only the standard library; reads files, changes nothing.
"""
import os
import struct
import sys

PROGRAM_EXT = ('.exe', '.dll')


def programs(folders):
    """Every .exe and .dll under the given folders (or the given files themselves), sorted."""
    found = []
    for top in folders:
        if os.path.isfile(top):
            found.append(top)
            continue
        for dirpath, _, files in os.walk(top):
            found.extend(os.path.join(dirpath, n) for n in files if n.lower().endswith(PROGRAM_EXT))
    return sorted(found)


class _Image:
    def __init__(self, data):
        self.data = data
        if data[:2] != b'MZ' or len(data) < 0x40:
            raise ValueError('not a Windows program (no MZ header)')
        pe = struct.unpack_from('<I', data, 0x3C)[0]
        if data[pe:pe + 4] != b'PE\0\0':
            raise ValueError('no PE header')
        sections, opt_size = struct.unpack_from('<H12xH', data, pe + 6)
        opt = pe + 24
        magic = struct.unpack_from('<H', data, opt)[0]
        if magic == 0x20B:
            self.pe64, dirs = True, opt + 112
        elif magic == 0x10B:
            self.pe64, dirs = False, opt + 96
        else:
            raise ValueError('unknown optional header (magic 0x%X)' % magic)
        count = struct.unpack_from('<I', data, dirs - 4)[0]
        self.imports = struct.unpack_from('<II', data, dirs + 8) if count > 1 else (0, 0)
        self.sections = []
        at = opt + opt_size
        for i in range(sections):
            vsize, va, raw_size, raw_at = struct.unpack_from('<IIII', data, at + 40 * i + 8)
            if raw_size and raw_at + raw_size > len(data):
                raise ValueError('section %d lies past the end of the file' % i)
            self.sections.append((va, max(vsize, raw_size), raw_at, raw_size))

    def offset(self, rva, size=1):
        for va, vsize, raw_at, raw_size in self.sections:
            if va <= rva and rva + size <= va + min(vsize, raw_size):
                return raw_at + rva - va
        return None

    def text(self, rva, limit=512):
        at = self.offset(rva)
        if at is None:
            return None
        end = self.data.find(b'\0', at, at + limit)
        if end < 0:
            return None
        s = self.data[at:end]
        return s.decode('ascii') if s and all(0x20 < b < 0x7F for b in s) else None


def check(path):
    """(damaged, why): damaged is True when the import table can't be read as Windows reads it."""
    try:
        with open(path, 'rb') as f:
            img = _Image(f.read())
    except (OSError, ValueError, struct.error) as e:
        return True, str(e)
    rva, size = img.imports
    if rva == 0 or size == 0:
        return False, 'no imports'
    word, ordinal_bit = (8, 1 << 63) if img.pe64 else (4, 1 << 31)
    fmt = '<Q' if img.pe64 else '<I'
    at = img.offset(rva, 20)
    if at is None:
        return True, 'the import table lies outside the file'
    dlls = 0
    while True:
        if img.offset(rva + 20 * dlls, 20) is None:
            return True, 'the import table runs past its section'
        lookup, stamp, _, name, iat = struct.unpack_from('<IIIII', img.data, at + 20 * dlls)
        if lookup == 0 and name == 0 and iat == 0:
            break
        dll = img.text(name)
        if dll is None:
            return True, 'import %d: the DLL name is not readable' % dlls
        table = lookup or iat
        for k in range(1 << 16):
            entry_at = img.offset(table + k * word, word)
            iat_at = img.offset(iat + k * word, word)
            if entry_at is None or iat_at is None:
                return True, '%s: its import list runs outside the file' % dll
            entry = struct.unpack_from(fmt, img.data, entry_at)[0]
            if entry == 0:
                if lookup and stamp == 0 and struct.unpack_from(fmt, img.data, iat_at)[0] != 0:
                    return True, '%s: the import address table is longer than its list' % dll
                break
            if not entry & ordinal_bit and img.text((entry & 0x7FFFFFFF) + 2) is None:
                return True, '%s: function %d has no readable name' % (dll, k)
            if lookup and stamp == 0 and struct.unpack_from(fmt, img.data, iat_at)[0] != entry:
                return True, '%s: function %d: the import address table differs from the import list' % (dll, k)
        else:
            return True, '%s: the import list has no end' % dll
        dlls += 1
    return False, '%d DLLs' % dlls


def main(argv):
    if not argv:
        print(__doc__.strip())
        return 2
    damaged = 0
    for p in programs(argv):
        bad, why = check(p)
        if bad:
            damaged += 1
            print('DAMAGED %s: %s' % (p, why))
    print('%d program file(s) damaged' % damaged)
    return 1 if damaged else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
