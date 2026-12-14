# Summarise a PE: header fields, sections, imports, exports, resources (+ dump RCDATA to a dir)
import sys, os, hashlib, pefile
path = sys.argv[1]; dumpdir = sys.argv[2] if len(sys.argv) > 2 else None
data = open(path, 'rb').read()
pe = pefile.PE(data=data)
print("file", path, "size", len(data), "sha256", hashlib.sha256(data).hexdigest())
oh = pe.OPTIONAL_HEADER
print("linker %d.%d  subsystem %d.%d  dllchar 0x%x  entry 0x%x  imagesize 0x%x" % (oh.MajorLinkerVersion, oh.MinorLinkerVersion,
      oh.MajorSubsystemVersion, oh.MinorSubsystemVersion, oh.DllCharacteristics, oh.AddressOfEntryPoint, oh.SizeOfImage))
for s in pe.sections:
    print("  section %-8s vsize 0x%06x rawsize 0x%06x" % (s.Name.rstrip(b'\0').decode(), s.Misc_VirtualSize, s.SizeOfRawData))
if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
    print("exports:", [ (e.name.decode() if e.name else None, e.ordinal) for e in pe.DIRECTORY_ENTRY_EXPORT.symbols ])
for imp in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
    names = sorted((i.name.decode() if i.name else '#%d' % i.ordinal) for i in imp.imports)
    print("import %s (%d): %s" % (imp.dll.decode(), len(names), ' '.join(names)))
for d in getattr(pe, 'DIRECTORY_ENTRY_DEBUG', []):
    print("debug entry type", d.struct.Type)
if hasattr(pe, 'DIRECTORY_ENTRY_RESOURCE'):
    for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        tname = pefile.RESOURCE_TYPE.get(t.id, str(t.name))
        for n in t.directory.entries:
            for l in n.directory.entries:
                rva, size = l.data.struct.OffsetToData, l.data.struct.Size
                blob = pe.get_data(rva, size)
                print("  rsrc %s id %s lang %d size %d sha256 %s" % (tname, n.id if n.id is not None else n.name, l.id, size, hashlib.sha256(blob).hexdigest()[:16]))
                if dumpdir and tname == 'RT_RCDATA':
                    os.makedirs(dumpdir, exist_ok=True)
                    open(os.path.join(dumpdir, '%d.bin' % n.id), 'wb').write(blob)
