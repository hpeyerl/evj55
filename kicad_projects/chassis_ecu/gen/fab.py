"""Write the JLCPCB fab outputs to ../fab/:

  chassis_ecu_gerbers.zip   gerbers (4 Cu, mask, paste, silk, edge) + excellon drill
  chassis_ecu_bom_jlc.csv   assembly BOM (written here by bom.py)
  chassis_ecu_cpl_jlc.csv   placement file, only the parts in the BOM

Run after the board is final (zones are refilled by kicad-cli).
"""
import csv
import os
import shutil
import subprocess
import zipfile

import bom

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
PCB = os.path.join(PROJ, 'chassis_ecu.kicad_pcb')
FAB = os.path.join(PROJ, 'fab')
GERB = os.path.join(FAB, 'gerber')
LAYERS = 'F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts'


def run(args):
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit('%s failed:\n%s%s' % (args[:4], r.stdout, r.stderr))


def main():
    shutil.rmtree(GERB, ignore_errors=True)
    os.makedirs(GERB)
    run(['kicad-cli', 'pcb', 'export', 'gerbers', '--check-zones', '--subtract-soldermask',
         '-l', LAYERS, '-o', GERB + '/', PCB])
    run(['kicad-cli', 'pcb', 'export', 'drill', '--excellon-separate-th', '-u', 'mm', '-o', GERB + '/', PCB])
    zp = os.path.join(FAB, 'chassis_ecu_gerbers.zip')
    with zipfile.ZipFile(zp, 'w', zipfile.ZIP_DEFLATED) as z:
        for fn in sorted(os.listdir(GERB)):
            z.write(os.path.join(GERB, fn), fn)
    shutil.rmtree(GERB)
    print('gerbers:', os.path.relpath(zp, PROJ))

    bom.main()
    with open(bom.OUT) as f:
        refs = set(r for row in csv.DictReader(f) for r in row['Designator'].split(','))

    raw = os.path.join(FAB, 'pos_raw.csv')
    run(['kicad-cli', 'pcb', 'export', 'pos', '--format', 'csv', '--units', 'mm', '--side', 'both', '-o', raw, PCB])
    out = os.path.join(FAB, 'chassis_ecu_cpl_jlc.csv')
    seen = set()
    with open(raw) as f, open(out, 'w', newline='') as g:
        w = csv.writer(g)
        w.writerow(['Designator', 'Mid X', 'Mid Y', 'Layer', 'Rotation'])
        for row in csv.DictReader(f):
            if row['Ref'] not in refs:
                continue
            seen.add(row['Ref'])
            side = 'Top' if row['Side'] == 'top' else 'Bottom'
            w.writerow([row['Ref'], row['PosX'] + 'mm', row['PosY'] + 'mm', side, row['Rot']])
    os.remove(raw)
    missing = sorted(refs - seen)
    print('cpl: %d placements%s' % (len(seen), ('; NOT ON BOARD: ' + ' '.join(missing)) if missing else ''))


if __name__ == '__main__':
    main()
