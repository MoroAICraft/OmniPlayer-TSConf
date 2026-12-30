"""CDPlay 1.5 / TS-Conf. Compile one bank of SDCC and a small adapter.
Pass SDCC_HOME (Linux prefix) with wsl Ubuntu. Source files are copied."""
from pathlib import Path
import re, json, os, shutil, subprocess, hashlib
def build(src,out):
    base=out/'cd'
    base.mkdir()
    for f in (src/'cd').iterdir():shutil.copyfile(f,base/f.name)
    usr=os.getenv('SDCC_HOME','/usr')
    cmd=['wsl','-d','Ubuntu','--cd',str(base),'--exec'] if os.name=='nt' else []
    cmd+=['env','SDCC_HOME='+usr,'PATH='+usr+'/bin:/usr/bin:/bin']
    script='''set -e
sdasz80 -plosgff crt0.rel crt0.s
sdasz80 -plosgff host.rel host.s
sdcc -mz80 --std-c99 --opt-code-size -c main.c
sdcc -mz80 --std-c99 --opt-code-size -c transport.c
sdcc -mz80 --no-std-crt0 --code-loc 0x120 --data-loc 0x3300 crt0.rel main.rel host.rel transport.rel -o cdplay.ihx
'''
    subprocess.run(cmd+['sh','-c',script],cwd=base,check=True)
    mem=bytearray(16384);used=[]
    for line in (base/'cdplay.ihx').read_text().splitlines():
        b=bytes.fromhex(line[1:]);assert sum(b)%256==0
        if b[3]:continue
        a=int.from_bytes(b[1:3],'big');n=b[0];assert a>=256 and a+n<=0x3300,(a,n)
        mem[a:a+n]=b[4:4+n];used.extend(range(a,a+n))
    sy={n:int(v,16) for v,n in re.findall(r'^\s+([0-9A-F]{8})\s+(\S+)\s', (base/'cdplay.map').read_text(),re.M)}
    end=sy['s__INITIALIZED']+sy['l__INITIALIZED']
    assert end<=0x3d00 and mem[256]==0xcd
    print('CDPlay code/data end',hex(max(used)+1),hex(end))
    (out/'cd06.bin').write_bytes(mem)
    (out/'cdsym.json').write_text(json.dumps(sy,indent=2))
    return mem

def adapter(out,sy):
    body=(out/'cdhost.asm').read_text()
    refs=(set(re.findall(r'\b[A-Za-z_][A-Za-z_0-9]*\b',body))&sy.keys())
    (out/'cdlabels.inc').write_text(''.join(f'{k} equ {sy[k]}\n' for k in sorted(refs)))
    subprocess.run([os.environ.get('SJASMPLUS','sjasmplus'),'--nologo','--sym=cdhost.sym','--lst=cdhost.lst','--raw=cd07.bin','cdhost.asm'],cwd=out,check=True)
    raw=(out/'cd07.bin').read_bytes()
    assert len(raw)<=6144
    print('TS adapter',len(raw))
    return raw.ljust(6144,b'\0')
