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
import lz4blk
from fm1_install import load_package
from build import LOADER_LOAD, LOADER_NAME, product_for


def unpack_loader(ota):
    """Read the JLFS headers and LZ4 blocks from the packaged ota.bin."""
    assert len(ota) >= 64, 'Truncated update loader headers'
    outer_crc, header_size, body_size = struct.unpack_from('<HII', ota, 2)
    assert header_size == 32 and body_size == len(ota) - 32
    assert binascii.crc_hqx(ota[32:], 0) == outer_crc
    image_crc, image_size, load_address = struct.unpack_from('<HII', ota, 34)
    assert load_address == LOADER_LOAD and ota[48:64].rstrip(b'\0') == LOADER_NAME
    image = bytearray()
    offset = 64
    while offset < len(ota):
        compressed_size, block_size = struct.unpack_from('<II', ota, offset)
        offset += 8
        assert 0 < compressed_size <= min(4096, len(ota) - offset)
        block = lz4blk.decompress(ota[offset:offset + compressed_size])
        assert len(block) == block_size and 0 < block_size <= 4096
        image.extend(block)
        offset += compressed_size
    assert len(image) == image_size and binascii.crc_hqx(image, 0) == image_crc
    return image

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
    loader=unpack_loader(files['ota.bin'])
    region=bytearray(files['flash.bin'][0x4000:])
    pack.sfc(region,0,len(region),0,pack.KEY)
    app=Path(app_path).read_bytes()
    assert app[:4]==bytes.fromhex('04818000')
    assert region[0x120:0x120+len(app)]==app
    for label, image in [('firmware app', app), ('update loader', loader)]:
        for jedec in (0x856014, 0xB36014):
            assert struct.pack('<I', jedec) in image, f'{label} missing JEDEC ID {jedec:#08x}'
    assert b'OSC2 STEREO' not in app
    assert b'FX / DRIVE' in app and b'FX / CRUSH' in app
    assert b'SEQUENCER' in app and b'FX / EQ + PAN' in app
    assert b'SCL / MODEL' in app and b'FILTER DRIVE' in app
    assert b'K3  LADDER ECO' in app and b'K3  LADDER 2X' in app
    for bank in (b'WT BODY',b'WT SNAP',b'WT METAL',b'WT LASER',b'WT RIM',b'WT TOM'):
        assert bank in app, f'Missing wavetable bank label: {bank!r}'
    assert b'OSC 1 / WT ENV' in app and b'OSC 2 / WT ENV' in app
    assert b'Relay Grid' in app and b'Tape Logic' in app and b'RANDOM' in app
    assert f'v{version}\0'.encode() in app, 'Missing the expected firmware version string'
    assert product.encode() in app
    assert 'Electro Six'.encode('utf-16-le') in app
    assert bytes.fromhex('0b2402010802100144ac00') in app, 'Missing 8-channel 44.1 kHz / 16-bit USB format'
    print('PASS: FWSC identity, CRCs, FM-1 flash size, decrypted app equality, both JEDEC IDs in app and loader')
    return product

if __name__=='__main__':
    verify(Path(sys.argv[1]),Path(sys.argv[2]))
