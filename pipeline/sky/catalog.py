"""The star catalogue, proper names and constellation line figures.

Line figures are written here by hand as Bayer/Flamsteed designations (the conventional modern
stick figures; facts of the sky, not anyone's artwork). They are for checking and for the debug
overlay only - the game never draws constellation lines.
"""
import math
import os

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
CATALOG = os.path.join(HERE, 'data', 'bsc5.csv')

PROPER_NAMES = {
    'Alp CMa': 'Sirius', 'Alp Boo': 'Arcturus', 'Alp Lyr': 'Vega', 'Alp Aur': 'Capella', 'Bet Ori': 'Rigel',
    'Alp CMi': 'Procyon', 'Alp Ori': 'Betelgeuse', 'Alp Aql': 'Altair', 'Alp Tau': 'Aldebaran',
    'Alp Sco': 'Antares', 'Alp Vir': 'Spica', 'Bet Gem': 'Pollux', 'Alp PsA': 'Fomalhaut', 'Alp Cyg': 'Deneb',
    'Alp Leo': 'Regulus', 'Eps CMa': 'Adhara', 'Alp Gem': 'Castor', 'Gam Ori': 'Bellatrix', 'Bet Tau': 'Elnath',
    'Eps Ori': 'Alnilam', 'Zet Ori': 'Alnitak', 'Del Ori': 'Mintaka', 'Kap Ori': 'Saiph', 'Eps UMa': 'Alioth',
    'Alp UMa': 'Dubhe', 'Alp Per': 'Mirfak', 'Bet Per': 'Algol', 'Alp UMi': 'Polaris', 'Gam Gem': 'Alhena',
    'Bet CMa': 'Mirzam', 'Del CMa': 'Wezen', 'Eta CMa': 'Aludra', 'Bet Leo': 'Denebola', 'Gam Leo': 'Algieba',
    'Alp Ari': 'Hamal', 'Alp Peg': 'Markab', 'Bet Peg': 'Scheat', 'Gam Peg': 'Algenib', 'Eps Peg': 'Enif',
    'Alp And': 'Alpheratz', 'Bet And': 'Mirach', 'Gam And': 'Almach', 'Alp Cas': 'Schedar', 'Bet Cas': 'Caph',
    'Bet UMi': 'Kochab', 'Eta Tau': 'Alcyone', 'Bet Aur': 'Menkalinan', 'Bet Cet': 'Diphda', 'Alp Cet': 'Menkar',
    'Alp Oph': 'Rasalhague', 'Alp Hya': 'Alphard', 'Bet Cyg': 'Albireo', 'Gam Cyg': 'Sadr', 'Lam Sco': 'Shaula',
    'Sig Sgr': 'Nunki', 'Eps Sgr': 'Kaus Australis', 'Zet UMa': 'Mizar', 'Eta UMa': 'Alkaid', 'Bet UMa': 'Merak',
    'Gam UMa': 'Phecda', 'Del UMa': 'Megrez', 'Alp Lep': 'Arneb', 'Bet Lib': 'Zubeneschamali', 'Alp CrB': 'Alphecca',
    'Alp Ser': 'Unukalhai', 'Gam Cas': 'Gamma Cas', 'Bet Eri': 'Cursa', 'Alp Col': 'Phact',
}
# Turkish names in common use only (no invented names).
PROPER_NAMES_TR = {'Alp UMi': 'Kutup Yıldızı', 'Eta Tau': 'Ülker (Alcyone)'}

CONSTELLATION_NAMES = {
    'Ori': ('Orion', 'Avcı'), 'Tau': ('Taurus', 'Boğa'), 'Gem': ('Gemini', 'İkizler'), 'Aur': ('Auriga', 'Arabacı'),
    'CMa': ('Canis Major', 'Büyük Köpek'), 'CMi': ('Canis Minor', 'Küçük Köpek'), 'Leo': ('Leo', 'Aslan'),
    'UMa': ('Ursa Major', 'Büyük Ayı'), 'UMi': ('Ursa Minor', 'Küçük Ayı'), 'Cas': ('Cassiopeia', 'Kraliçe'),
    'Cyg': ('Cygnus', 'Kuğu'), 'Lyr': ('Lyra', 'Çalgı'), 'Aql': ('Aquila', 'Kartal'), 'Sco': ('Scorpius', 'Akrep'),
    'Peg': ('Pegasus', 'Kanatlı At'), 'And': ('Andromeda', 'Andromeda'), 'Per': ('Perseus', 'Kahraman'),
    'Boo': ('Bootes', 'Çoban'), 'Lep': ('Lepus', 'Tavşan'), 'Vir': ('Virgo', 'Başak'),
}

# Each figure: list of polylines; each polyline a list of designations.
CONSTELLATION_LINES = {
    'Ori': [['Alp Ori', 'Gam Ori'], ['Alp Ori', 'Zet Ori', 'Eps Ori', 'Del Ori', 'Gam Ori'],
            ['Zet Ori', 'Kap Ori'], ['Del Ori', 'Bet Ori'], ['Alp Ori', 'Lam Ori', 'Gam Ori'],
            ['Gam Ori', 'Pi3 Ori', 'Pi2 Ori', 'Pi1 Ori'], ['Pi3 Ori', 'Pi4 Ori', 'Pi5 Ori'],
            ['Alp Ori', 'Mu Ori', 'Xi Ori', 'Chi1 Ori']],
    'Tau': [['Bet Tau', 'Eps Tau', 'Del1 Tau', 'Gam Tau', 'The2 Tau', 'Alp Tau', 'Zet Tau'],
            ['Gam Tau', 'Lam Tau'],
            # the Pleiades (Ulker): Alcyone and its brightest neighbours
            ['17 Tau', '20 Tau', 'Eta Tau', '27 Tau', '28 Tau'], ['17 Tau', '19 Tau'], ['20 Tau', '23 Tau', 'Eta Tau']],
    'Gem': [['Alp Gem', 'Tau Gem', 'Eps Gem', 'Mu Gem', 'Eta Gem'], ['Tau Gem', 'Iot Gem', 'Ups Gem', 'Bet Gem'],
            ['Ups Gem', 'Del Gem', 'Zet Gem', 'Gam Gem'], ['Eps Gem', 'Nu Gem']],
    'Aur': [['Alp Aur', 'Bet Aur', 'The Aur', 'Bet Tau', 'Iot Aur', 'Alp Aur'], ['Alp Aur', 'Eps Aur', 'Zet Aur', 'Eta Aur']],
    'CMa': [['Bet CMa', 'Alp CMa', 'Omi2 CMa', 'Del CMa', 'Eps CMa'], ['Del CMa', 'Eta CMa'], ['Alp CMa', 'Iot CMa', 'Gam CMa']],
    'CMi': [['Alp CMi', 'Bet CMi']],
    'Leo': [['Alp Leo', 'Eta Leo', 'Gam1 Leo', 'Zet Leo', 'Mu Leo', 'Eps Leo'], ['Gam1 Leo', 'Del Leo', 'Bet Leo', 'The Leo', 'Alp Leo'],
            ['Del Leo', 'The Leo']],
    'UMa': [['Alp UMa', 'Bet UMa', 'Gam UMa', 'Del UMa', 'Alp UMa'], ['Del UMa', 'Eps UMa', 'Zet UMa', 'Eta UMa']],
    'UMi': [['Alp UMi', 'Del UMi', 'Eps UMi', 'Zet UMi', 'Bet UMi', 'Gam UMi', 'Eta UMi', 'Zet UMi']],
    'Cas': [['Eps Cas', 'Del Cas', 'Gam Cas', 'Alp Cas', 'Bet Cas']],
    'Cyg': [['Alp Cyg', 'Gam Cyg', 'Eta Cyg', 'Bet1 Cyg'], ['Del Cyg', 'Gam Cyg', 'Eps Cyg', 'Zet Cyg']],
    'Lyr': [['Alp Lyr', 'Zet1 Lyr', 'Bet Lyr', 'Gam Lyr', 'Del2 Lyr', 'Zet1 Lyr'], ['Alp Lyr', 'Eps1 Lyr']],
    'Aql': [['Gam Aql', 'Alp Aql', 'Bet Aql'], ['Alp Aql', 'Del Aql', 'Lam Aql'], ['Del Aql', 'Zet Aql'], ['Del Aql', 'The Aql']],
    'Sco': [['Bet1 Sco', 'Del Sco', 'Pi Sco'], ['Del Sco', 'Sig Sco', 'Alp Sco', 'Tau Sco', 'Eps Sco', 'Mu1 Sco',
            'Zet2 Sco', 'Eta Sco', 'The Sco', 'Iot1 Sco', 'Kap Sco', 'Lam Sco']],
    'Peg': [['Alp Peg', 'Bet Peg', 'Alp And', 'Gam Peg', 'Alp Peg'], ['Alp Peg', 'Zet Peg', 'The Peg', 'Eps Peg'],
            ['Bet Peg', 'Eta Peg'], ['Bet Peg', 'Mu Peg', 'Lam Peg']],
    'And': [['Alp And', 'Del And', 'Bet And', 'Gam1 And'], ['Bet And', 'Mu And', 'Nu And']],
    'Per': [['Alp Per', 'Gam Per'], ['Alp Per', 'Del Per', 'Eps Per', 'Zet Per'], ['Alp Per', 'Bet Per', 'Rho Per'],
            ['Alp Per', 'Eta Per']],
    'Boo': [['Alp Boo', 'Eps Boo', 'Del Boo', 'Bet Boo', 'Gam Boo', 'Rho Boo', 'Alp Boo'], ['Alp Boo', 'Zet Boo'],
            ['Alp Boo', 'Eta Boo']],
    'Lep': [['Alp Lep', 'Bet Lep', 'Eps Lep'], ['Alp Lep', 'Mu Lep'], ['Alp Lep', 'Gam Lep', 'Del Lep']],
    'Vir': [['Alp Vir', 'Gam Vir', 'Del Vir', 'Eps Vir'], ['Gam Vir', 'Eta Vir', 'Bet Vir'], ['Alp Vir', 'Zet Vir', 'Del Vir']],
}

# B-V by spectral class when the catalogue gives none (mean main-sequence values).
_SP_BV = {'O': -0.30, 'B': -0.15, 'A': 0.10, 'F': 0.45, 'G': 0.70, 'K': 1.15, 'M': 1.60, 'C': 2.5, 'S': 1.8,
          'N': 2.5, 'W': -0.25}


class StarCatalog(object):
    def __init__(self, path=CATALOG):
        hr, ra, dec, pmra, pmde, v, bv, sp, desig = [], [], [], [], [], [], [], [], []
        with open(path, 'r', encoding='ascii') as f:
            for line in f:
                if line.startswith('#'):
                    continue
                c = line.rstrip('\n').split(',')
                hr.append(int(c[0]))
                desig.append(c[1])
                ra.append(float(c[2]))
                dec.append(float(c[3]))
                pmra.append(float(c[4]))
                pmde.append(float(c[5]))
                v.append(float(c[6]))
                s = c[8].strip()
                if c[7]:
                    bv.append(float(c[7]))
                else:
                    letter = next((ch for ch in s if ch in _SP_BV), 'A')
                    bv.append(_SP_BV[letter])
                sp.append(s)
        self.hr = np.array(hr)
        self.ra = np.array(ra)
        self.dec = np.array(dec)
        self.pmra = np.array(pmra)
        self.pmde = np.array(pmde)
        self.vmag = np.array(v)
        self.bv = np.array(bv)
        self.sp = sp
        self.desig = desig
        self.index = {}
        for i, d in enumerate(desig):
            for part in d.split('|'):
                if part and part not in self.index:
                    self.index[part] = i
        # unnumbered Bayer forms ('Gam1 Leo' may also be asked as 'Gam Leo', 'Pi Sco' etc.)
        for key, i in list(self.index.items()):
            g, _, con = key.partition(' ')
            base = g.rstrip('0123456789')
            if base != g and (base + ' ' + con) not in self.index:
                self.index[base + ' ' + con] = i

    def __len__(self):
        return len(self.hr)

    def find(self, desig):
        return self.index.get(desig)

    def name(self, i):
        d = self.desig[i].split('|')[0]
        return PROPER_NAMES.get(d, d if d else 'HR %d' % self.hr[i])

    def name_tr(self, i):
        d = self.desig[i].split('|')[0]
        return PROPER_NAMES_TR.get(d, self.name(i))

    def line_segments(self):
        """[(constellation, i, j)] index pairs of every figure segment; unresolved names are skipped."""
        out = []
        for con, polys in CONSTELLATION_LINES.items():
            for poly in polys:
                idx = [self.find(n) for n in poly]
                for a, b in zip(idx[:-1], idx[1:]):
                    if a is not None and b is not None:
                        out.append((con, a, b))
        return out

    def unresolved(self):
        return sorted({n for polys in CONSTELLATION_LINES.values() for p in polys for n in p if self.find(n) is None})


_CACHE = {}


def load(path=CATALOG):
    if path not in _CACHE:
        _CACHE[path] = StarCatalog(path)
    return _CACHE[path]


# ------------------------------------------------------------------------------------------------
# Colour of a star
# ------------------------------------------------------------------------------------------------

def bv_to_temperature(bv):
    """Ballesteros (2012) B-V -> effective temperature (K)."""
    bv = np.clip(np.asarray(bv, dtype=float), -0.4, 2.0)
    return 4600.0 * (1.0 / (0.92 * bv + 1.7) + 1.0 / (0.92 * bv + 0.62))


def _cie_xyz_bar(lam_nm):
    """CIE 1931 2-degree colour matching functions, multi-lobe Gaussian fit (Wyman, Sloan, Shirley 2013)."""
    l = np.asarray(lam_nm, dtype=float)

    def g(x, mu, s1, s2):
        s = np.where(x < mu, s1, s2)
        return np.exp(-0.5 * ((x - mu) / s) ** 2)

    x = 1.056 * g(l, 599.8, 37.9, 31.0) + 0.362 * g(l, 442.0, 16.0, 26.7) - 0.065 * g(l, 501.1, 20.4, 26.2)
    y = 0.821 * g(l, 568.8, 46.9, 40.5) + 0.286 * g(l, 530.9, 16.3, 31.1)
    z = 1.217 * g(l, 437.0, 11.8, 36.0) + 0.681 * g(l, 459.0, 26.0, 13.8)
    return x, y, z


_XYZ_TO_LIN_SRGB = np.array([[3.2404542, -1.5371385, -0.4985314],
                             [-0.9692660, 1.8760108, 0.0415560],
                             [0.0556434, -0.2040259, 1.0572252]])


def temperature_to_linear_srgb(temp_k):
    """Black body of temperature T -> linear sRGB (D65 white), normalised to luminance Y = 1."""
    t = np.atleast_1d(np.asarray(temp_k, dtype=float))
    lam = np.arange(380.0, 781.0, 5.0)
    xb, yb, zb = _cie_xyz_bar(lam)
    l_m = lam * 1e-9
    c2 = 1.4388e-2
    planck = 1.0 / (l_m[None, :] ** 5 * (np.exp(c2 / (l_m[None, :] * t[:, None])) - 1.0))
    xyz = np.stack([planck @ xb, planck @ yb, planck @ zb], axis=-1)
    xyz = xyz / xyz[:, 1:2]
    rgb = xyz @ _XYZ_TO_LIN_SRGB.T
    rgb = np.maximum(rgb, 0.0)
    y = rgb @ np.array([0.2126, 0.7152, 0.0722])
    return rgb / y[:, None]


def star_color(bv, saturation=0.55):
    """Linear sRGB of a star's colour as the eye sees it: black body from B-V, white-balanced so that a
    sun-like star (B-V 0.65) is neutral (the dark-adapted eye has no daylight white point; stars look
    white with a faint tint), then pulled toward white by `saturation` (0 = white, 1 = full colour).
    Luminance (Rec.709 Y) = 1."""
    rgb = temperature_to_linear_srgb(bv_to_temperature(bv))
    ref = temperature_to_linear_srgb(bv_to_temperature(np.array([0.65])))[0]
    rgb = rgb / ref
    y = rgb @ np.array([0.2126, 0.7152, 0.0722])
    rgb = rgb / y[:, None]
    rgb = 1.0 + saturation * (rgb - 1.0)
    rgb = np.maximum(rgb, 0.0)
    y = rgb @ np.array([0.2126, 0.7152, 0.0722])
    return rgb / y[:, None]


def magnitude_to_lux(m):
    """Illuminance (lux) at the eye from a point source of visual magnitude m (m = 0 -> 2.54e-6 lux)."""
    return 2.54e-6 * np.power(10.0, -0.4 * np.asarray(m, dtype=float))
