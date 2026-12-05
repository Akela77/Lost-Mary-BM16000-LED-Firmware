#!/usr/bin/env python3
"""Verify archive contents without network access or external Python packages."""
from pathlib import Path
import hashlib, sys, zipfile
root=Path(__file__).resolve().parents[1]
errors=[]
count=0
for line in (root/'SHA256SUMS.txt').read_text(encoding='utf-8').splitlines():
    expected, name = line.split('  ',1)
    p=root/name
    if not p.is_file() or hashlib.sha256(p.read_bytes()).hexdigest()!=expected:
        errors.append(name)
    count+=1
with zipfile.ZipFile(root/'release/Lost_Mary_BM16000_R14_HAL_Sources.zip') as z:
    for suffix in ('HAL','USB_HIGH'):
        name=f'Lost_Mary_BM16000_R14_{suffix}.hex'
        data=(root/'release'/name).read_bytes()
        if data!=z.read(name) or data!=(root/'firmware'/name).read_bytes():
            errors.append(name+' mismatch')
        base=0; eof=False; n=0
        for line in data.decode('ascii').splitlines():
            b=bytes.fromhex(line[1:]); assert line.startswith(':') and len(b)==b[0]+5 and sum(b)%256==0
            addr=int.from_bytes(b[1:3],'big'); typ=b[3]
            if typ==4: base=int.from_bytes(b[4:6],'big')<<16
            elif typ==0:
                assert 0x08000000<=base+addr and base+addr+b[0]<=0x08006000
                n+=b[0]
            elif typ==1: eof=True
        assert eof and n>0
        print(f'{name}: {n} data bytes, checksum/range OK')
print(f'{count} manifest entries checked; errors: {len(errors)}')
if errors: print('\n'.join(errors)); sys.exit(1)
