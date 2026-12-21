from pathlib import Path
import struct
import zlib
from xml.etree import ElementTree
root=Path(__file__).resolve().parents[2]
def verify_png(file):
    data=(root/file).read_bytes()
    assert data[:8]==b'\x89PNG\r\n\x1a\n'
    offset=8
    compressed=[]
    while offset<len(data):
        length=struct.unpack_from('>I',data,offset)[0]
        tag=data[offset+4:offset+8]
        payload=data[offset+8:offset+8+length]
        assert zlib.crc32(tag+payload)==struct.unpack_from('>I',data,offset+8+length)[0]
        if tag==b'IHDR':
            w,h,depth,color=struct.unpack_from('>IIBB',payload)
        if tag==b'IDAT':compressed.append(payload)
        offset+=length+12
    assert tag==b'IEND' and offset==len(data)
    assert len(zlib.decompress(b''.join(compressed)))==h*(1+w*({2:3,6:4}[color]))
    assert depth==8
    return w,h,color
for path in ('ios','Unreal/Build/IOS/Resources'):
    assert verify_png(path+'/Assets.xcassets/AppIcon.appiconset/AppIcon.png')==(1024,1024,2)
assert verify_png('Unreal/Content/Studio/Crowe.png')==(1600,1067,6)
for file in ('dist/index.html','dist/game.js','dist/privacy.html','WebPreview/dist/signal-basin.html','WebPreview/dist/playtest.html','WebPreview/dist/signal.js'):
    s=(root/file).read_text().lower()
    assert 'southwest mushrooms' not in s and 'southwest-mushrooms.png' not in s and '/@southwestmushrooms' not in s
for file in (root/'Brand').glob('*.svg'):
    assert ElementTree.parse(file).getroot().get('aria-label')=='Crowe Logic Studios'
print('Crowe Logic Studios web and iPhone brand verification passed')
