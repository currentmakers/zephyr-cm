import math, sys
# Half-wave rectifier: AC source (Rs) -> diode (Vf + Rd) -> C -> constant-power load (switching regulators).
def sim(vac, C, P, f=50.0, Rs=0.5, Vf=0.6, Rd=0.05, cycles=40, dt=2e-6):
    v = vac*math.sqrt(2) - Vf
    t = 0.0; vmin = 1e9; vmax = 0; i2 = 0.0; n = 0; idc = 0.0; ipk = 0
    T = 1/f
    while t < cycles*T:
        vs = vac*math.sqrt(2)*math.sin(2*math.pi*f*t)
        id_ = max(0.0, (vs - Vf - v)/(Rs+Rd))
        il = P/max(v, 1.0)
        ic = id_ - il
        v += ic*dt/C
        if t > (cycles-10)*T:
            vmin = min(vmin, v); vmax = max(vmax, v); i2 += ic*ic; idc += il; n += 1; ipk = max(ipk, id_)
        t += dt
    return vmin, vmax, math.sqrt(i2/n), idc/n, ipk

def need_C(vac, P, vfloor, f=50.0):
    lo, hi = 1e-5, 0.2
    if sim(vac, hi, P, f)[0] < vfloor: return None
    for _ in range(40):
        mid = math.sqrt(lo*hi)
        if sim(vac, mid, P, f)[0] >= vfloor: hi = mid
        else: lo = mid
    return hi

P = float(sys.argv[1]); vfloor = float(sys.argv[2])
print(f"P={P} W constant, Vin floor={vfloor} V, Rs=0.5 ohm, diode 0.6 V")
print("VAC(actual)  f   C_needed   trough  peak   Icap_rms  Iload_avg  Idiode_pk")
for vac in (8.1, 9.0, 10.8, 12.0, 16.2, 18.0, 21.6, 24.0):
    for f in (50, 60):
        C = need_C(vac, P, vfloor, f)
        if C is None: print(f"{vac:5.1f}     {f}   impossible"); continue
        vmin, vmax, irms, il, ipk = sim(vac, C, P, f)
        print(f"{vac:5.1f}      {f}  {C*1e6:8.0f}uF  {vmin:5.1f}  {vmax:5.1f}   {irms:5.2f} A    {il:5.2f} A    {ipk:5.1f} A")
print()
print("Rev B as built (880 uF):")
for vac in (21.6, 24.0, 26.4):
    vmin, vmax, irms, il, ipk = sim(vac, 880e-6, P)
    print(f"  {vac:5.1f} VAC 50Hz: trough {vmin:5.1f} V, peak {vmax:5.1f} V, ripple {vmax-vmin:4.1f} Vpp, Icap_rms {irms:4.2f} A")
