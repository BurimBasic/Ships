"""Static release guard. DOSBox gameplay evidence is a separate required check."""
from pathlib import Path
from hashlib import sha256

code = Path('dist/BISMARCK.COM').read_bytes()
source = Path('src/bismarck.S').read_text()
assert '.arch i8086' in source and '.code16' in source
assert code[0] in (0xE9, 0xEB)
assert len(code) < 57344
assert b'BISMARCK /TEST PASS' in code
release = Path('releases/bismarck-v0.6/BISMARCK.COM').read_bytes()
assert code == release, 'Rebuild differs from the DOSBox-tested release'
print(f'PASS: 8086 COM {len(code)} bytes, SHA256 {sha256(code).hexdigest()}')
