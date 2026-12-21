"""Pack only the tested ASI and its companion INI at the ZIP root."""
import configparser
import hashlib
from pathlib import Path
import re
from zipfile import ZIP_DEFLATED, ZipFile

source = Path(__file__).resolve().parents[1]
base = 'MishkaMidsummer_BabyNameDice_UC'
plugin = source / (base + '.asi')
settings = source.parent / 'Optional' / (base + '.ini')
log = (source / 'VALIDATION.txt').read_text(encoding='utf-8')
version = re.match(r'Baby Name Dice (\d+\.\d+\.\d+) ', log)[1]
target = source / f'BabyNameDice-{version}-UC.zip'
binary = plugin.read_bytes()
ini = settings.read_bytes()
config = configparser.ConfigParser(interpolation=None)
config.read_string(ini.decode('ascii'))
if config['UI']['Theme'] != 'Classic' or config['BabyNameDice']['Source'] != 'Auto':
    raise ValueError('Release INI must use the defaults')
if ('SHA256 ' + hashlib.sha256(binary).hexdigest() not in log or
        log.count('PASS 4 UI themes.') != 2 or log.count('PASS 26 pet comparisons') != 2):
    raise ValueError('Run the checks for this ASI with both executables first')
if f'Baby Name Dice {version} active'.encode() not in binary:
    raise ValueError('The ASI version must match the test log')
entries = {plugin.name: binary, settings.name: ini}
with ZipFile(target, 'w', ZIP_DEFLATED, compresslevel=9) as output:
    for name, content in entries.items():
        output.writestr(name, content)
with ZipFile(target) as release:
    if release.namelist() != list(entries) or any(release.read(k) != v for k,v in entries.items()):
        raise ValueError('Invalid release archive')
print(target.name, hashlib.sha256(target.read_bytes()).hexdigest())
