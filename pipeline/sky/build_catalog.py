"""Rebuild sky/data/bsc5.csv from the Yale Bright Star Catalogue, 5th revised edition (ASCII).

    curl -O http://tdc-www.harvard.edu/catalogs/ybsc5.gz && gunzip ybsc5.gz
    python -m sky.build_catalog /path/to/ybsc5

The downloaded file is read as fixed-width data only (byte positions from its ReadMe, CDS V/50).
Kept: HR number, Bayer/Flamsteed designation, J2000 RA/Dec (deg), proper motion (mas/yr, mu_alpha*),
V magnitude, B-V, spectral class (first two characters). Stars fainter than V = 6.5 are dropped.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'data', 'bsc5.csv')


def _f(s):
    s = s.strip()
    return float(s) if s else None


def parse_line(line):
    line = line.rstrip('\n').ljust(197)
    if not line[75:77].strip() or not line[102:107].strip():
        return None
    hr = int(line[0:4])
    name = line[4:14]
    ra = (int(line[75:77]) + int(line[77:79]) / 60.0 + float(line[79:83]) / 3600.0) * 15.0
    dec = int(line[84:86]) + int(line[86:88]) / 60.0 + int(line[88:90]) / 3600.0
    if line[83] == '-':
        dec = -dec
    v = float(line[102:107])
    bv = _f(line[109:114])
    sp = line[127:147].strip()
    pmra = _f(line[148:154]) or 0.0
    pmde = _f(line[154:160]) or 0.0
    fl = name[0:3].strip()
    bayer = name[3:7].replace(' ', '')
    con = name[7:10].strip()
    desig = ''
    if con:
        if bayer:
            desig = bayer + ' ' + con          # e.g. 'Alp Ori', 'Omi2 CMa', 'Pi3 Ori'
            desig = desig.replace('  ', ' ')
        elif fl:
            desig = fl + ' ' + con             # e.g. '17 Tau'
        if fl and bayer:
            desig += '|' + fl + ' ' + con
    return dict(hr=hr, desig=desig, ra=ra, dec=dec, pmra=pmra * 1000.0, pmde=pmde * 1000.0, v=v, bv=bv,
                sp=sp[:2])


def build(src, out=OUT, vmax=6.5):
    rows = []
    with open(src, 'r', encoding='latin-1') as f:
        for line in f:
            r = parse_line(line)
            if r is not None and r['v'] <= vmax:
                rows.append(r)
    with open(out, 'w', encoding='ascii', newline='\n') as f:
        f.write('# Yale Bright Star Catalogue 5th rev. ed. (Hoffleit & Warren 1991, NASA ADC / CDS V/50), V<=%.1f\n'
                % vmax)
        f.write('# hr,desig,ra_j2000_deg,dec_j2000_deg,pmra_mas_yr(mu_alpha*),pmdec_mas_yr,vmag,b_v,sp\n')
        for r in rows:
            bv = '' if r['bv'] is None else '%.2f' % r['bv']
            f.write('%d,%s,%.5f,%.5f,%d,%d,%.2f,%s,%s\n' % (r['hr'], r['desig'], r['ra'], r['dec'],
                                                           round(r['pmra']), round(r['pmde']), r['v'], bv, r['sp']))
    return len(rows)


if __name__ == '__main__':
    print(build(sys.argv[1]), 'stars ->', OUT)
