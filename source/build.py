"""Reproducible, uncompressed SPG 1.0 and optional TS-BIOS boot image."""
import os, sys, struct, hashlib, subprocess, shutil
from pathlib import Path
src=Path(__file__).resolve().parent
out=Path(sys.argv[1]).resolve()
out.mkdir(parents=True,exist_ok=False)
for f in src.iterdir():
    if f.suffix in ('.asm','.inc','.bin'):
        shutil.copyfile(f,out/f.name)
# Find occupies one line in the 19 pixels between the panels and the hints.
# Store the two tile halves at build time. Do not shift the screen or edit
# the font while typing. The filename strip temporarily borrows only
# tiles 194..255 when search is closed. Original slots 12..31 are empty.
def atlas(path):
    original=(out/path).read_bytes()
    assert len(original)==194*8 and not any(original[12*8:33*8])
    font=bytearray(original.ljust(256*8,b'\0'))
    # Preserve the existing Find and No match artwork. Never squeeze the
    # language labels. Compose their native glyphs across cell boundaries.
    assert not any(original[127*8:128*8])
    caps={'F':'1f181e181818','N':'c8e8f8d8c8c8'}
    def glyph(c):
        return original[c*8:c*8+8]
    # Share only bit-identical Cyrillic letters in the normal display font.
    # Neither FAT names nor search bytes are recoded. Never allocate a glyph
    # used as a target. Refuse to build if a future font no longer fits.
    latin={glyph(c):c for c in range(33,127)}
    aliases=bytearray(range(128,192))
    def slots():
        yield from range(194,256)
        yield from range(12,32)
        yield 127
        for c in range(128,192):
            if glyph(c) in latin:
                aliases[c-128]=latin[glyph(c)]
                yield c
    free=slots()
    tiles={bytes(8):32}
    def tile(bitmap):
        if bitmap not in tiles:
            slot=next(free,None)
            if slot is None:
                raise ValueError('Find tiles exceed free slots in the TS text font')
            font[8*slot:8*slot+8]=bitmap
            tiles[bitmap]=slot
        return tiles[bitmap]
    find=(out/'find.inc').read_text(encoding='utf-8')
    codes=set(b'UP.abcdefghijklmnopqrstuvwxyz0123456789 _')
    codes.update(map(int,find.split('rurows: db ')[1].splitlines()[0].split(',')))
    for name in ['find_text','no_match']:
        codes.update(find.split(name+': db "')[1].split('"')[0].encode('ascii'))
    pairs=bytearray(b'  '*160)
    def put(c,bitmap):
        assert 32<=c<192
        i=2*(c-32)
        pairs[i]=tile(bytes(1)+bitmap[:7])
        pairs[i+1]=tile(bitmap[7:]+bytes(7))
    for c in sorted(codes):
        put(c,bytes.fromhex('00'+caps[chr(c)]+'00') if chr(c) in caps else glyph(c))
    
    def shifted(label,left):
        # Prepend an empty cell, then shift the whole raster (including
        # overhanging pixels). Dash and language retain their own colour.
        rows=zip(*(glyph(c) for c in label))
        bits=[(int.from_bytes(bytes(row),'big')<<left).to_bytes(len(label)+1,'big') for row in rows]
        return [bytearray(col) for col in zip(*bits)]
    def label(name,columns):
        ids=list(map(int,find.split(name+': db ')[1].splitlines()[0].split(',')))
        assert ids[-1]==0 and len(ids)==len(columns)+1
        for c,col in zip(ids,columns):
            assert c not in codes
            codes.add(c)
            put(c,bytes(col))
    label('q_tab',shifted(b'Tab',2))
    for name,s in [('q_en',b'EN'),('q_ru',b'RU')]:
        lang=shifted(s,4)
        lang[0][4]|=0xe0  # Three white dots between Tab and the two capitals.
        label(name,lang)
    # Row 2 uses just these characters. Move their ink one scanline up
    # without shifting the panel titles or any other digit on screen.
    top=bytearray(range(128))
    for c in sorted(set(b' 0123456789+SDIEFile ofstrack')):
        assert glyph(c)[0]==0
        top[c]=tile(glyph(c)[1:]+b'\0')
    (out/'counter.bin').write_bytes(top[32:])
    assert all(c<194 for i,c in enumerate(top) if i!=c)
    # Split ordinary text two scanlines below the cell boundary. The last
    # two rows are packed by a lossless, font-specific index in strip5a.
    tails=set(glyph(i)[6:] for i in range(32,194))
    assert len({(((x<<2)|(x>>6))&255)^y for x,y in tails})==len(tails)
    labels=bytearray()
    extra={}
    for word in (b'Preparing...',b'Unpacking...',b'Loading...  '):
        assert len(word)==12
        shapes=[bytes(2)+glyph(c)+bytes(6) for c in word]
        for part in (0,8):
            for shape in shapes:
                key=shape[part:part+8]
                labels.append(extra.setdefault(key,194+len(extra)) if any(key) else 32)
    assert len(extra)<=62
    (out/'strip.bin').write_bytes(b''.join(extra))
    (out/'labels.bin').write_bytes(labels[:48])
    (out/'stage.bin').write_bytes(labels[48:])
    for c,target in enumerate(aliases,128):
        assert font[8*target:8*target+8]==glyph(c)
    (out/'aliases.bin').write_bytes(aliases)
    # Tile 0 is not a character or a search tile. The progress bar is written
    # by fill/put, never by a zero-terminated print operation.
    assert font[:8]==bytes(8) and 0 not in pairs and 0 not in codes
    font[:8]=bytes.fromhex('00ffffffffffff00')
    (out/'ui_font.bin').write_bytes(font)
    (out/'findmap.bin').write_bytes(pairs)
    pieces=['ui_font.bin','findmap.bin','counter.bin','aliases.bin','labels.bin','stage.bin','strip.bin']
    chunk=b''.join((out/n).read_bytes() for n in pieces)
    assert len(chunk)<=4096 and len(labels)==72 and len(extra)*8<=256
    print(path, 'used',len(tiles)-1,'aliases',len([i for i in range(128,192) if aliases[i-128]!=i]),len(chunk))
    return chunk.ljust(4096,b'\0'),bytes(aliases),bytes(top)
made=[atlas(p) for p in ['technical.bin','soft.bin','font.bin']]
assert all(m[1:]==made[-1][1:] for m in made)
(out/'fontbank.bin').write_bytes(made[2][0]+made[0][0]+made[1][0])
rawfont=(out/'font.bin').read_bytes()
def glyph(c): return rawfont[8*c:8*c+8]
def assemble(name):
    exe=os.environ.get('SJASMPLUS','sjasmplus')
    command=[exe,'--nologo','--sym='+name+'.sym','--lst='+name+'.lst','--raw='+name+'.bin',{'ayfast18b':'ayfast18b.asm','help18f':'help18f.asm','short':'shortcut.asm','vgmroute':'vgmroute.asm','gsneo':'gsneo.asm','gspan':'gsneo.asm','s3m14':'s3m14.asm','s3m12d':'s3m12d.asm','scale19c':'scale19c.asm','ymhost12':'ymhost12.asm','drum18n':'drum18n.asm'}.get(name,'main.asm')]
    if name in ('six','seven'):command.insert(1,'-DSIX=1')
    if name=='gspan':command.insert(1,'-DPAN12E=1')
    if name=='plus':command.insert(1,'-DPLUS=1')
    if name=='seven':command.insert(1,'-DSEVEN=1')
    if os.name=='nt' and exe.endswith('.cmd'):
        command=['cmd.exe','/d','/c',*command]
    subprocess.run(command,cwd=out,check=True)
sd=(out/'sd.inc').read_text(encoding="utf-8").split('pathptr:')[0]
lookup=(out/'store.inc').read_text(encoding="utf-8").split('fs_name:')[1].split('open_gpl:')[0]
compare=(out/'ptcheck.inc').read_text(encoding="utf-8").split('compare:')[1].split('prefix:')[0]
(out/'reader.inc').write_text(sd+'\nfs_name:'+lookup+'\ncompare:'+compare,encoding='utf-8')
(out/'errart.bin').write_bytes(bytes(glyph(c)[row] for row in range(8) for c in b'LINK LOST'))
# Addresses in the bridge refer to the exact binary interfaces of 221.
import hashlib
locked={
    "dur.bin": "588e783d01724c79f3951acd2e939cdd09682611de8863bf7fe19486eb508d4a",
    "e10.bin": "68e941bbb35d5b24a3d2578b4ccd31dcadd4ddcc31e6f9082c0a82022de59625",
    "e11.bin": "cc87b0b389355edee83a0c8f0221953e3401f91523e153cb1f8d608bbd134fba",
    "e13.bin": "bc2515b660a1ad57dc47a7de2b66ff59a701bf613f7d139f2df702db90b0dbc5",
    "e14.bin": "6a11bee38ceeaa48b6da46666214426c346abece66476b7975d4a07f7a347a5d",
    "e15.bin": "2a9a8d26efbd773e3791ca3404114b20af4c4ca8e2ed543d6c55938d8c05e1cc",
    "e16.bin": "1b436464d44883e14ca89692e132edf293c824cc7097452052b9ef239e4d5e95",
    "e17.bin": "9d2e8ec4b53f22c2ba695105262ea82bdd3664f96b702c62a2e30bcc7f1090dc",
    "e18.bin": "f749b33c794e3cf539f811e93c956567f6a9524af2ba1889f066f8b5fbcbb859",
    "e19.bin": "a21a02944ad6b1ea2b760d0609b533908b0307c95fb4f3520e669a3a2ae835be",
    "e4.bin": "0d737de735a581ce52e87ed1cce1299a2a169b1f12cce6d18ebcf622afc48d68",
    "e8.bin": "e755db206793a4104a0e824083d172cac7d528050a8e1aaa52cf4cb4f8e8f65b",
    "e9.bin": "e38432270f8d6b1b10e9bbfa86e2dcc4ab5d06098895e944d657f0aa60a10013",
    "fa.bin": "0cc18c7d289886e7120f12f22ab203b9da235371b181c46a0b151cd4fdbf4e46"
}
import json
new=json.loads((src/'locks.json').read_text())
locked.update(new)
locked.update(json.loads((src/"locks6.json").read_text()))
locked.update(json.loads((src/"locks7.json").read_text()))
# TS-18o. Apply only to the six individually hash-locked source binaries.
assemble('drum18n')
drum18n=(out/'drum18n.bin').read_bytes()
assert len(drum18n)==26+64+26+56
def key18n(f,raw):
    if f not in {f'gpymd{i}.bin' for i in range(6)}:return raw
    assert len(raw)==15612 and hashlib.sha256(raw).hexdigest()==locked[f]
    fast=f[5] not in '01'
    patch=drum18n[90:] if fast else drum18n[:90]
    begin,end=(0xc82,0xcba) if fast else (0xcb3,0xcf3)
    # The previous matrix slice writes the operand of the compare.
    assert raw[begin:begin+5]==patch[26:31]==bytes.fromhex('3a017dfe00')
    assert b'\x32'+struct.pack('<H',0xc000+begin+4) in raw[begin-92:begin]
    assert raw[0x9c8:0x9cb]==bytes.fromhex('01bd0a')
    # Keep the original jump installed by fx5.inc. It skips 26 bytes.
    value=raw[:0x9cb]+patch[:26]+raw[0x9e5:begin]+patch[26:]+raw[end:]
    assert value[0x970:0x973]==bytes.fromhex('21007f')
    value=value[:0x970]+bytes.fromhex('cd7900')+value[0x973:]
    assert value[0xa77:0xa7a]==bytes.fromhex('2a04fc')
    value=value[:0xa77]+bytes.fromhex('cd380b')+value[0xa7a:]
    assert len(value)==len(raw)
    return value
extra5=[]
def bank(num):
    page=num if num<0xd0 else num+0x18
    assert page<0xff
    return page
# The approved e12 ABI provides a resident JP 0005h for the TS host.
sid_keys=(src/'gpymrt.bin').read_bytes()
assert len(sid_keys)==6537 and sid_keys[0x65c:0x65f]==bytes.fromhex('cdaec6')
assert bytes(sid_keys[i] for i in [0x684,0x68d,0x696,0x6a1,0x6a8])==bytes([28,25,31,30,27])
assert sid_keys[0x6fe:0x700]==bytes([0,255])
ymresident=(src/'e12.bin').read_bytes()
assert ymresident[0xa15:0xa18] == bytes.fromhex('c30500')
assert ymresident[0xbb1:0xbb3] == bytes.fromhex('150e')
from tspaging import adapt
assemble('ymhost12')
ymhost=(out/'ymhost12.bin').read_bytes()
rows=[]
def group(*names):
    start=bank(len(extra5)+0xcb)
    data=b''
    for f in names:
        fd=key18n(f,adapt(f,(src/f).read_bytes(),ymhost))
        if f.startswith('gp'):
            assert len(f)<=12
            rows.append((f,start,len(data),len(fd)))
        data+=fd
    for i in range(0,len(data),16384):
        extra5.append(data[i:i+16384].ljust(16384,b'\0'))
group('e12.bin')
group('e20.bin')
group('e21.bin','gpxpsg.bin',*['gpymt%d.bin'%i for i in range(6)])
group('gpvtcomp.bin')
group('gpvtcore.bin','gpvtfaa.bin','gpvtfab.bin')
group('gpym2.bnk')
for f in sorted(new):
    if f.startswith('gpym') and f not in {x[0] for x in rows}:group(f)
assert {x[0] for x in rows}=={f for f in new if f.startswith('gp')}
assert bank(len(extra5)+0xcb)==0xfa
(out/'libend.inc').write_text('libend5 equ 230\n')
(out/'library5.inc').write_text('\n'.join('    db %d\n    dw %d,%d\n    ds 4,0\n    db "%s",0\n    ds %d,0'%(page,offset,n,f,22-len(f))for f,page,offset,n in rows))
for filename,h in locked.items():
    if hashlib.sha256((src/filename).read_bytes()).hexdigest()!=h:raise ValueError(filename+' requires revalidation of the ABI')
# D0 copy ABI used by the TS-07a MP3 and GS MOD adapters. Keep the
# full driver hash check above even when these small spans match.
# Validate the adapter sites in addition to the complete image hashes.
assert (src/'gpui.bin').read_bytes()[0x2223:0x2226] == bytes.fromhex('cd00c0')
# The two S3M time shortcuts are specific to the locked 221 provider.
assert hashlib.sha256((src/'gpui.bin').read_bytes()).hexdigest()=='d5b99f6e854cf506b99d8674f402df81b305a61d513be17967de96bbfc6171d4'
timer8=(src/'gptime.bin').read_bytes()
assert timer8[0x15e:0x164]==bytes.fromhex('2abac4110400')
assert timer8[0x47a:0x483]==bytes.fromhex('dde5e1afed7b8bc4c9')
gs=(src/'e2.bin').read_bytes()
assert gs[0x1da:0x1dd]==bytes.fromhex("c3a860") and gs[0x12d6]==0xff
assert gs[0x1f3:0x1fc]==bytes.fromhex("dd2100003ad652fe71")
assert gs[0x3cb:0x3cf]==bytes.fromhex("3ed2d3bb")
assert gs[0x3de:0x3e2]==bytes.fromhex("3e31d3bb")
assert gs[0xf2e:0xf54]==bytes.fromhex("f5c53ae043b7201a7a94e67ffe033812db120f300d06207ed3142310facb7cccca40c1f1fbc9")
# These hooks observe the existing GS host transfers. Never modify its firmware.
for site,code in [(0x47c1,'cd6e58'),(0x4a19,'cd8a52'),(0x4ab1,'01b30011f403'),
                  (0x4ada,'218a4e'),(0x4ae9,'210040'),(0x51eb,'fe083021'),(0x520c,'32e043c9'),
                  (0x516a,'cde1433e02d3'),(0x5262,'d303db04') ]:
    check=bytes.fromhex(code)
    assert gs[site-0x4000:site-0x4000+len(check)]==check,hex(site)
# e7 hooks and message pointers refer to this immutable decoder revision.
e7=(src/'e7.bin').read_bytes()
assert e7[0x3dd1:0x3dd7]==bytes.fromhex('32696a3e3132')
for offset,part in ((0x3328,b'Not enough memory'),(0x334c,b'TFE file'),(0x3362,b'Unsupported'),(0x3eaa,b'YM2203')):
    assert e7[offset:].startswith(part)
assemble('short')
stub=(out/'short.bin').read_bytes()
assert len(stub)==2048
ph=bytearray(1024)
struct.pack_into('<32s12sBBBBHHBBHHH',ph,0,b'OmniPlayer TS-07 / Shortcut',b'SpectrumProg',16,18,12,26,0x8000,0x7fff,0,2,0,0x5b00,1)
ph[80:112]=b'OmniPlayer link TS-07'.ljust(32)
ph[256:259]=bytes([128,4,2])
(out/'shorthead.bin').write_bytes(ph[:259])
banks=(4,8,9,10,11,13,14,15,16,17,18,19)
def base_image(i):
    data=(src/f'e{i}.bin').read_bytes()
    if i==13:
        # The AY loader clears each private page with LDIR. Keep the
        # original page mapping, byte value, end registers and stack.
        assert hashlib.sha256(data).hexdigest()==locked['e13.bin']
        assert data[0x255b:0x256b]==bytes.fromhex('2100c01101c001ff3f3a117877edb0c9')
        assert data[0x24ee:0x24f6]==bytes.fromhex('457cb720372a2378')
        data=data[:0x24f3]+bytes.fromhex('cd180e')+data[0x24f6:]
        data=data[:0x2563]+b'\x0f'+data[0x2564:0x2568]+bytes.fromhex('c35100')+data[0x256b:]
    return data[:16384].ljust(16384,b'\0')
banks_data=b''.join(base_image(i) for i in banks)
assemble('omni')
assemble('six')
six=(out/'six.bin').read_bytes()
import re
sixlab={k:int(v,16) for k,v in re.findall(r'([\w.]+): EQU 0x([\da-fA-F]+)',(out/'six.sym').read_text())}
assert sixlab['busy_labels']==0xf35 and sixlab['rt_service']==0x3555
# SIX only. The IM2 trampoline is reachable for every bus vector.
assert sixlab['vgm_select18e']==0x0d10 and sixlab['vgm_end18e']<=0x0e15
assert sixlab['rt_latch4']==0x0909 and sixlab['rt_tick.ready']==0x1700
assert six[0x8800:0x8901]==bytes([9])*257
assert six[0x8e0e:0x8e11]==bytes([0xc3])+struct.pack('<H',sixlab['vgm_irq18e'])
assert six[0x8c00:0x8d01]==bytes([13])*257
assert b'OmniPlayer TS-07 / MoroAICraft' in stub and b'OPLINK07' in stub
assert b'OmniPlayer TS-07 / MoroAICraft' in six[:32768]
assert len(six)==49152 and six[:32768]==(out/'omni.bin').read_bytes()[:32768]
pages6=[]
for n in (1,5,6,7,22,23):
    buf=(src/f'e{n}.bin').read_bytes()
    for i in range(0,len(buf),16384):pages6.append(buf[i:i+16384].ljust(16384,b'\0'))
assert len(pages6)==10
# e5 installs the VGM/VGZ router on TS-Conf (#0FFC=10). Replace
# only the selector in its init template, never the pinned player.
e5=(src/'e5.bin').read_bytes()
assert hashlib.sha256(e5).hexdigest() == '1ebdc8305b235911dbcf268519f2fcd794ecb40f79a56a86a3e73ff1799026ab'
assert pages6[1] == e5[:16384] and pages6[2] == e5[16384:].ljust(16384,b'\0')
assert pages6[2][7:26] == bytes.fromhex('3afc0ffe0ac29380219880113d40017000edb0')
assert pages6[2][0xb8:0xcc] == bytes.fromhex('3ef8c33d403ef9c33d403efec33d403effc33d40')
assert pages6[1][0x119c:0x11a1] == bytes.fromhex('210642cbd6')
assert pages6[1][0x2b6:0x2bc] == bytes.fromhex('217076119872')  # YM2203 header source
assert e5[0x1021:0x1028] == bytes.fromhex('e1d1cda545afc9')
assert e5[0x1114:0x1117] == bytes.fromhex('11df02')
assert e5[0x1124:0x1128] == bytes.fromhex('117203c3')
assemble('vgmroute')
router=(out/'vgmroute.bin').read_bytes()
assert len(router)==32+0x31
# e5 native mixer path, two SAA dispatch hooks and the init copy size.
assert e5[0x3df4:0x3dfc] == bytes.fromhex('3acf6ffe02ca427e')
assert e5[0x40cd:0x40d7] == bytes.fromhex('c501fdff3ef2cd3d40c1')
assert e5[0x4137:0x413b] == bytes.fromhex('72407c40')
pages6[2] = (pages6[2][:0x98]+router[:32]+pages6[2][0xb8:0xd7]
             +router[32:]+pages6[2][0x108:])
for addr in (0x4a7b,0x4a98,0x4d36,0x4d49):
    i=addr-0x4000
    assert pages6[1][i-3:i+3] == bytes.fromhex('01fdbfed51c9')
    pages6[1]=pages6[1][:i]+bytes.fromhex('c34440')+pages6[1][i+3:]
# SAA stop only. The command handler at #51ce and initial note clock stay intact.
assert sixlab['saa_sync19f']==0x34f9 and sixlab['saa_sync_end19f']<=0x3555
assert pages6[1][0x3055:0x305d]==bytes.fromhex('210642cb56c49551')
assert pages6[1][0x1195:0x11a3]==bytes.fromhex('1e1c1602cdce51210642cbd6afc9')
pages6[1]=pages6[1][:0x119c]+bytes([0xc3])+struct.pack('<H',sixlab['saa_sync19f'])+pages6[1][0x119f:]
# e7 owns TFM/TFC/TFD/TFE. Its shared #7D74 selector replaces bits
# 0..1, preserving bits 2..3 from the #7DD0 latch. Start with YM
# selected (bit 3), FM enabled (bit 2 clear). On OmniSound and
# TSFM Pro F0/F1 route writes to SAA1099 instead of the two YM2203.
# Change only the initial latch in the TS image, not the pinned e7,
# SAA, or MTC. Leave register/status reads and the timings intact.
assert pages6[4] == e7[:16384]
# The MTC-only TFE accelerator replaces the transpose loop *after*
# the original cancel hook. Its fallback/page-split writer stays pinned.
assert hashlib.sha256(e7).hexdigest()=='7e2bbc70f107fb9c5f8bd1639cb4c9c5400d7662ad3d262ebdc525d2f30f79a7'
assert e7[0x64e7:0x64ed]==bytes.fromhex('c3 a7 aa 22 22 bd')
assert e7[0x6aa7:0x6ab0]==bytes.fromhex('cd 3c aa 21 00 00 c3 ea a4')
assert e7[0x6520:0x6527]==bytes.fromhex('22 14 bd ed 43 16 bd')
assert e7[0x6810:0x6816]==bytes.fromhex('21 00 20 22 aa a9')
assert e7[0x68db:0x68e6]==bytes.fromhex('3e 01 32 68 77 cd a8 80 c3 f9 a3')
assert e7[0x5b29:0x5b2f]==bytes.fromhex('c5 d5 e5 2a 96 9d')
ptscan=(src/'gpmtc.bin').read_bytes()
for addr,old in [(0x85cb,'ed 73 da 85'),(0x8935,'ed 73 4f 89'),(0x8991,'11 9f ff'),(0x810e,'f5 c5 d5 e5'),(0x898b,'fd 7e 08 fd 77 09')]:
    assert ptscan[addr-32768:].startswith(bytes.fromhex(old)),hex(addr)
assert e7[0x3d7c:0x3d8c] == bytes.fromhex('e6036f3ad07de60cb532d07df6f0ed79')
assert e7[0x3dd0] == 0x02
pages6[4] = e7[:0x3dd0] + bytes([e7[0x3dd0] | 8]) + e7[0x3dd1:16384]
assert hashlib.sha256((src/'gpmtc.bin').read_bytes()).hexdigest()=='92d906a0aed8c9cfad04f4fee95d883da82144f3389776c594ef9963e66fcf85'  # M175 ABI
pages6+=[((out/'fontbank.bin').read_bytes().ljust(12288,b'\0')+(src/'gpmtc.bin').read_bytes()).ljust(16384,b'\0'),six[32768:]]
assert len(pages6)==12
# Bank 16 holds the 195-byte end of the pinned e7. Reuse its padding
# without allocating another SPG block or disturbing the cold loader.
(out/'tempos.bin').write_bytes(b''.join(struct.pack('<H',(32000+i//2)//max(1,i)) for i in range(256)))
# Each signed input contributes 0..127, centred at 64.  No pair
# overflows an unsigned DAC even at maximum gain with correlated PCM.
def amplitude12(v,x):
    x=x if x<128 else x-256
    return min(127,64+(v*x+15)//30)
lut=bytes(amplitude12(v,x) for v in range(16) for x in range(256))
vol=bytes((max(1,(v*15+31)//63) if v else 0) for v in range(64))
assert min(lut)==0 and max(lut)==127 and lut[:256]==bytes([64])*256
(out/'lut12.bin').write_bytes(lut)
(out/'vol12.bin').write_bytes(vol)
(out/'neo12.bin').write_bytes(bytes((2*v+1)//3 for v in range(64)))
# Unroll just the pair of 64-sample kernels. The first writes the
# immediate operand of ADD A,n in the second, within local GS RAM.
for i12 in (0,1):
    kernel=[]
    for j in range(64):
        kernel+=["    ex af,af'",'    ld c,(hl)','    ld a,(bc)']
        if not i12:
            kernel.append(f'    ld (mix12_{j}+1),a')
        else:
            kernel+=[f'mix12_{j}:','    add a,0',f'    ld (ix+{j}),a']
        kernel+=["    ex af,af'",'    add a,iyh','    adc hl,de']
    (out/f'mix12_{i12}.inc').write_text('\n'.join(kernel)+'\n',encoding='ascii')
assemble('gsneo')
neo=(out/'gsneo.bin').read_bytes()
# A pair of lookup pages per MOD voice. The right gain occupies
# the high nibble, so no change to the 40-byte GS command.
levels = bytearray()
for pan in range(16):
    for vol in range(16):
        lo,hi = ((vol+1)//2,)*2 if pan in (7,8) else ((vol*(15-pan)+7)//15,(vol*pan+7)//15)
        levels.append(lo | hi<<4)
(out/'panlaw.bin').write_bytes(levels)
def panlevel(v,sample):
    signed=sample if sample<128 else sample-256
    return min(63,32+(signed*v+30)//60)
panlut=bytes(panlevel(v,i) for v in range(16) for i in range(256))
assert min(panlut)==0 and max(panlut)==63 and panlut[:256]==bytes([32])*256
(out/'panlut.bin').write_bytes(panlut)
for last in (0,1):
    kernel=[]
    for j in range(32):
        kernel+=["    ex af,af'",'    ld a,(hl)','    ld c,a','    exx','    ld c,a']
        for side in (0,1):
            if side:kernel+=['    ld a,(bc)','    exx']
            else:kernel+=['    ld a,(bc)']
            kernel+=['    add a,(hl)']
            if last:
                kernel+=['    ld (de),a','    ld (hl),0']
                kernel+=['    dec d','    dec d','    inc e'] if side else ['    inc d','    inc d']
            else:
                kernel+=['    ld (hl),a']
            kernel+=['    inc l','    exx']
        kernel+=["    ex af,af'",'    add a,iyh','    adc hl,de']
    (out/f'stereo12_{last}.inc').write_text('\n'.join(kernel)+'\n',encoding='ascii')
assemble('gspan')
stereo=(out/'gspan.bin').read_bytes()
assert len(stereo)<=0x1000 and len(stereo)==len(neo)
assert len(neo)<=0x1000  # F700 begins the 12a wave overlay
(out/'gssize.inc').write_text('gsbytes11 equ %d'%len(neo))
assemble('plus')
plus=(out/'plus.bin').read_bytes()
assert len(plus)==65536 and plus[:49152]==(out/'omni.bin').read_bytes()
tail=(src/'e7.bin').read_bytes()[32768:]
assert len(tail)==195 and pages6[6]==tail.ljust(16384,b'\0')
assert not any(plus[49152:49152+256])
# The first 195 bytes of page 16h are shared with e7. The detector
# occupies only previously unused space below the locator at 1400h.
import re
aux18d={k:int(v,16) for k,v in re.findall(r'([\w.]+): EQU 0x([\da-fA-F]+)',(out/'plus.sym').read_text())}
assert aux18d['pre8']==0x137 and aux18d['post8']==0x168
assert aux18d['gzip18d']==0x1300 < aux18d['gzip18d_end']<=0x1400
assert plus[49152+0x165:49152+0x168]==b'\xc3\x00\x13'
pages6[6]=pages6[6][:256]+plus[49152+256:]

raw=(out/'omni.bin').read_bytes()
assert len(raw)==49152
extra=raw[32768:]
raw=raw[:32768]
assert raw[0x4000:0x4006]==b'OMNI03' and 0x4000<len(raw)<=0x8000
size=(len(raw)-0x4000+511)//512
import re
symbols={k:int(v,16) for k,v in re.findall(r'([\w.]+): EQU 0x([\da-fA-F]+)',(out/'omni.sym').read_text())}
assert symbols['ay_clear18o']==0x51 and symbols['ay_input18o']==0xe18
assert symbols['drum_table18o']==0x79 and symbols['clear_gate18o']==0xd01
assert symbols['sid_init_key18o']==0x6a and symbols['drum_init_key18o']==0xb38
# Reject a build that changes the physical reservation silently.
assert symbols['font_page18']==symbols['visual_bank18']==0x21
assert symbols['info_backup18']==symbols['font_bytes18']==0x800
assert symbols['info_backup18']+symbols['info_bytes18']<=0x1700
assert (symbols['visual_first18'],symbols['visual_state18'],symbols['visual_limit18'])==(0x1800,0x3800,0x4000)
assert symbols['eof_code']<=0xbe00 and symbols['extra_end']<=0x3e00
assert symbols['load_engine']==0x174 and symbols['stage4']==0x2e2
assert 0x700 <= sixlab['resident18c'] < sixlab['copy18c'] < 0x800
# Resident VGM acknowledges only e5's aligned read and matching page count.
assert e5[0x40b:0x417] == bytes.fromhex("c906000e48cd0500cd0f76c9")
assert e5[0x435:0x456] == bytes.fromhex("fa793252440cc5d5e50efccd0500b7280be1d1c10d3e0232e44618523e00c6e96f")
print('TS-19h reserve: page 21h, offset 1800h..3fffh (8192+2048)')
# Deliberate internal gaps are measured separately from end-of-bank slack.
assert symbols['op_original']==0x84f3 and symbols['shade_options']==0x1a0a
assert symbols['stage_delay17']==0xbde3
print('free main (internal, tail)',0x84f3-symbols['resident_spare18'],0xbe00-symbols['eof_code'])
print('free menus (internal, tail)',0x1a0a-symbols['menu_spare18'],0x3e00-symbols['extra_end'])
banks_data+=(src/'fa.bin').read_bytes()
banks_data+=(src/'dur.bin').read_bytes()
banks_data+=b''.join(extra5)
assemble('seven')
seven=(out/'seven.bin').read_bytes()
assert re.search(r'^rt_slot: EQU 0x0+E9$',(out/'seven.sym').read_text(),re.M|re.I)
assert 49152<len(seven)<=49152+0x1b00 and seven[:32768]==raw
pages7=[(src/'gpui.bin').read_bytes().ljust(16384,b'\0')]
for slot in (0,2,3):
    body=(src/f'e{slot}.bin').read_bytes()
    if slot==0:
        for address,expected in [(0x49d5,'3ab971'),(0x49f5,'3aba713c'),(0x4a0a,'dd21b773'),(0x4f18,'fdcb1366'),(0x4f05,'c67f57'),(0x4f4f,'c6b96f'),(0x4f74,'fd5612'),(0x46e1,'cdae4f'),(0x4222,'3a1f40')]:
            assert body[address-0x4000:].startswith(bytes.fromhex(expected))
    if slot==2:
        assert len(body)==9441
        body=body.ljust(0x2500,b'\0')+seven[49152:]
    if slot==0:
        for address,expected in [(0x400c,'c32242'),(0x4cd0,'3aba71fd7710c9'),(0x4f80,'47c62c6f'),(0x4fae,'dbc41730')]:
            assert body[address-0x4000:].startswith(bytes.fromhex(expected))
        for address,expected in [(0x4a92,'c90000'),(0x4d6d,'fd7e01fdbe02c8'),(0x493f,'cd3e45af'),(0x48b6,'cb74c48447562300cd0913'),(0x48cb,'22b448'),(0x47fe,'2100063e20')]:
            assert body[address-0x4000:].startswith(bytes.fromhex(expected)),hex(address)
        assert body[0xf62:0xf74]==bytes.fromhex("c6fe6fce4f95676efd7e12e680b5fd7712c9")
        assert body[0x7f8:0x7fb]==bytes.fromhex("21ffff")
        assert body[0x8fa:0x8fd]==bytes.fromhex("011e00")
        assert body[0x6f91:0x6fa0]==bytes.fromhex("cd6daf21a0af114076015602edb0c9")
        assert 0x7640+0x256<=0x7900
        assert body[0x693:0x698]==bytes.fromhex('212c510616')
        assert body[0x119c:].startswith(b'ProTracker') and body[0x11bf:].startswith(b'Octalyzer')
        # Only the existing native even-width tags may enter the TS-18o clock.
        assert [body[x:x+5] for x in range(0x1164,0x119c,7)]==[
            (str(n)+'CH').encode()+bytes([n]) for n in range(10,25,2)]
        ptr=int(re.search(r'^modtypes10: EQU 0x([\da-fA-F]+)',(out/'seven.sym').read_text(),re.M).group(1),16)
        table=body[0x112c:0x119c]+b'CD81\x08\xbfQCD61\x06\xbfQ'
        assert ptr+len(table)<=0x224e and seven[32768+ptr:32768+ptr+len(table)]==table
        assert table[42:47]==b'6CHN\x06' and table[49:54]==b'8CHN\x08'
        assert len(table)==18*7
        body=body[:0x694]+struct.pack('<HBB',ptr,6,len(table)//7)+body[0x698:]
        # Replace just the S3M loader loop. Keep the original module, the
        # validator, replay and the MOD loader intact. Check absolute ABI.
        assert hashlib.sha256(body[0x1569:0x1696]).hexdigest()=='38ecc56173a30bac9a6baa4742e13364942d4820f99db567ae9e0ed69b7b1dd0'
        assert body[0x1696:0x169c]==bytes.fromhex('110210cd3e44')
        # TS-13: lock the S3M clock patches to the exact scanner and
        # tempo166 handler. Reconsider them if tempo slides are added.
        scanner=(src/'gpui.bin').read_bytes()
        assert scanner[0x1a0f:0x1a15]==bytes.fromhex('7cfe20d2d09d')
        assert scanner[0x18aa:0x18b0]==bytes.fromhex('22429e22449e')
        assert scanner[0x1d25:0x1d35]==bytes.fromhex('2100803e02110000f53a329e4f0600f1')
        assert scanner[0x1d45:0x1d52]==bytes.fromhex('e5b7ed42e1d2359ded53409ec9')
        assert scanner[0x2065:0x206d]==bytes.fromhex('fe20d2559cc3739d')
        assert body[0x2dc9:0x2dcf]==bytes.fromhex('fe20d8c3804f')
        def labels12d(name):
            return {k:int(v,16) for k,v in re.findall(r'^([\w.]+): EQU 0x([\da-fA-F]+)',(out/(name+'.sym')).read_text(),re.M)}
        abi12d=labels12d('seven')
        (out/'s3mabi.inc').write_text(''.join(f'{name} equ {abi12d[name]}\n' for name in ('point12d','refill12d')))
        assemble('s3m12d')
        loader=(out/'s3m12d.bin').read_bytes()
        assert len(loader)==0x1696-0x1569
        patch=bytearray(body)
        patch[0x1569:0x1696]=loader
        # 50 Hz already comes from TS-Conf. Leave the MOD timer alone.
        # Hook only S3M: initial BPM, tempo changes and the wait after
        # clearing the per-tick flow flags. Preserve native end and pause.
        assert body[0x0c:0x0f]==bytes.fromhex('c32242')
        assert body[0x2f00:0x2f07]==bytes.fromhex('af326a6fc3ae4f')
        patch[0x2f04]=0xc9
        for addr, expected in ((0x1321,'3a32c0cd804f'),(0x1919,'c3b26dc3804f'),(0x2dcd,'fe20d8c3804f')):
            assert body[addr-4:addr+2]==bytes.fromhex(expected)
            patch[addr:addr+2]=struct.pack('<H',abi12d['bpm13'])
        # Preserve the native end test, including the 0 -> 0 corner case.
        assert body[0x247:0x24f]==bytes.fromhex('21ae6fbe773f9fc9')
        assert body[0x1b77:0x1b7f]==bytes.fromhex('b83804af2160c04f')
        patch[0x1b7a:0x1b7d]=struct.pack('<BH',0xc3,abi12d['wrap13'])
        # Redirect only taken failure branches. The 4 original
        # destinations still perform their own unwinds, including POPs.
        for addr, expected, target in (
            (0x25d6, '10ed79b7cad567', 'no_order13'),
            (0x29e8, '56eb7cb5cab96b', 'bad_pattern13'),
            (0x2ad7, 'e579fe19d2e167', 'excess_pcm13'),
            (0x2733, '67cdb267c24e67', 'short_sample13')):
            assert body[addr-5:addr+2]==bytes.fromhex(expected)
            patch[addr:addr+2]=struct.pack('<H',abi12d[target])
        assert body[0x14cb:0x14d2]==bytes.fromhex('cdd76bddcb1f46')
        patch[0x14cc:0x14ce]=struct.pack('<H',labels12d('s3m12d')['select12d'])
        assert body[0x2ed5:0x2eda]==bytes.fromhex('cb74c42254')
        patch[0x2ed8:0x2eda]=struct.pack('<H',abi12d['refill12d'])
        # 0x200600 sample base. Adding -513 to HL also produces a
        # carry. Include the high byte of -513 in the following ADC.
        assert body[0x170f:0x1718]==bytes.fromhex('01fffd09cee06ccb3f')
        patch[0x1714]=0xdf
        assert body[0x16c6:0x16cf]==bytes.fromhex('dde5fde5cd185dfde1')
        patch[0x16cb:0x16cd]=struct.pack('<H',abi12d['tune12d'])
        # TS-14. Dedicated copy for S3M only. The stock period table is
        # copied first, as in TS-13a. Nothing is appended to the SPG.
        assert len(body)==0x71f6
        for addr,seq in (
            (0x4082,'cd91af'),(0x6973,'af321c6d32'),(0x69e7,'cab96b'),
            (0x5b99,'6faf29'),(0x5bbe,'3afc6f'),(0x5c2d,'2a6c43'),
            (0x5308,'0e00fd7100'),(0x531a,'0c10ed'),(0x5b2e,'fd7705cdb95c'),
            (0x5bf1,'3afc6f3c'),(0x6ad3,'79fe19d2e167dd2140'),(0x57e6,'dd7e01b7c8fd77013d'),(0x6a7a,'cb6fca816a0c'),
            (0x5d69,'fd7e00c638'),(0x5ec1,'fd7e00c650'),(0x5ecd,'fd7e00c608'),
            (0x6b0b,'3a20c06f'),(0x6b3a,'caaa6bc3436e'),(0x5ee0,'fd7e00c668'),(0x6d19,'0000'),(0x6bbe,'e5d52a176d')):
            assert body[addr-0x4000:].startswith(bytes.fromhex(seq)),hex(addr)
        export14={k:abi12d[k] for k in ('ramlimit7','rt_files5','rt_format','prefs6','preview14','mapOrders14','no_order13','rt_pg2','rt_map2')}
        export14['select12d']=labels12d('s3m12d')['select12d']
        (out/'s3m14abi.inc').write_text(''.join(f'{name} equ {v}\n' for name,v in export14.items()))
        assemble('s3m14')
        code14=(out/'s3m14.bin').read_bytes()
        sym14=labels12d('s3m14')
        assert len(code14)<=0xe00 and sym14['orders14']==0xb800 and sym14['info14']==0x7c60
        assert sym14['install14']==0xb200 and sym14['used14']==0x7d00
        assert sym14['blob14']+0x500<=0xb800
        def put14(addr,op,label):
            patch[addr-0x4000:addr-0x4000+3]=struct.pack('<BH',op,sym14[label])
        # The S3M-only channel initializer installs a pan callback.
        # HL already holds the pattern-pointer table, DE the count.
        # Walk over the two bytes of each entry, without doubling HL.
        assert body[0x1337:0x133d]==bytes.fromhex('cdaa53227453')
        assert body[0x1350:0x1359]==bytes.fromhex('22b36f3a24c05f2929')
        assert body[0x13b7:0x13c3]==bytes.fromhex('fe083e03d83e0cc97ee60fc9')
        assert body[0xffe:0x100e]==bytes.fromhex('090a0b0c0d0e0f000001020304050607')
        put14(0x5337,0x21,'pan17')
        patch[0x1357:0x1359]=bytes.fromhex('1919')
        put14(0x4082,0xcd,'install14')
        assert body[0x25d3:0x25d8]==bytes.fromhex('79b7cad567')
        put14(0x65d5,0xca,'checkOrders14')
        put14(0x6973,0xcd,'prepare14')
        patch[0x2976]=0
        put14(0x6b0b,0xcd,'fit14')
        put14(0x6b3a,0xca,'short14')
        put14(0x6ad3,0xc3,'count14')
        put14(0x57e6,0xc3,'guardIns14')
        put14(0x69e7,0xca,'emptyGap14')
        put14(0x5b99,0xc3,'pattern14')
        put14(0x5bbe,0xc3,'seek14')
        put14(0x5c2d,0xc3,'step14')
        # The S3M-only scanner jumps from 9B53 to A255 (then 9B67).
        # A null pattern takes one normal row of time, never an offset-0
        # read of the song title. Invalidate the single-pattern cache.
        timeline=bytearray(pages7[0])
        assert timeline[0x199b:0x199e]==bytes.fromhex('2a2cc0')
        timeline[0x199b:0x199e]=struct.pack('<BH',0xcd,abi12d['mapOrders14'])
        assert timeline[0x1af2:0x1af6]==bytes.fromhex('eb110000')
        assert timeline[0x1b53:0x1b67]==bytes.fromhex('c355a21100c019222a9edd2102c03a369e323f9e')
        timeline[0x1af2:0x1af6]=bytes.fromhex('c3569b00')
        timeline[0x1b56:0x1b67]=bytes.fromhex('eb7cb5200632389ec3ae9c110000c3f69a')
        pages7[0]=bytes(timeline)
        patch=patch.ljust(0x7200,b'\0')+code14
        body=bytes(patch)
    if slot==3:
        # Bank 0D ends at 1E39, after the MIDI image. No extra SPG block.
        assert len(body)==0x5e39
        body=body.ljust(0x6000,b'\0')+stereo.ljust(4096,b'\0')+panlut
    pages7 += [body[k:k+16384].ljust(16384,b'\0') for k in range(0,len(body),16384)]
uart=(src/'e4.bin').read_bytes()[16384:]
helper=(src/'gpm198.bin').read_bytes()
assert len(uart)==52 and len(helper)==8160
bank14=(helper.ljust(8192,b'\0')+uart).ljust(0x2100,b'\0')+(src/'gptime.bin').read_bytes()
# 0E:3100..37ff stays clear of gptime. The read-only INIT template
# goes at 3800, outside every advertised length, not into VM storage.
slot13=(src/'e13.bin').read_bytes()
assert slot13[0xe7:0xea]==bytes.fromhex('cd3242') and slot13[0x232:0x239]==bytes.fromhex('01fdff3effed79')
def crc18b(n):
    for _ in range(8): n=(n>>1)^(0xedb88320 if n&1 else 0)
    return n
(out/'crc18b.dat').write_bytes(bytes((crc18b(i)>>k)&255 for k in (0,8,16,24) for i in range(256)))
assemble('ayfast18b')
aycode=(out/'ayfast18b.bin').read_bytes()
assert len(aycode)==0x3f00 and len(bank14)==0x3100 and len(pages7)==6
assert 0x7a3==symbols['ay_fast18b']<symbols['ay_gate_end18b']<=0x800
assert slot13[0x32cd:0x32d0]==bytes.fromhex('c31455') and slot13[0x33dd:0x33e0]==bytes.fromhex('c3c347')
# The VGM tail and the router are below 0x013f. The loader already
# carries a full page here. Never grow the live slot or the SPG.
assert len(e5)==0x413f and pages6[2][0x13f:]==bytes(0x4000-0x13f)
assert len(pages6[2])==16384 and pages6[2][0x2000:]==bytes(8192)
for name,addr in dict(rt_map2=0x80,rt_map3=0x8e,rt_pg3=0xcb,rt_alloc=0xda,ay_base12=0xe10,ay_index12=0xb8d).items():
    assert aux18d[name]==addr,name
for op,target in {6:0x57c5,0xb:0x7b4a,0xd:0x7b5a,0xe:0x7f2d,0x10:0x49a5,
                  0x21:0x4a45,0x26:0x7f51,0x2b:0x7bda,0x3e:0x7f67,0x3d:0x7c0a,
                  0xc5:0x48af,0xe6:0x7fa1}.items():
    vector=(slot13[0x3600+op]-0x40)*256+op
    assert slot13[vector:vector+3]==struct.pack('<BH',0xc3,target),hex(op)
assert slot13[0x16a3:0x16a6]==bytes.fromhex('11000c')
bank14=bank14+aycode[:0xf00]
pages6[2]=pages6[2][:0x1000]+aycode[0x2f00:]+aycode[0xf00:0x2f00]
pages7 += [bank14,seven[32768:49152]]
assert len(pages7)==8
banks_data+=b''.join(pages7+pages6)
banks=(*banks,'fa','dur',*extra5,*pages7,*pages6)
hdr=bytearray(1024)
struct.pack_into('<32s12sBBBBHHBBHHH',hdr,0,b'OmniPlayer TS-07 / MoroAICraft',b'SpectrumProg',16,18,12,26,0x8000,0x7fff,0,2,0,0x5b00,3+len(banks))
hdr[80:112]=b'OmniPlayer TS-19h'.ljust(32)
hdr[256:262]=bytes([0,31,2,0,31,0x23])
for k in range(len(banks)+1):
    hdr[262+3*k:265+3*k]=bytes([128 if k==len(banks) else 0,31,(0xbc+k if k<20 else 0xd4+k-20 if k<38 else 0x98+k-38)])
spg=hdr+raw+extra+banks_data
# Keep OPLINK07 and all 60 descriptors. Two known zero-padded input
# banks carry the extra blocks until the cold loader restores the zeros.
import cdbuild
cd=cdbuild.build(src,out)
ad=cdbuild.adapter(out,symbols)
def page(p):
    for i in range(60):
        if hdr[258+3*i]==p:return 1024+i*16384
    raise ValueError(p)
def add(p,payload):
    i=page(p)+4096
    assert len(payload)<=12288 and not any(spg[i:i+12288])
    spg[i:i+len(payload)]=payload
for p,f in [(0xc5,'e16.bin'),(0xc6,'e17.bin')]:
    b=(src/f).read_bytes()
    assert len(b)<=4096 and spg[page(p):page(p)+len(b)]==b
add(0xc5,cd[:12288])
add(0xc6,cd[12288:]+ad)
# Exactly 3 x 4096 UI bytes, then the MTC reader's 3492 bytes.
# Only the disjoint trailing #3da4..#3fff belongs to static help.
assemble('help18f')
hint=(out/'help18f.bin').read_bytes()
aid=page(0xaa)
assert len(hint)<=604 and len((src/'gpmtc.bin').read_bytes())==3492
assert len((out/'fontbank.bin').read_bytes())==12288
assert spg[aid:aid+0x3da4]==(out/'fontbank.bin').read_bytes()+(src/'gpmtc.bin').read_bytes()
assert symbols['help_body']==0xfda4 and not any(spg[aid+0x3da4:aid+16384])
spg[aid+0x3da4:aid+0x3da4+len(hint)]=hint
print("UI help",len(hint),"available",604-len(hint))
# Build-time locks for this test release. Unrelated SPG slots and the
# 60 physical descriptors must stay byte-identical to the reference.
if not __debug__: raise RuntimeError("Run the build without -O")
assert len(spg)==984064 and len(set(hdr[258:438:3]))==60
assert hashlib.sha256(hdr[256:438]).hexdigest()=='997c15a2925b48e63c290323b49d9550220af01b480992519ea176bee4c8dd21'
fixed18r={188: '8c279cbdc8719a384a61732b48003145417cb73a8aded33a07a5dcc8eb545f18', 189: '65277559e0ded8c64d28821ec82ae4646fc6b38da55df494853bab34391c05a4', 190: '118d829b75a0bbc2ae7233832c68bb3c2bed653ddb7761d9835e526875abdce7', 191: '1f30f73c3edf79dc3bfa00590e57ec25ea54e4eb953599b1d871f736bba0ccd9', 192: 'a6f69a546a8309fbadae2af4733c1365cc4c1b3a5169ee7f5485cf9e3119db75', 193: 'e8b6785ea61cf7561c484ef070bc07a0437ab435f8c5919be2635449bb020f06', 194: '5bd5497389710605c9c1cc8b43d5ba8c01ae1ea2321dba25f728771b489a10e7', 195: 'dd522443d4ab5a7ef2e43264dd766fa65923d73646754697144d9a2da5a64e2c', 196: '704e6c0beff013ca3ec13c27b3e6d702c99fb19f4aefa3d0e01b90c385d25c4e', 197: 'c0447a1f2cb48ef1b0c4fe4fb920819d045d9f7b3d93fe3b4a53c63204cdae2d', 198: 'd839b87001826e45da8f88b3298e3d73e9ed672055977ccab6006a190d1281f1', 199: '89d551850856ac92454f1adad377ead147c197ddee5a3a51fedb79694fcde516', 200: '188ee5675a7c6337055dc5a89a27e1d6a085be0b3a54f70c76d0e4735994c551', 201: '0cc18c7d289886e7120f12f22ab203b9da235371b181c46a0b151cd4fdbf4e46', 202: '588e783d01724c79f3951acd2e939cdd09682611de8863bf7fe19486eb508d4a', 203: '6aa3d2693fc154c3de18a595b0cec5f7d446ffbf33a205ee4e40d8923fabe669', 204: '0edd1aa059a6f0105de4ca0e55e308fa3b6ee409bb627619169d06feac35d543', 205: '2b66f25e7ee459fc5ce75d76b04dc811f4282b6dc69a1e35d024c35d5e597bab', 206: '14f7e26f07d05afe10a9b6d5d689ce8139ba70fcbe8d03bbb5222dae0aac0da7', 207: 'f45b915a11327b3702de5160c27462ece6d2de9867283ea4fd67b6a20d0e4e87', 212: 'dfb2ea56e8f0cd82bb426ce985b65d5156b629627a6e489476a9659cf9c353dd', 213: '5907beb94f366affc1466929518136ca675dfd92551ec9ab251ace78c0dbc1f4', 214: '740b2c8f277982e8c8a25e73691f87b266d5fba7bbcebb0903a4964ae245640d', 215: '26196201029db5aad51e13249355985f73588b54f1576395a911abef94e18bed', 216: 'e3bf0469006e1f172d26599a127c1a2abaff7ce68b8329c0a56a2b6cd9665513', 217: 'c742868b662147c7c45c04e83fabcb0ca42278e8ba7ef22bbc2e7d999b2a2b38', 218: '6a515745a133db1adf33863af6032817b68afac9af9d0d8aa0b5ef17667bf74b', 219: '79c116db038a1aaa1dcd9dc22fdf02b8adebad677966dc61b31c3a7b49b7c0e6', 220: '4c391efae347af748182357b02a19cd3ab8b9e5ea989b11471a27431c3572804', 221: 'e2cfbcd156ddc13702c1e050cad00a3c35d1fd1796bd2ae0cac6190393462c89', 222: 'fa077530efc31da1ba32f8dadfe2c1000010b9af285bf271ab7f14901721aefb', 223: 'e3ce31d582ce833253c73aa0052afce9de8ada9c914f1dae21b6b355c35ae559', 224: '750f05fdec09941985ffcaa3a7a1cb9925401fa03372874426949bd7a0c99a59', 225: 'a808120da06ae5280af84c191cb8ac7d4f1c62500fd109d4a175aa07a2f68e4c', 226: '1282dbb6fa05167575e5c84e770f1a8060c517c7690d09f0ed5f5ecee8840031', 227: 'b9ec25cc9a65aca6427f053781dac3c309c158f56691ee7eb28f0bb4cd96f731', 228: '2ca6bf5611f5fedf84a8df049665ce0c367381107d2c82193391350490df4c6b', 229: 'e8e7b98c555729908664cb53456fa9c4d61146c4daed77053ad029cf5b18a3aa', 152: 'e6817accd9be4d9ca17235520a65df6e9f0e10f6cbfb51184065dd0b12031a7f', 153: '132426c84bbfc761fd8ea5dd89c69e98131093046fae01ed6da79852589cb3f3', 154: '228fb596a6a8df268799461cca580b7b2bafde3598d1a6f811757b48eae10572', 155: '5b6e1ba262962a337f18b43345d7ba98191d45915c3bfe063c8d8e33f6bef4a8', 156: 'e2736d07c97f268b64d4d619c76dd8829791bb6da405987ed341bad9abcf63fb', 157: '3b0156d9ad04a184e50217690d43e1070fca5b636f576a00184d425c6136cfd8', 158: 'f89619cc432d6e3f396559d905ac2df1a050e255dc9400a5eb84abdda75a133a', 159: '2936c87c0b4fa8f965053b50a711061e8c3a6d389138a9ec0341bcdc14581e25', 160: 'bd1b7033cd9af31710e4ec4f6c3ff4a3a040557755518322a39616c39da04b08', 161: 'c6d27e7b3670f6441914ce49c7b41afd3e3512d47919cff72de766185be48da0', 162: '5bc79ca9fd720d431914d0a174ad480cc79ec98fe3b5f340a7a27cc4e47eb15e', 163: 'c23a721f9da4e4fa745b30a97f811b1bbaca62ccddc24f827e27ee92c2b97850', 164: 'a4b5818f54880cda4ec3e36f535b03e9aec7290948a080f9baba0dae5d16f83e', 165: '04849018777ea13212dc7f8d91f5f3a6aed0bfefc0bb15070f284d6d1d61be45', 166: '2018fda718c8d5a27c03dc6cdcb0b9f6d3344bcb1303a21e8188f8b15e918eed', 167: 'f08547b98f77b75c01f07f934b99662e6484bee4977a84bea79b0dda42dbd9d4', 168: 'f0a5f2febee529eccd9209f4d2cdac5c13f5ddab808992f45236f4f05c922296', 169: '7afe63bc11129861d8c0e95ad8d1bd414473c8124840b49833b1e02975429dd9', 170: '7f51a928b5bfae63cbc2e1d0d354c108981ed33b1128a344319c13ea5ff10da8', 171: '74fabdabef7bad92f0750d4222c99bd3c485eb120fb9cc4f28ab609709c2ba14'}
assert len(fixed18r)==58 and not {2,35}.intersection(fixed18r)
assert symbols['end_low18p']<=0x3a90 and symbols['end_beep18p']<=0x4000
assert symbols['api_beep_text']==0x3e00 and symbols['api_beep_key']==0x3e03
assert symbols['rt_tick']==0x1325
# TS-18s. Pin all 60 pages, including the TFE status, the two
# displayed version letters and the common Stop/Parent dispatch.
fixed18s=dict(fixed18r)
fixed18s.update({2: 'e94e7cbf5233a065e0b2947673e6841f55738d0ea8cf61b26554c7209b5aae13', 35: 'ee367dfa2a3e039af748601721582877bb491d0761d9907c4d17248d5f27ecea', 171: '63b26fbc7a1565df93445253553866e1d13ad654e78a5bbee5a6d2f104e572ee'})
assert len(fixed18s)==60
assert sixlab['busy_stop']==0xf26 and sixlab['m17_status']==0x3255
assert sixlab['busy_arm']==0xeee and sixlab['check_copy6']==0x2c1c
assert symbols['stop_fx5a']==0xbd60 and symbols['play_loop.command']==0xa541
# TS-18t. Only version letters, the AY template, and bank 12h padding.
fixed18t=dict(fixed18s)
fixed18t.update({2: '39483b1e9b7a54bde92c5b12c40634648f16924cfaa42fba58ee4b54fb8ea076', 35: '082f20c0ce9870744c525df1d155887edd86f842b17004f8f16cdb01867c0110', 158: 'f05f0b4a2a154ba17ffc18fa78db099d2456eaf56411697cdc9d9eb8c34423a4', 162: '8b628131fde7b5ec5cb17c834664b5da0668a0b3446e0d9496b218bcdb685be2'})
assert len(fixed18t)==60
# TS-18u. The stamped release routine occupies only BC:3B00..3B7F.
# No change to the original engine images, screen, IM2 or reservations.
assert symbols['rt_release']==0x13c5 and symbols['rt_stop']==0x13b1
assert 0x3b00==symbols['ay_release18u']<symbols['end_release18u']<=0x3b80
assert slot13[9:12]==bytes.fromhex('c3c041')
fixed18u=dict(fixed18t)
fixed18u.update({2: '2697841e9073e8826d4660d15f76f7873e0a4b1ced5c529f7f0e6858d3190e9b', 35: '8baa9a08c4d17b50d5eb6b0fca889707251081d0a7f1bf4bff221b3ef22bc0e4', 188: 'f18e02994bcde0887027d7838a237bec9510727d0ebb5b78f97cc7cc384b5173', 158: 'd6557d5dd053906339640e40b399b9965a7d12c62f370f0cc525c3b5dba136c3', 162: 'c29bd527c96eac85a636f311777c54c4ba3c392556e6f9e5008c69dd7e467a85'})
assert len(fixed18u)==60
# TS-18v. Only the two display letters and the AY template in A2.
# The runtime overlays are mutually exclusive in the retired reader.
fixed18v=dict(fixed18u)
fixed18v.update({2: '2812bd1d87c8feae1c1a9ada66489804d900fb176ef2fae1521cd7996cba86a6', 35: 'eaa37e2aefa42ae44a38c550725730ce0540a825cb9ff7564d17052c1bfa167c', 162: '457331fb5e1c61fab8a103577ee1ff6ca1ae060455c241a65f7907c47989341b'})
assert len(fixed18v)==60
# TS-18w. Two labels, the private AY template, the pre-load checker.
assert symbols['end_one18w']<=0x3b80
for op,target in ((0x01,0x4a1f),(0x3e,0x7f67),(0x06,0x57c5)):
    vector=(slot13[0x3600+op]-0x40)*256+op
    assert slot13[vector:vector+3]==struct.pack('<BH',0xc3,target)
assert slot13[0x2cfd:0x2d00]==bytes.fromhex('cda166')
assert slot13[0x2e9d:0x2ea0]==bytes.fromhex('cdf467')
fixed18w=dict(fixed18v)
fixed18w.update({2: '99288e2048bc4e6a3ccefe73423ae8b64c130297b01c66ad19e6c73caf0a869d', 35: 'dacc81bc90f599d293eae91e35f766ad0404872fe5733dae614196c5d472bc06', 162: '5441c0e3ac23a3b13bdb66949909d59b883b30765e614ee8c55799749976c8d8', 188: '766b6207819d9861622d81a1d58282096aadf1e0d30f28584762753cabc3ba77'})
assert len(fixed18w)==60
# TS-18x. The narrower guest-loop bindings use extra e5 padding.
# No change to the player clock, IRQ, PSG dispatcher or page count.
# First live address AFTER the 65EB helper: adapter only after INIT.
assert slot13[0x2608:0x260d]==bytes.fromhex('c9e5d5cdeb')
for first,refs in {0x6609:[0x6887,0x68c8,0x68ec,0x6913,0x693a,0x6c86],
                   0x6670:[0x679e]}.items():
    assert [0x4000+i for i in range(len(slot13)-2) if slot13[i:i+3]==struct.pack('<BH',0xcd,first)]==refs
assert slot13[0x09fe:0x0a0a]==bytes.fromhex('2aaf53e5f108f5e122af53c3')
assert slot13[0x1e0b]==6 and slot13[0x1e0d]==4 and slot13[0x1e10]==8 and slot13[0x1e3d]==4
fixed18x=dict(fixed18w)
fixed18x.update({2: 'a355b3f7dd116412e7dafe08176455f15245d8b9ad29b3c8a2f52b8c99802c84', 35: '8ced923c7c8a8baacdf8ae1ce1c8dc2f6b40e781a57e6fdff2d3010a14ab0ab7', 162: '483d6449abbd5f6f36781a39677b724290907d2ff8b3ab8bdc9594208ee31987', 158: 'd601107975c6a94372bd73b632556988982c81c696bf6ff23e3489c5055991ff'})
assert len(fixed18x)==60
# TS-19a. Pin the complete new pages and verify every other byte
# against TS-18x. Retain the earlier independent TS-18r checks too.
restore19={2: [(6107, '327394'), (6727, '0a6e3a096efe20380cd61e4f0600093e0912133e1e4f0600'), (7675, '3878')], 35: [(4635, '3878'), (6560, '000000000000'), (6685, '000000000000000000000000000000'), (9284, 'aa94'), (13379, '3a368d'), (13859, '6608'), (14488, '7468652063617264206265666f72652072657374617274696e672e00')]}
fixed19=dict(fixed18x)
fixed19.update({2: 'b2963663a380cc70372923127ef16653b2a4dd3b95556ac07ce3189b11152c24', 35: '1a1366b22519c58e2ff68cc8ea17b017dfb439c691dbbcdad0c4ca383444879d'})
assert len(fixed19)==60
def before19(pp):
    data=bytearray(rc2[page(pp):page(pp)+16384])
    for offset,prior in restore19.get(pp,[]):
        old=bytes.fromhex(prior)
        data[offset:offset+len(old)]=old
    return data
# RC2: signatures of every shipped page and of RC1 before the label change.
fixed19b=dict(fixed19)
fixed19b.update({2: '121ab34effa936b2a440c55e703d5c63ed97938b906d223a95b039e0d5f8ddcb', 35: '3fb532b342ebde26428bba472a4da6500e346eee55151593cb74db434fc3bd85'})
# TS-19h. Ensure we have rebuilt the exact RC2 image modulo the three
# version bytes, then apply the isolated slot patch after its checks.
# Only the error exit at #1579 changes in the route selector.
# Verify the entire image against RC2 and 19d after reversing our exact edits.
def check_19e(data):
    for bank, offset, expected, original in (
        # OPL4 wide MOD upload in its own overlay. Freeze byte counts and all entry points.
        (0xa6,0x37d5,bytes.fromhex('c3bd7d00'),bytes.fromhex('e53ad079')),
        (0xa6,0x38cb,bytes.fromhex('78e60fcc0913'),bytes.fromhex('dbc40fdc0913')),
        (0xa6,0x38df,bytes.fromhex('cdce7d'),bytes.fromhex('790b04')),
        (0xa6,0x38e9,bytes.fromhex('78e60fcc0913'),bytes.fromhex('dbc40fdc0913')),
        (0xa6,0x38fa,bytes.fromhex('cdc77d'),bytes.fromhex('210080')),
        (0xa6,0x3bbd,bytes.fromhex('cd0913e53ad079c3d979cd0913210080c9cd0913790b04c9'),bytes.fromhex('000000000000000000000000000000000000000000000000')),
        (0x9f,0x1579,bytes.fromhex('caed2f'),bytes.fromhex('ca1615')),
        (0x9f,0x2fed,bytes.fromhex('3adf00fe2b3e08de00c31615'),bytes(12)),
    ):
        pos=page(bank)+offset
        assert data[pos:pos+len(expected)]==expected,hex(pos)
        assert len(expected)==len(original)
        data[pos:pos+len(original)]=original
rc2 = bytearray(spg)
# Validate the only two modified spans before restoring the 19e reference.
s19f = page(171)+0x34f9
e19f = page(171)+sixlab['saa_sync_end19f']
assert rc2[s19f:e19f]==six[0xb4f9:0x8000+sixlab['saa_sync_end19f']]
assert rc2[s19f:e19f]==bytes.fromhex('210642cbd63ae700fe63202c3a0542b720263a0642fe04201f3a4612fe5828183a802db72012e52ae7007cfe1720082128232b7cb520fbe1afc9')
rc2[s19f:e19f]=bytes(e19f-s19f)
i19f=page(161)+0x119c
assert rc2[i19f:i19f+3]==bytes.fromhex('c3f934')
rc2[i19f:i19f+3]=bytes.fromhex('210642')
# TS-19h. Only the plain Booster worker in the #A2 overlay differs from 19e.
# Validate the actual build, then re-create the prior bytes for the older image locks.
assert hashlib.sha256(aycode).hexdigest()=='676c14db40036925376b35d4eeee0a0973ed73559d78c8fbb39d30049df0561e'
assert hashlib.sha256(spg[page(162):page(162)+16384]).hexdigest()=='85df5ba6f7b399dfa01f09d63017c5529c0624668976bedbaae42ce7ef0c4560'
old_booster19g=bytes.fromhex(
    'd26978feffc2d269d93a1345feffc2517f3a2145fec3c2517f3a100efefeca517f3a0b47b7c2517f'
    'd51189b9216e6806537efeff28041abe2007231310f3d11857d1c3517f2608ed61d97cc6ff671ad3'
    'fd3c28357bceff5f8a9357d924ed61d97dc6ff6f0ad3fd3c282479ceff4f889147d924ed617dc6ff'
    '6f1ad3fd3c28147bceff5f8a9357c389f911ffff18cd01ffff18de11ffff18ee3acb00f53a0a78e7'
    '3a0b78efdde53a90f932db693a9af932fb693aa6f932156a3ab0f932356a3abbf932526a3ac5f932'
    '706a2acef9220e6a2ad3f922486a2ad8f9228b6a3a087832c66a3a0b7832d26a3a3a5d3d67fd7c6f'
    '01070009af01f0f6093004c60818f90110090901defe0930033c18fa01220109dd6f477dfd677887'
    '808787808787803dfd85fd6f247c323a5d3e0132f670dd2600dd7dfe8130513a9af9473ab0f9b047'
    '3ac5f9b0fe0330403ab453cdc86930383ab253cdc86930303acff9cdc86930283ad4f9cdc8693020'
    '3ad9f9cdcd693018d97ad9cdcd693010210f6acbfe21496acbfe3a0978efdd24ed4bb153ed5bb353'
    '2ab553dd7cb72804cbf8cbfad9180ed640fe3ec9d680fe3ec9d9c3517f2608d97cc60067cb7a2821'
    '1acb7f2813cb77201dd9327645ed41ed6106bfed7906ffd97bce005f8a9357180ecdb66a18db3c20'
    'efcd3f6c110000d924d97dc6006fcb7828210acb7f2813cb77201dd9327745ed41ed6106bfed7906'
    'ffd979ce004f889147180ecdbb6a18db3c20efcd3f6c010000d9247c326c457dc6006fcb7a281f1a'
    'cb7f2811cb77201b327845ed41ed6106bfed7906ff7bce005f8a93571816cdb66a18dd3c28063d32'
    '6c4518e908cd3f6c0811000008dd2dc2d669d9dd7cb72804cbb8cbbadde1ed43b153ed53b35322b5'
    '53f1ef3a0b78e71189b9c31547e5626b1803e56069c5087c0707e601c60001af13ed79cbfccbf46e'
    '3e00ed79087dc1e1c9'
)
assert len(old_booster19g)==0x2b1
assert rc2[page(162)+0x2dbd:page(162)+0x306e]==aycode[0x1cbd:0x1f6e]
rc2[page(162)+0x2dbd:page(162)+0x306e]=old_booster19g
assert hashlib.sha256(aycode[:0x1cbd]+old_booster19g+aycode[0x1f6e:]).hexdigest()=='8576709cbfcc420b6064008c41313aabf49896929dfff1c0973812924dbb1e09'
assert hashlib.sha256(rc2[page(162):page(162)+16384]).hexdigest()=='5ba4b954b02abafa58637829f44877ffdbc3fe0a63f117e53bb0319f94d34c0f'
# prior image normalization
check_19e(rc2)
for pos in [80+len('OmniPlayer TS-19'), page(2)+0x1dfc,page(35)+0x121c]:
    assert rc2[pos-5:pos+1]==b'TS-19h'
    rc2[pos]=ord('b')
# Shorter host checks for the two guest handlers. Reconstruct the reference
# image in memory only. Any change outside the audited spans fails RC2 locks.
for pos19c,previous19c in [
    (0x117e, '23'),
    (0x119c, '2313'),
    (0x1231, '300104141414c9'),
    (0x12b7, '23'),
    (0x140b, '23'),
    (0x28f5, 'e766223f73217d672202722190ab11096601ea'),
    (0x298d, '2313'),
    (0x3bc2, 'ba660603cd8a6b20721313062acd8a6b20692a258ecbb40613237e3c285d10f9cbf42287'),
    (0x3c04, '010800edb0e1c110ea21000022258e2198d1223b8e2ab753cbb42b36012bd9792198d11108000600d977af8708d111518e0116233e02c3566cd1c3c55713c521232225ce7efeff28286f2600292929110c61191100d13e08eda03d20fb2a3bce11080019223bcec110d2cd3f6cc2677f21a48ded52c2677f1804d9c3677f3a3a5dfe19da677f2175670608cd506cc2677f2ab7530161ceb7ed42c2677fd97cfed120d77db720d3d921628e06987ee6c0fe40c2677f232310f4210040cdc04421618e0100915e235623cbfa0a120c79fe9820f2cbba13d52191cf22b753d9d12198d179d6984f300105d9cd396c11ac8d01c0173ef8c3566c98d1eda03dc2a5cd3e3c21be8db7ed52280a21028eb7ed52c21f4a3c32e96732c667cd3f6cc21f4a3a3a5dfe06da1f4a21e667060dcd506cc21f4ad97cd640fe3f3804d9c31f4ae5d9e1d5cdc04406137e3ce607772310f8cbbce5d9e1010000d9d1210d0019ebaf080136043eabc3566c13007e3ce60777230b78b120f50000000000000000000000'),
]:
    off19c=page(162)+pos19c
    ref19c=bytes.fromhex(previous19c)
    rc2[off19c:off19c+len(ref19c)]=ref19c
# TFD/TFE must follow the same pre-release as TFC/TFM.
dispatch19c=page(171)+0xb5b
assert rc2[dispatch19c:dispatch19c+8]==bytes.fromhex('d61e280cfe043808')
rc2[dispatch19c:dispatch19c+8]=bytes.fromhex('fe1e280cfe1f2808')
assert hashlib.sha256(rc2).hexdigest()=="939ebc8507b4541eff2910e86beff26c411fdfc4ea168c10087b739626adbc4e"
for pp,ref in fixed19b.items():
    raw=bytearray(rc2[page(pp):page(pp)+16384])
    assert hashlib.sha256(raw).hexdigest()==ref, hex(pp)
    if pp in (2,35):
        q={2:0x1dfc,35:0x121c}[pp]
        assert raw[q-5:q+1]==b'TS-19b'
        raw[q]=ord('a')
    assert hashlib.sha256(raw).hexdigest()==fixed19[pp], hex(pp)
    assert hashlib.sha256(before19(pp)).hexdigest()==fixed18x[pp], hex(pp)
for name,addr in dict(go=0x9474,print_n=0x997d,put=0x998e,fill=0x9996,play_loop=0xa4d0,
                      elapsed=0xa977,minutes=0xa794,stage_limit18c=0x19a9,
                      font_page18=0x21,info_bytes18=3840,info_backup18=2048).items():
    assert symbols[name]==addr,name
assert symbols['dn_end18']<=0x19a9 and symbols['extra_end']<=0x3e00
assert symbols['front_end18']<=0xa4d0 and symbols['info_end18']<=0xa977
assert symbols['gate18']-symbols['palette18']==32 and symbols['resident_spare18']<=0x84f3
for fn in ('print_n','put','fill'):
    off=page(2)+symbols[fn]-0x8000
    assert spg[off]==0x18 and (spg[off+1]+2+symbols[fn]-symbols['raw'+fn.replace('_n','')+'18'])%256==0
def ui18(field,count):
    off=page(0x23)+symbols[field]
    return spg[off:off+count]
assert ui18('theme',2)==bytes([2,2]) and ui18('settings',11)==ui18('saved_options',11)
assert ui18('cfg_max',10)==bytes([5,2,2,1,1,1,1,1,5,2])
assert ui18('op_dn',14)==b'DOS Navigator\0' and 28+13==41
print("DN UI checks PASS")
# The TS slot is checked before patching. Keep all original inputs pinned.
assemble('scale19c')
at19c=page(0xcb)
assert spg[at19c:at19c+16384]==ymresident.ljust(16384,b'\0')
for offset,name19c,cap19c in [(0x2984,'init19c',22),(0x2f75,'ratio19c',139),(0x282a,'entry19c',48),(0x2ce5,'product19c',82)]:
    payload19c=(out/(name19c+'.bin')).read_bytes()
    old19c=bytes.fromhex('d1e1ebd5e5d5e51100f021b31acd4a76f1f1cd414a00') if offset==0x2984 else bytes(cap19c)
    assert 0<len(payload19c)<=cap19c and ymresident[offset:offset+cap19c]==old19c
    spg[at19c+offset:at19c+offset+len(payload19c)]=payload19c
prior19g=bytearray(spg)
for address in (96,page(2)+0x1dfc,page(35)+0x121c):
    prior19g[address]=ord('g')
assert hashlib.sha256(prior19g).hexdigest()=='fa976d6065d30804f98940363740cbf9ef1b33d4b59a71dccbff1266f7af5270'
canonical19e=bytearray(spg)
canonical19e[page(162)+0x2dbd:page(162)+0x306e]=old_booster19g
prior19f=bytearray(canonical19e)
for address in (96,page(2)+0x1dfc,page(35)+0x121c):
    prior19f[address]=ord('f')
assert hashlib.sha256(prior19f).hexdigest()=='3a8a466e657058a759d6323dede7e496a99ffaacd0b7eea6e3c527d26dca6c72'
canonical19e[s19f:e19f]=bytes(e19f-s19f)
canonical19e[i19f:i19f+3]=bytes.fromhex('210642')
prior19e=bytearray(canonical19e)
for address in (96,page(2)+0x1dfc,page(35)+0x121c):
    prior19e[address]=ord('e')
prior19d=bytearray(canonical19e)
check_19e(prior19d)
for i19e in (96,page(2)+0x1dfc,page(35)+0x121c):
    assert prior19d[i19e-5:i19e+1]==b'TS-19h'
    prior19d[i19e]=ord('d')
assert hashlib.sha256(prior19d).hexdigest()=='8b82236e017dccf08a586075eb1dd5fbcee34f28548f7a78cfed77af312e09d5'
assert aux18d['first19e']==0x7dbd and aux18d['mirror19e']==0x7dce
assert hashlib.sha256(prior19e).hexdigest()=='b4a693176b7851afa48e85adefaf2af52348ad48d46eb3e072c333856f2bf230'
print('SHA19h',hashlib.sha256(spg).hexdigest())
(out/'OMNI.SPG').write_bytes(spg)
# Keep the separate companion exactly as delivered with TS-18e.
assert hashlib.sha256(cd).hexdigest()=='621ae8c8b58842b3ed6bd33d2e1365c117be323962011249c1cd71236fdf8fd1'
assert hashlib.sha256((out/'cd07.bin').read_bytes()).hexdigest()=='e0004521fa88b24c2b826359ac2eed814bf22d207d357d86f5d8df3d6532a142'
solo=(src/'CDPLAY.SPG').read_bytes()
assert hashlib.sha256(solo).hexdigest()=='c4b1ead457cbc7b25a1b99a150d72f16113c3f750563f2ee252e65ddc30963ad'
(out/'CDPLAY.SPG').write_bytes(solo)
# Optional TS-BIOS loader for /OMNI.SPG, not the shortcut in a nested launch.
import binascii
rec=b'OPLINK07'.ljust(510,b'\0')
rec+=struct.pack('<H',binascii.crc_hqx(rec,65535))
raw=stub+rec
h=struct.pack('<9sHHBB',b'OMNITS06C',0x8000,len(raw),0,len(raw)//256)
boot=h+struct.pack('<H',(sum(h)*257+105)&65535)+raw
(out/'boot.$C').write_bytes(boot)
for name in ['omni.bin','OMNI.SPG','boot.$C']:
    b=(out/name).read_bytes()
    print(name,len(b),hashlib.sha256(b).hexdigest())

# Audited h dependencies, including adapter and data ABI.
for name,ref in {'mtc15.inc': 'ec8211376cc8c31bccce536a440b783ac349b3c0fcb85b84962123bd2353e21c', 'mtc15scan.inc': 'a1b8b1e78c42f1e4e5922b88def9ac5f84be7f340f2b08737aab6ace65c01164', 'mtc17a.inc': '14b67f2a1d72c75fed56d2c1d777313b0b927673b20d8c03dfd3ce11eb4caf74', 'boards6.inc': 'ab70668084a859cc7dc505cd047a6fc2e89c24a0c6d8c6761a8e3082fde31553', 'e7.bin': '7e2bbc70f107fb9c5f8bd1639cb4c9c5400d7662ad3d262ebdc525d2f30f79a7', 'gpmtc.bin': '92d906a0aed8c9cfad04f4fee95d883da82144f3389776c594ef9963e66fcf85'}.items():
    assert hashlib.sha256((src/name).read_bytes()).hexdigest()==ref,name



# Audited i dependencies, including adapter and data ABI.
for name,ref in {'pair8c.inc': 'a422cfea0ab77965151df25db1143ab882c47b1557f86db0757738783b85ce33', 'pairplay8c.inc': 'cb589ca471f09ab95310010ae631b16bf396a2d437576f778f6c18a377cea268', 'e12.bin': 'fc2a4acd7d594f0d580ee4d3b8099bd9274110a27929b2aa2f8b018469b6c36d', 'alco8c.inc': 'c7a6766facf4f348c946e799328a1d2f45c3050687fc08a4c1d66031a5e54f6e', 'sq6a.inc': '971298fac2c059ac7132fa99624fec408e497ae7b51e6a67944d2161643c1d48', 'sqplay6a.inc': '7bc1a8483ee5fcb3f3c0fba37ac4c5fa246a2618f8af46fcf7aee962cab8454c'}.items():
    assert hashlib.sha256((src/name).read_bytes()).hexdigest()==ref,name



# Audited j dependencies, including adapter and data ABI.
for name,ref in {'asc4a.inc': '83db428fb8b48017a1bb784f9cca94abed5b5be22ab18e5cb058352b05ff9927', 'time4.inc': '1ee3cdfaeb7670916d29200c054beb83654d63646bb9f3255baf1020202f6d2c'}.items():
    assert hashlib.sha256((src/name).read_bytes()).hexdigest()==ref,name



# Audited k dependencies, including adapter and data ABI.
for name,ref in {'e6.bin': '5dcc949f3cc25dc7862e00e6e315c78d70f7b6d504b82f483f3e10ae87a3430d'}.items():
    assert hashlib.sha256((src/name).read_bytes()).hexdigest()==ref,name



_saa=(src/'e6.bin').read_bytes()
assert _saa[0x1a7:0x1af]==bytes.fromhex('161c3e02cd3248c9')
assert _saa[0x635:0x63c]==bytes.fromhex('11021c7bcd3248')
assert _saa[0x2dd:0x2e6]==bytes.fromhex('21bc4516197ecd3248')
assert _saa[0x2eb:0x2ee]==bytes.fromhex('15f82b')
assert _saa[0x9dc:0x9e9]==bytes.fromhex('161c3a1f40ee01cd3248cd370b')
assert sixlab['saa_bind18k']==0x261 < sixlab['saa_gate18r'] < sixlab['saa_end18r'] <= 0x300
# The resident service table immediately above SAA, IM2 and all non-SAA
# bytes outside the TS-18r SAA slot include the bounded TS-18s status hooks.
_six=rc2[page(171):page(171)+16384]
assert hashlib.sha256(_six[:0x261]+_six[0x300:]).hexdigest()=='846f878ba145cac85a1c65449d2bdcd315535d762377a1a9987191e7ad52d398'
assert _six[0xc00:0xd01]==bytes([0x0d])*257
assert _six[0xd0d]==0xc3 and _six[0x2fe:0x300]==b'\x00\x00'
assert 0xb46==sixlab['leave18q']<sixlab['end_leave18q']<=0xc00

# Audited l dependencies, including adapter and data ABI.
for name,ref in {'gpm198.bin': '4819ced09b3c807ce41bb58d4aed32b8641d85f751d540d347831036818f1126', 'e4.bin': '0d737de735a581ce52e87ed1cce1299a2a169b1f12cce6d18ebcf622afc48d68', 'e3.bin': '1eac72b9103baf58f90de449b4a2c2ac266d1cee6e071ac49ebe6bba73b48ee0'}.items():
    assert hashlib.sha256((src/name).read_bytes()).hexdigest()==ref,name



assert (src/'e3.bin').read_bytes()[0x960:0x975]==bytes.fromhex('3a985ab7cabb572a9157ed5b93577cb5b2b3c2df57')
assert (src/'e4.bin').read_bytes()[0x1cb9:0x1cce]==bytes.fromhex('3a1958b7ca3c552a1255ed5b14557cb5b2b3c26055')
assert (0x5791+0x30e,0x5512+0x30e)==(0x5a97+8,0x5818+8)
assert 79+1+86*5<=69+64*7

# Audited m dependencies, including adapter and data ABI.
for name,ref in {'gsneo.asm': 'f8a59744249916528fc87f43e279284b879e72daac1f948c9431ca23161eca4f', 's3m14.asm': '43a14d8f1da1918d7c877c31eb6773c3e1d8019475679869a27d9492f270f415', 's3m12d.asm': 'a149065754024f4c3e0553ab4a34f7403e3a72e8d7fff8db126045fd545216ec', 'mp3clock8b.inc': '553fe743e775a9e76f74260a5ba7137018ff4022b2f88c86af3e980121a692de'}.items():
    assert hashlib.sha256((src/name).read_bytes()).hexdigest()==ref,name

# Compare the rest of page 0x2 with TS-18r after normalizing only approved bytes.
check18s=before19(2)
check18s[0x1dfc:0x1dfd]=bytes.fromhex('72')
check18s[0x2549:0x254b]=bytes.fromhex('20a6')
check18s[0x3de6:0x3ded]=bytes.fromhex('fe223e0c2001af')
assert hashlib.sha256(check18s).hexdigest()=='9666cff9a473504b9364d013a48bdb576767412b48dc2325d9a434d1c11a17bf'

# Compare the rest of page 0x23 with TS-18r after normalizing only approved bytes.
check18s=before19(35)
check18s[0x121c:0x121d]=bytes.fromhex('72')
assert hashlib.sha256(check18s).hexdigest()=='4cbd5ff228ac222e119758324a027bf3325a2711c284a202cc8eac90916ab203'

# Keep the firmware, navigation and both private stacks on their established ABI.
assert symbols['key']==0x935e and symbols['readkey']==0x9330
assert symbols['matrix_arm18n']==0x84ea and symbols['matrix_filter18n']==0xbdf4
assert symbols['pt2_gate18j']==0x392f and symbols['restore_browser']==0xa623
assert (out/'omni.bin').read_bytes()[0xb8d1:0xb900]==bytes(47)
