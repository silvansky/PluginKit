"""Check CTest inventory and render offscreen editor scenarios."""
import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys
import wave

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('plugin')
parser.add_argument('tests', nargs='+')
parser.add_argument('--size', type=int, nargs=2)
parser.add_argument('--scenario', action='append', default=[])
args = parser.parse_args()
build = Path('build')
out = build / 'shots'
out.mkdir(parents=True, exist_ok=True)
ctest = ['ctest', '--test-dir', str(build), '-C', 'Release']
expected = set(args.tests)
if sys.platform == 'darwin':
    expected.add('au_load_and_render')
actual = json.loads(subprocess.check_output([*ctest, '--show-only=json-v1']))['tests']
missing = expected.difference(test['name'] for test in actual)
if missing:
    sys.exit(f'Missing tests: {sorted(missing)}')
subprocess.run([*ctest, '--output-on-failure', '--no-tests=error'], check=True)
shot = build / (args.plugin + 'Shot')
if sys.platform == 'win32':
    shot = build / 'Release' / (args.plugin + 'Shot.exe')

if sys.platform == 'darwin':
    # Standalone builds using a custom JUCE entry point have a separate target.
    products = build / (args.plugin + '_artefacts') / 'Release'
    app = products / 'Standalone' / (args.plugin + '.app')
    if not app.exists():
        app = build / (args.plugin + '_Standalone_artefacts') / 'Release' / (args.plugin + '.app')
    for bundle in (app, products / 'AU' / (args.plugin + '.component'),
                   products / 'VST3' / (args.plugin + '.vst3')):
        binary = bundle / 'Contents' / 'MacOS' / args.plugin
        symbols = subprocess.check_output(['nm', '-a', binary])
        if b'3kit5Trace' in symbols or b'kit::Trace' in symbols:
            sys.exit(f'Debug trace found in {binary}')
        if b'KitDarwinHeap' in subprocess.check_output(['otool', '-L', binary]):
            sys.exit(f'Test allocator linked into {binary}')
    print('Release bundles are free of trace symbols and test allocator dependencies')


def invoke(*options, valid=True):
    result = subprocess.run([shot, *options], timeout=45)
    if (result.returncode == 0) != valid or result.returncode not in (0, 2):
        sys.exit(f'Unexpected return code {result.returncode}: {options}')


def render(name, *options, scale=1):
    path = out / (name + '.png')
    invoke('--out', path, '--scale', str(scale), *options)
    header = path.read_bytes()[:24]
    if header[:8] != b'\x89PNG\r\n\x1a\n':
        sys.exit(f'Invalid PNG: {path}')
    if args.size and struct.unpack('>II', header[16:]) != tuple(int(n * scale) for n in args.size):
        sys.exit(f'Wrong dimensions: {path}')


if sys.platform in ('win32', 'darwin'):
    invoke('--check-timers')
invoke('--list')
render('default')
render('small', scale=0.5)
render('large', scale=2)
for scenario in args.scenario:
    name, *options = scenario.split()
    render(name, *options)
with wave.open(str(out / 'test.wav'), 'wb') as f:
    f.setparams((1, 2, 48000, 0, 'NONE', ''))
    f.writeframes(struct.pack('<hh', 6000, -6000) * 6000)
render('wav', '--input', out / 'test.wav')
for args_bad in (['--scale', 'nan'], ['--param', 'unknown=1'], ['--layout', '9:9'],
                 ['--audio', '-1'], ['--hover', '9000,9000'], ['--input', 'absent.wav']):
    invoke('--out', out / 'invalid.png', *args_bad, valid=False)
invoke('--out', out, valid=False)
