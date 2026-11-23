import ctypes, os
LIB = r"C:\Claude\MediaAccess\lib"
bass = ctypes.WinDLL(os.path.join(LIB, "bass.dll"))


class DI(ctypes.Structure):
    _fields_ = [("name", ctypes.c_char_p), ("driver", ctypes.c_char_p), ("flags", ctypes.c_uint)]


i = 0
while True:
    d = DI()
    if not bass.BASS_GetDeviceInfo(i, ctypes.byref(d)):
        break
    print(i, d.name.decode("mbcs", "replace") if d.name else None, hex(d.flags))
    i += 1
