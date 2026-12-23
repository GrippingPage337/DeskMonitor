"""Build both images in isolation before offering to upload either board."""
import getpass
import hashlib
import io
import json
import os
import re
import secrets
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path
from urllib.request import urlopen
from pair import pair

ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / '.bench'
S3 = WORK / 'DeskMonitor'
PEER = WORK / 'DeskPeer'
INDEX = 'https://espressif.github.io/arduino-esp32/package_esp32_index.json'
CORE = 'esp32:esp32@3.3.5'
BOARDS = {'S3': ('esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=huge_app,PSRAM=opi,CDCOnBoot=cdc', S3),
          'Classic': ('esp32:esp32:esp32:PartitionScheme=huge_app', PEER)}


def get_cli():
    exe = WORK / 'arduino-cli.exe'
    if exe.exists():
        return exe
    if shutil.which('arduino-cli'):
        return Path(shutil.which('arduino-cli'))
    print('Downloading Arduino CLI for Windows x64...')
    with urlopen('https://api.github.com/repos/arduino/arduino-cli/releases/latest', timeout=30) as r:
        assets = json.load(r)['assets']
    asset = next(a for a in assets if a['name'].endswith('_Windows_64bit.zip'))
    with urlopen(asset['browser_download_url'], timeout=120) as r:
        archive = r.read()
    if asset.get('digest') != 'sha256:'+hashlib.sha256(archive).hexdigest():
        raise RuntimeError('Cannot verify Arduino CLI. Install it from arduino.cc and add to PATH.')
    with zipfile.ZipFile(io.BytesIO(archive)) as z:
        exe.write_bytes(z.read('arduino-cli.exe'))
    return exe


def configure():
    for target in (S3, PEER):
        source = ROOT / 'firmware' / target.name
        shutil.copytree(source, target, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns('bench_private.h','secrets.h','spotify_private.h'))
    private = WORK / 'hotspot.txt'
    if not private.exists():
        private.write_text(secrets.token_hex(8))
    password = private.read_text().strip()
    if not re.fullmatch('[a-f0-9]{16}', password):
        raise ValueError('Invalid .bench/hotspot.txt')
    ssid = 'DesertDrive-'+password[-4:]
    for folder in (PEER, S3):
        (folder/'bench_private.h').write_text(
            f'#pragma once\n#define DESK_AP_NAME "{ssid}"\n#define DESK_AP_PASSWORD "{password}"\n')
    original = ROOT / 'firmware/DeskMonitor/secrets.h'
    dest = S3 / 'secrets.h'
    if original.exists():
        text = original.read_text(encoding='utf8')
        dest.write_text(re.sub(r'(?m)^\s*#define\s+DESK_AP_(NAME|PASSWORD)\b.*$', '', text),encoding='utf8')
    else:
        wifi = input('Optional home 2.4 GHz Wi-Fi name (Enter keeps previous or runs offline): ')
        if wifi or not dest.exists():
            key = getpass.getpass('Home Wi-Fi password: ') if wifi else ''
            dest.write_text('#pragma once\n#define WIFI_SSID '+json.dumps(wifi,ensure_ascii=False)
                            +'\n#define WIFI_PASS '+json.dumps(key,ensure_ascii=False)
                            +'\n#define BACKEND_URL ""\n#define BACKEND_KEY ""\n#define OTA_PASSWORD ""\n',
                            encoding='utf8')
    client = input('Spotify Client ID (Enter skips or keeps pairing): ').strip()
    if client:
        pair(client, S3 / 'spotify_private.h')
    print('Keep the .bench folder private. It contains Wi-Fi and pairing data.')
    return ssid, password


def identify(output):
    if re.search(r'ESP32-S3\b', output, re.I):
        return 'S3'
    if re.search(r'\bESP32(?:-(?:D0WD|D2WD|PICO|U4WD|WROOM|WROVER|SOLO)[\w-]*|(?=[\s(]|$))',output,re.I):
        return 'Classic'
    return None


def select_ports(tool):
    import winreg
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'HARDWARE\DEVICEMAP\SERIALCOMM') as key:
        ports = [winreg.EnumValue(key,i)[1].upper() for i in range(winreg.QueryInfoKey(key)[1])]
    print('Serial ports:', ', '.join(ports))
    chosen = input('Enter the two ESP ports in either order, e.g. COM4 COM7 (Enter for build only): ')
    if not chosen.strip():
        return {}
    selected = chosen.upper().replace(',',' ').split()
    if len(set(selected))!=2 or len(selected)!=2 or not all(
            p in ports and re.fullmatch(r'COM\d+',p) for p in selected):
        raise ValueError('Select exactly two different ESP ports from the list')
    targets = {}
    for port in selected:
        proc = subprocess.run([tool,'--port',port,'read_mac'],stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT,text=True,timeout=50)
        board = identify(proc.stdout)
        if proc.returncode or not board or board in targets:
            print(proc.stdout)
            raise RuntimeError('Expected one S3 and one original ESP32. Check cables, ports and BOOT.')
        targets[board] = port
    return targets


def main():
    if sys.platform!='win32':
        raise RuntimeError('Use the Windows PC connected to the boards')
    WORK.mkdir(exist_ok=True)
    print('Desert Drive | S3 N16R8 + original ESP32 | Close Arduino Serial Monitor first.')
    ssid, password = configure()
    cli = get_cli()
    env = os.environ.copy()
    for name in ('DATA','DOWNLOADS','USER'):
        env['ARDUINO_DIRECTORIES_'+name] = str(WORK/name.lower())
    def run(*args):
        subprocess.run([cli,*args],env=env,check=True)
    marker = WORK / 'installed.txt'
    if not marker.exists() or marker.read_text()!=CORE:
        run('core','update-index','--additional-urls',INDEX)
        run('core','install',CORE,'--additional-urls',INDEX)
        run('lib','install','LovyanGFX','ArduinoJson@7.4.3')
        marker.write_text(CORE)
    tools = WORK / 'data/packages/esp32/tools/esptool_py'
    tool = next(tools.rglob('esptool.exe'),None)
    if tool is None:
        raise RuntimeError('Bundled esptool.exe not found in '+str(tools))
    targets = select_ports(tool)
    for board,(fqbn,folder) in BOARDS.items():
        print('Building',board,flush=True)
        run('compile','--jobs','3','--fqbn',fqbn,'--output-dir',WORK/board,folder)
    if not targets:
        print('Build only. Both images compiled.')
        return
    print('Detected',targets)
    if input('This replaces both sketches and may change partitions. Type FLASH to continue: ')!='FLASH':
        return
    for board,(fqbn,folder) in BOARDS.items():
        run('upload','--fqbn',fqbn,'--port',targets[board],'--input-dir',WORK/board,folder)
        print(board,'upload finished')
    print('Tap RESET on both if necessary. Keep both powered.')
    print('iPhone Wi-Fi:',ssid,' Password:',password)
    print('Stay connected without internet. Open Safari at http://192.168.4.1/')
    print('Check Classic counter, then tap its BOOT button after startup.')


if __name__ == '__main__':
    main()
