from ctypes import *
from pathlib import Path
import sys
p=Path(sys.argv[1]).resolve()
v=CDLL(str(p))
class Version(Structure): _fields_=[("major",c_uint32),("minor",c_uint32),("revision",c_uint32)]
class Entry(Structure): _fields_=[("version",Version),("init",CFUNCTYPE(c_bool,c_char_p)),("deinit",CFUNCTYPE(None)),("factory",CFUNCTYPE(c_void_p,c_char_p))]
class Descriptor(Structure): _fields_=[("version",Version)]+[(s,c_char_p) for s in ["id","name","vendor","url","manual_url","support_url","plugin_version","description"]]+[("features",c_void_p)]
class Factory(Structure): pass
FP=POINTER(Factory)
Factory._fields_=[("count",CFUNCTYPE(c_uint32,FP)),("desc",CFUNCTYPE(POINTER(Descriptor),FP,c_uint32)),("create",c_void_p)]
e=Entry.in_dll(v,"clap_entry")
assert e.init(str(p).encode()),"clap_entry.init failed"
try:
    f=cast(e.factory(b"clap.plugin-factory"),FP)
    assert f and f.contents.count(f)==1
    d=f.contents.desc(f,0).contents
    assert (d.id,d.vendor,d.plugin_version)==(b"com.phunkshunz.fras",b"Phunkshunz Audio",b"1.2.2"), (d.id,d.vendor,d.plugin_version)
    print("CLAP runtime descriptor validated",d.id,d.vendor,d.plugin_version)
finally:
    e.deinit()
