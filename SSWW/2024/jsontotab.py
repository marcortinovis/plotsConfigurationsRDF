import json

with open("impacts.json") as f:
    d = json.load(f)

poi = d["POIs"][0]["name"]            # usually "r"
r_lo, r_mid, r_hi = d["POIs"][0]["fit"]
print(f"{poi} = {r_mid:.3f}  -{r_mid - r_lo:.3f} / +{r_hi - r_mid:.3f}\n")

rows = []
for p in d["params"]:
    pre_lo, pre_mid, pre_hi = p["prefit"]
    fit_lo, fit_mid, fit_hi = p["fit"]
    up, nom, down = p[poi][2], p[poi][1], p[poi][0]
    rows.append((p["name"],
                 fit_mid,                                   # postfit value
                 (fit_hi - fit_lo) / (pre_hi - pre_lo),     # constraint
                 up - nom, down - nom,                      # impacts
                 p["impact_" + poi]))

rows.sort(key=lambda x: -abs(x[5]))
print(f"{'nuisance':40s} {'postfit':>8s} {'constr.':>8s} {'+1σ':>8s} {'-1σ':>8s} {'impact':>8s}")
for n, v, c, u, dn, imp in rows:
    print(f"{n:40s} {v:8.3f} {c:8.3f} {u:8.3f} {dn:8.3f} {imp:8.3f}")