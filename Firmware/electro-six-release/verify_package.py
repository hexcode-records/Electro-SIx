"""Offline package checks only. Never opens a device or writes flash."""
import binascii
from pathlib import Path
import re
import struct
import sys

here=Path(__file__).resolve().parent
base=here.parent/'elixir-six-release-upstream'
sys.path.insert(0,str(base/'tools'))
import fm1pkg_make as pack
from fm1_install import load_package
from build import product_for

def verify(path, app_path, version=None):
    version=version or (here/'VERSION').read_text().strip()
    product,logical=load_package(str(path),False)
    assert re.fullmatch(r'FM-1_[0-9]{8}',product),product
    assert product==product_for(version),product
    header=bytearray(logical[:64]);pack.enc(header,0,64)
    crc=lambda data: binascii.crc_hqx(data,0)
    assert crc(header[2:])==struct.unpack_from('<H',header)[0]
    total,count=struct.unpack_from('<IH',header,4)
    assert total==len(logical) and count==2
    assert header[16:22]==b'AC791N'
    listing=logical[64:64+80*count]
    assert crc(listing)==struct.unpack_from('<H',header,2)[0]
    files={}
    for i in range(count):
        entry=bytearray(listing[80*i:80*(i+1)]);pack.enc(entry,0,80)
        typ,index,want,reserved,offset,length,padded=struct.unpack_from('<HHHHIII',entry)
        name=entry[64:].split(b'\0')[0].decode()
        data=logical[offset:offset+length]
        assert len(data)==length and crc(data)==want,name
        files[name]=data
    assert len(files['flash.bin'])==0x93000
    assert b'FELUCCA-LOADER-1' in files['ota.bin']
    region=bytearray(files['flash.bin'][0x4000:])
    pack.sfc(region,0,len(region),0,pack.KEY)
    app=Path(app_path).read_bytes()
    assert app[:4]==bytes.fromhex('04818000')
    assert region[0x120:0x120+len(app)]==app
    assert b'OSC2 STEREO' not in app
    assert b'FX / DRIVE' in app and b'FX / CRUSH' in app
    assert b'SEQUENCER' in app and b'FX / EQ + PAN' in app
    assert b'SCL / MODEL' in app and b'FILTER DRIVE' in app
    assert f'v{version}\0'.encode() in app, 'Missing the expected firmware version string'
    assert product.encode() in app
    assert 'Electro Six'.encode('utf-16-le') in app
    assert bytes.fromhex('0b2402010802100144ac00') in app, 'Missing 8-channel 44.1 kHz / 16-bit USB format'
    print('PASS: FWSC identity, header/list/payload CRCs, FM-1 flash size, loader marker, decrypted app equality')
    return product

if __name__=='__main__':
    verify(Path(sys.argv[1]),Path(sys.argv[2]))
