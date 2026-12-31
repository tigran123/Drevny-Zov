"""Typeset the page of formulae and write it as page.pgm, white on black, 3200 x 1800.

The plots are computed here from the formulae of the film, page.tex sets them
with the text. Needs NumPy, Matplotlib, pdflatex with TikZ and the Russian
fonts, and pdftoppm. Run it in the directory of page.tex; it overwrites page.pgm.
"""
import os, shutil, subprocess, sys, tempfile
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

TAU = 2 * np.pi


def canvas(w, h):
    fig = plt.figure(figsize=(w, h), facecolor='black')
    ax = fig.add_axes([0, 0, 1, 1], facecolor='black')
    ax.set_aspect('equal')
    ax.axis('off')
    return fig, ax


def knot(ax, n, x0, a=.52, gap=.085):
    """The centre curve of the ribbon T(2,n), seen along the axis of the torus.

    `gap` is half the length of the break in the lower strand at a crossing.
    """
    d = np.gcd(2, n)
    for j in range(d):
        # The strand is lowest where sin(beta) = -1.
        unders = [((1.5 * np.pi + TAU * k - np.pi * j) * d / n) % TAU for k in range(n // d)]
        th = np.linspace(0, TAU, 4001)
        al, be = 2 * th / d, n * th / d + np.pi * j
        x, y = (1 + a * np.cos(be)) * np.cos(al), (1 + a * np.cos(be)) * np.sin(al)
        speed = np.hypot(np.gradient(x, th), np.gradient(y, th))
        keep = np.ones_like(th, bool)
        for u in unders:
            dist = np.abs((th - u + np.pi) % TAU - np.pi)
            keep &= dist > gap / speed[np.argmin(dist)]
        ax.plot(np.where(keep, x, np.nan) + x0, np.where(keep, y, np.nan), color='white', lw=1.1,
                solid_capstyle='butt')


def knots(out):
    fig, ax = canvas(9.6, 3.2)
    for n, x0 in ((3, 0), (2, 3.45), (7, 6.9)):
        knot(ax, n, x0)
    ax.set_xlim(-1.7, 8.6)
    ax.set_ylim(-1.72, 1.72)
    fig.savefig(out, facecolor='black')
    plt.close(fig)


def gyroid(out, size=1000, f=5.0, steps=700):
    """The gyroid inside a ball, as sphere() windows it: the first sheet along
    each ray, drawn by its level lines and its outlines."""
    s = np.linspace(-1.02, 1.02, size)
    X, Y = np.meshgrid(s, -s)

    def rot(x, y, z):
        # A fixed turn of the field, so that its tunnels are seen at an angle.
        a, b = .62, .48
        y, z = y * np.cos(a) - z * np.sin(a), y * np.sin(a) + z * np.cos(a)
        x, z = x * np.cos(b) + z * np.sin(b), -x * np.sin(b) + z * np.cos(b)
        return x * f, y * f, z * f

    def g(x, y, z):
        x, y, z = rot(x, y, z)
        return np.sin(x) * np.cos(y) + np.sin(y) * np.cos(z) + np.sin(z) * np.cos(x)

    r2 = X * X + Y * Y
    inside = r2 < 1
    half = np.sqrt(np.clip(1 - r2, 0, None))
    depth = np.full(X.shape, np.nan)
    prev, zprev = g(X, Y, half), half.copy()
    for k in range(1, steps + 1):
        z = half * (1 - 2 * k / steps)
        cur = g(X, Y, z)
        hit = inside & np.isnan(depth) & (prev * cur <= 0)
        depth = np.where(hit, zprev + (z - zprev) * prev / (prev - cur + 1e-12), depth)
        prev, zprev = cur, z
    found = ~np.isnan(depth)
    Z = np.where(found, depth, -2.0)
    pz = rot(X, Y, Z)[2]
    lines = 1 / (1 + ((np.abs(((pz / (TAU / 16)) % 1) - .5) - .5) * 16 / .9) ** 2)
    shade = np.where(found, .10 + .75 * lines, 0)
    px = size / 2.04
    gy, gx = np.gradient(Z)
    edge = np.clip((np.hypot(gx, gy) * px - 2.2) / 3, 0, 1)
    rim = np.exp(-((np.sqrt(r2) - 1) * px / 1.3) ** 2)
    img = np.clip(np.clip(shade + edge, 0, 1) * inside + .9 * rim, 0, 1)
    # Shaded, it would outshine the line drawings beside it.
    plt.imsave(out, .72 * img, cmap='gray', vmin=0, vmax=1)


def view(P, tilt, turn):
    x, y, z = P
    x, y = x * np.cos(turn) - y * np.sin(turn), x * np.sin(turn) + y * np.cos(turn)
    return x, y * np.cos(tilt) + z * np.sin(tilt)


def name(out, eta=0., rho=1.06, tilt=.42, step=.25):
    """«Имя», X = Re(exp(i eta) F(w)), drawn by its lines of curvature
    Re zeta = const and Im zeta = const, zeta = exp(i eta/2) w^(7/2)."""
    def X(w):
        F = (w ** 2 - w ** 12 / 6, -1j * (w ** 2 + w ** 12 / 6), 4 * w ** 7 / 7)
        return [np.real(np.exp(1j * eta) * c) for c in F]
    fig, ax = canvas(4.4, 4.4)
    R = rho ** 3.5
    for family in range(2):
        k = 0
        while k * step < R:
            b = k * step
            tau = np.sqrt(R * R - b * b) * np.linspace(-1, 1, 700)
            for m in range(7):
                if k:
                    r = (b * b + tau * tau) ** (1 / 7)
                    u = (2 / 7) * (np.arctan2(tau, b) + family * TAU / 4 - .5 * eta + TAU * m)
                else:
                    r = rho * np.sqrt(np.linspace(0, 1, 700))
                    u = np.full(700, (2 / 7) * ((family + 1) * TAU / 4 - .5 * eta + TAU * m))
                x, y = view(X(r * np.exp(1j * u)), tilt, .25)
                ax.plot(x, y, color='white', lw=.42 if k % 2 else .62, alpha=.9)
            k += 1
    u = np.linspace(0, TAU, 2400)
    x, y = view(X(rho * np.exp(1j * u)), tilt, .25)
    ax.plot(x, y, color='white', lw=1.0)
    ax.set_xlim(-2, 2)
    ax.set_ylim(-2, 2)
    fig.savefig(out, facecolor='black')
    plt.close(fig)


def seven(out, tilt=1.0, h=.36):
    """Seven turns: z = w^7 as the surface (Re w, Im w, h Im z)."""
    fig, ax = canvas(4.4, 4.4)
    th = np.linspace(0, TAU, 2400)
    radii = np.linspace(.42, 1.0, 30)
    for k, rho in enumerate(radii):
        x, y = view((rho * np.cos(th), rho * np.sin(th), h * rho ** 7 * np.sin(7 * th)), tilt, .12)
        ax.plot(x, y, color='white', lw=1.0 if k == len(radii) - 1 else .42 + .25 * (k % 5 == 4))
    rho = np.linspace(.42, 1.0, 200)
    for m in range(14):
        a = TAU * m / 14 + TAU / 28
        x, y = view((rho * np.cos(a), rho * np.sin(a), h * rho ** 7 * np.sin(7 * a)), tilt, .12)
        ax.plot(x, y, color='white', lw=.42, alpha=.8)
    ax.set_xlim(-1.08, 1.08)
    ax.set_ylim(-1.08, 1.08)
    fig.savefig(out, facecolor='black')
    plt.close(fig)


here = os.getcwd()
if not os.path.exists('page.tex'):
    sys.exit('Run this in the directory of page.tex')
with tempfile.TemporaryDirectory() as work:
    shutil.copy('page.tex', work)
    os.chdir(work)
    knots('knots.pdf')
    gyroid('gyroid.png')
    name('name.pdf')
    seven('seven.pdf')
    tex = subprocess.run(['pdflatex', '-interaction=nonstopmode', '-halt-on-error', 'page.tex'],
                         capture_output=True, text=True, errors='replace')
    if tex.returncode:
        sys.exit(tex.stdout[-1500:])
    # The page is 32 cm wide: 254 dots per inch give 3200 across.
    subprocess.run(['pdftoppm', '-gray', '-r', '254', '-singlefile', 'page.pdf', 'page'], check=True)
    if len(sys.argv) > 1:
        shutil.copy('page.pdf', os.path.join(here, sys.argv[1]))
    shutil.copy('page.pgm', os.path.join(here, 'page.pgm'))
    os.chdir(here)
