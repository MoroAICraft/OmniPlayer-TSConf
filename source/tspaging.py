"""TS-Conf port adapters. Source binaries remain the original pinned inputs."""
import hashlib

HASHES = {
    "gpymrt.bin": "068023f57579302a65d78eae0b30536ab159326babbdf18da78b15f3da420460",
    "gpymmt.bin": "d834fe6d8bb6fb7487114bdc8ecc6e53cb04eaca29aa1b540c2084ab9489aea7",
    "gpymp2.bin": "c9aa56b9373c08931cea1aa86c6dd38bebeeab493f972105637915d6286f84d2",
    "gpympc.bin": "7c8ef419034b48f063408e1d70f36d075c5fc39dd14e545d71169aa9f334b467",
    "gpympm.bin": "69996bd6ab719711cdbc5ac0a4ce269f14a7e0b0fcba353dd041b372d3008b72",
    "gpymtm.bin": "3d77062ebb06cdcbc920b98ddee23bbbfc8dab20dd26099714c20fb718228dd8"
}

def adapt(name, data, host):
    if name not in HASHES:
        return data
    assert hashlib.sha256(data).hexdigest() == HASHES[name], name
    buf = bytearray(data)

    def put(pc, old, new):
        pos = pc-0xc000
        before, after = bytes.fromhex(old), bytes.fromhex(new)
        assert len(after) <= len(before) and buf[pos:pos+len(before)] == before, (name, hex(pc))
        buf[pos:pos+len(before)] = after.ljust(len(before), b'\x00')

    if name=='gpymrt.bin':
        # SID. Only STOP (2) and release (0) get through the initial
        # held-key sentinel FF. 4+7+7 = 4+4+10 on the admitted path.
        put(0xc677,'78b7c2a6c6','78e6fd202a')
        put(0xd5bb,'21d9d5','cd6a00')

    # The standalone resident owns PAGE1..PAGE3. Its shadows at 49h..4bh
    # track the windows even while mapping compiler packets through RSTs.
    if name in ('gpympc.bin','gpymmt.bin'):
        put(0xe71c if name == 'gpympc.bin' else 0xdd8e,
            '01bd0aed78e6100f0fb347ed78c9','e5d52148001600197ed1e1c9')
    if name in ('gpympc.bin','gpymp2.bin'):
        x = 0xda6d if name == 'gpympc.bin' else 0xe175
        put(x, '01bd0aed78e6100f0f3c47ed78', '3a4900')
        put(x+14, '01bd0aed78e6100f0fc60347ed78', '3a4b00')
        put(x+49, '01bd0aed78e6100f0fc60247ed78', '3a4a00')
    if name in ('gpymtm.bin','gpympm.bin'):
        ymt = name == 'gpymtm.bin'
        put(0xc2f2 if ymt else 0xc2d8, '3a5000', '3a4b00')
        if ymt:
            put(0xc31f,'01bd0aed78e6100f0f47ed78','3ebc')
            put(0xc335,'3a4400','3a4900')
            put(0xc369,'01bd0aed78e6100f0fc60247ed78','3a4a00')
            put(0xcbfc,'01bd0aed78e6100f0fc60232a4e93acdcb47','0600c30ecc')
        put(0xc168 if ymt else 0xc182, '3a8ac2' if ymt else '3aa4c2','c9')
        for pc in ((0xcc4c,0xcc62,0xcc82,0xe99d,0xef15,0xef52) if ymt else
                   (0xd023,0xd049,0xd219,0xd242,0xd28c,0xd3b8,0xd5c3,0xd5ec,0xd636,0xf604,0xf66f)):
            put(pc,'01f7b7ed79','01af12ed79')
        # Reuse the same display and key service slots. Unused Nedo entry
        # and lease cleanup hold bounds generation and the TS pause hooks.
        chunks = ((0xc0a3,0xc133),(0xc190,0xc230),(0xcc21,0xcc78),(0xf036,0xf080),(0xcc4c,0xcc95))
        idx = 0
        for i,(lo,hi) in enumerate(chunks):
            if i<2 or (i<4)==ymt:
                buf[lo-0xc000:hi-0xc000] = host[idx:idx+hi-lo]
            idx += hi-lo
        assert idx == len(host)
        # TS-18n. PS/2 Escape in the timed idle slots, matrix still live.
        if ymt:
            put(0xea75,'cab2ea','ca34cc')
            # TS-18o, matrix STOP bypasses debounce in the same slot.
            for where in (0xea0a,0xea14):
                put(where,'c36aea','c355cc')
            put(0xef8a,'062710fe0000','c34ff0')
        else:
            # The MIX1 decoder has recognized STOP. Take the PS/2
            # pending-action path on this sample, before the held gate.
            put(0xef3c,'3e023210f03e00003e4b32e1f0dde9','3e0232027dc38ecf')
            # Keep the shadow handler F0xx valid. The final C1xx slot
            # restores EDxx. LD A,R + 2 NOP is the same 17 T as LD A,H / store.
            put(0xf096,'d9211ded22e1f07c32e5f0d9dde9','d92100c122e1f0ed5f0000d9dde9')
        # 41 T per redundant legacy read / compare. The address at +6
        # remains the writable comparison operand of the linked renderer.
        slot41 = 'ed5fed5f00fe00180100'
        if ymt:
            put(0xdc85,'01fdff','c390c1')
            put(0xdcbf,'c347dc','c3a4c1')
            # Record the only moving score/sample page for UI restoration.
            # OUT + 22T + 4T as before. No attempt to read TS write ports.
            put(0xe9a2,'01bd02ed78ba','32067ded5fbf')
            put(0xef0a,'3a0a7cdbbd325def','ed5f030300000000')
            put(0xef1a,'3a0a7cdbbdfe00c26def',slot41)
            put(0xef4f,'3a5def','3a067d')
            put(0xef57,'3a0a7cdbbdfe00c275ef',slot41)
            put(0xee09,'fe40','fe46')
            put(0xee1d,'c680','c670')
            put(0xee6d,'213830','21020b')
            put(0xeec6,'fe48','fe4e')
            put(0xeeeb,'fe38','fe02')
            put(0xeef3,'fe30','fe0b')
            put(0xef04,'26f1','26c8')
            cells = list(range(0x8b43,0x8b4b))+list(range(0x938a,0x93d0))
            buf[0x800:0x89c] = b''.join(x.to_bytes(2,'little') for x in cells)
        else:
            put(0xd790,'d901fdff','c3b4c1')
            put(0xd7bc,'d9086f08','c3c8c1')
            put(0xf60a,'3a0a7cdbbdfe00c21cf6',slot41)
            put(0xf675,'3a0a7cdbbdfe00c289cf',slot41)
            put(0xd3f0,'e620eea5','e600ee93')
            put(0xd8f1,'3c0fe63fc604','0000e67fc68a')
            put(0xecef,'fe3f','fe46')
            put(0xefe7,'87','00')
            put(0xefeb,'c602','c600')
            for pc in (0xeade,0xebdb):
                put(pc,'ed4b007e','ed4b007f')
            put(0xf3c3,'213830','21020b')
    return bytes(buf)
