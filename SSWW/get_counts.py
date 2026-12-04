#!/usr/bin/env python3
"""
Check the underflow (UF) / overflow (OF) bins of the nominal histograms
(histo_<sample>, no nuisance suffix) in the "events" folders of every
root_file_joined.root found in <current dir>/*/rootFile/<TAG>/
(the * is one folder: the year).

  * only the histograms listed in SAMPLES are inspected
  * the numbers of ALL inspected histograms are saved in a CSV
  * the same numbers are saved in one CSV per year, plus Run3.csv with the sum
    over all the years, in the folder flow_bins_<tag>/
  * polarization_summary.csv (same folder): the events of the three polarization
    samples in each region, for each year and for Run3
  * polarization_Run3.csv (same folder): the same, for Run3 only
  * summary_Run3.csv (same folder): the Run3 yield of the three polarization
    samples (on top) and of each background sample (rows) in each region
    (columns), plus a last row with the sum of the background samples
  * any non-zero UF or OF is reported as an ERROR and the exit code is 1

Usage (from the folder that contains the year subfolders):
    ./check_flow_bins.py
    ./check_flow_bins.py --verbose
    ./check_flow_bins.py --tag 261125_2230 --out flow_bins.csv --outdir flow_bins --eps 1e-9
"""

import argparse
import csv
import os
import sys
import glob

import ROOT

ROOT.gROOT.SetBatch(True)

# -----------------------------------------------------------------------
#  Hardcoded configuration
# -----------------------------------------------------------------------

# The <sample> part of histo_<sample>. EDIT ME.
# Only the histograms called exactly "histo_<sample>" are inspected, so
# histo_<sample>_<nuisance>Up/Down are never touched. If you use subsamples,
# their histograms are histo_<sample>_<subname>: add "<sample>_<subname>" here.
SAMPLES = [
    'DY',
    'top',
    'tVx',
    'ggWW',
    'WZJJ_EWK',
    'WZJJ_QCD',
    'WZJJ_Int',
    'ZZ',
    'WW_DPS',
    'Zg',
    'Wg',
    'ZgS',
    'WgS',
    'WZSJJ_EWK',
    'WZSJJ_QCD',
    'VVV',
    'ggH_hww',
    'qqH_hww',
    'higgs',
    'OSWW',
    # 'VBS_SSWW', # NO
    'VBS_SSWW_WWCM_LL',
    'VBS_SSWW_WWCM_TL',
    'VBS_SSWW_WWCM_TT',
    'WW_EWK',
    'WW_QCD',
    'WW_Int',
    'DATA',
    'Fake',
]

TAG        = "261125_1430"                 # the .../rootFile/<TAG>/ folder
FILE_NAME  = "root_file_joined.root"
DIR_NAME   = "rootFile"
FOLDER_VAR = "events"                      # the variable folder to inspect

CSV_COLUMNS = ["file", "year", "folder", "sample", "histogram", "nbins", "entries",
               "underflow", "overflow", "in_range", "total", "status"]

# per-year CSVs: the year is the file name, so it is not repeated as a column
YEAR_COLUMNS  = ["folder", "sample", "histogram", "nbins", "entries",
                 "underflow", "overflow", "in_range", "total", "status"]
RUN3_COLUMNS  = ["folder", "sample", "histogram", "nbins", "n_years", "entries",
                 "underflow", "overflow", "in_range", "total", "status"]
SUM_COLUMNS   = ["entries", "underflow", "overflow", "in_range", "total"]
RUN3_NAME     = "Run3"

# The three polarization samples: label -> sample name (must be in SAMPLES)
POL_SAMPLES = {"LL": "VBS_SSWW_WWCM_LL",
               "TL": "VBS_SSWW_WWCM_TL",
               "TT": "VBS_SSWW_WWCM_TT"}
POL_COLUMNS = (["year", "region"]
               + [f"yield_{p}" for p in POL_SAMPLES]
               + [f"entries_{p}" for p in POL_SAMPLES])

# Background = everything in SAMPLES except the data and the polarization (signal)
# samples. EDIT ME if a sample listed here is not a background, or would double
# count another one.
NOT_BACKGROUND     = ["DATA"] + list(POL_SAMPLES.values()) + ['WW_EWK']
BACKGROUND_SAMPLES = [s for s in SAMPLES if s not in NOT_BACKGROUND]
BKG_TOTAL_LABEL = "Total background"   # last row of summary_Run3.csv


# -----------------------------------------------------------------------
#  Finding things
# -----------------------------------------------------------------------

def find_input_files(top, tag, file_name):
    """<top>/<one folder>/rootFile/<tag>/<file_name>, and nothing deeper.

    A plain glob: only the first-level folders of <top> are listed and nothing
    is walked recursively, so it stays fast on a big tree. Symlinks are followed.
    """
    pattern = os.path.join(top, "*", DIR_NAME, tag, file_name)
    return sorted(glob.glob(pattern))


def year_of(path_file):
    """<top>/<year>/rootFile/<tag>/<file>  ->  <year>"""
    return os.path.basename(os.path.dirname(os.path.dirname(os.path.dirname(path_file))))


def find_dirs(directory, name, path=""):
    """Yield (path, TDirectory) for every sub-directory called `name`, at any depth."""
    seen = set()
    for key in directory.GetListOfKeys():
        if not key.IsFolder():
            continue
        key_name = key.GetName()
        if key_name in seen:          # several cycles of the same directory
            continue
        seen.add(key_name)
        sub = key.ReadObj()
        sub_path = f"{path}/{key_name}" if path else key_name
        if key_name == name:
            yield sub_path, sub
        else:
            yield from find_dirs(sub, name, sub_path)


# -----------------------------------------------------------------------
#  Per-year CSVs
# -----------------------------------------------------------------------

def build_run3(rows):
    """Sum the rows of all the years, per (folder, sample).

    n_years says how many years contributed, so a sample missing in one year
    shows up. The status is ERROR as soon as one year is in ERROR: summing could
    otherwise hide an UF in one year behind an opposite-sign one in another.
    """
    summed = {}
    for r in rows:
        key = (r["folder"], r["sample"])
        s = summed.get(key)
        if s is None:
            s = summed[key] = {"folder": r["folder"], "sample": r["sample"],
                               "histogram": r["histogram"], "nbins": r["nbins"],
                               "n_years": 0, "status": "OK",
                               **{c: 0.0 for c in SUM_COLUMNS}}
        elif s["nbins"] != r["nbins"]:
            s["nbins"] = "mixed"
        for c in SUM_COLUMNS:
            s[c] += r[c]
        s["n_years"] += 1
        if r["status"] == "ERROR":
            s["status"] = "ERROR"
    return list(summed.values())


def region_of(folder):
    """SR/events -> SR"""
    suffix = "/" + FOLDER_VAR
    return folder[:-len(suffix)] if folder.endswith(suffix) else folder


def build_pol_summary(rows):
    """Events of the polarization samples: one row per (year or Run3, region).

    yield_*   : sum of the weights, under/overflow included (the `total` column)
    entries_* : raw number of MC events
    A polarization sample absent from a region/year leaves its cells empty
    rather than 0, so a missing histogram cannot pass for a zero yield.
    """
    label_of = {sample: label for label, sample in POL_SAMPLES.items()}
    out = []

    def add(period, source):
        by_region = {}
        for r in source:
            label = label_of.get(r["sample"])
            if label is None:
                continue
            region = region_of(r["folder"])
            row = by_region.setdefault(region, {"year": period, "region": region,
                                                **{c: "" for c in POL_COLUMNS[2:]}})
            row[f"yield_{label}"]   = r["total"]
            row[f"entries_{label}"] = r["entries"]
        out.extend(by_region.values())

    for year in sorted({r["year"] for r in rows}):
        add(year, [r for r in rows if r["year"] == year])
    add(RUN3_NAME, build_run3(rows))
    return out


def build_summary_run3(rows):
    """Run3 yield of the polarization samples (on top) and of every background
    sample: samples on the rows, regions on the columns, and a last row with the
    sum of the background samples (the polarization samples are not in it).
    Returns (columns, rows).

    The yield is the sum of the weights, under/overflow included. A sample with
    no histogram in a region leaves that cell empty (not 0); the last row then
    sums what is there.
    """
    pol_samples = list(POL_SAMPLES.values())
    listed = pol_samples + BACKGROUND_SAMPLES

    regions, yields = [], {}
    for r in build_run3(rows):
        if r["sample"] not in listed:
            continue
        region = region_of(r["folder"])
        if region not in regions:
            regions.append(region)
        yields[(r["sample"], region)] = r["total"]

    table = []
    for sample in listed:
        table.append({"sample": sample,
                      **{reg: yields.get((sample, reg), "") for reg in regions}})
    table.append({"sample": BKG_TOTAL_LABEL,
                  **{reg: sum(yields.get((s, reg), 0.0) for s in BACKGROUND_SAMPLES)
                     for reg in regions}})
    return ["sample"] + regions, table


def write_csvs(rows, outdir):
    """<outdir>/<year>.csv for every year, <outdir>/Run3.csv = the sum over the years,
    <outdir>/polarization_summary.csv, and the two Run3-only summaries
    (polarization_Run3.csv, summary_Run3.csv)."""
    os.makedirs(outdir, exist_ok=True)

    def dump(name, columns, data):
        with open(os.path.join(outdir, name + ".csv"), "w", newline="") as fh:
            w = csv.DictWriter(fh, fieldnames=columns, extrasaction="ignore")
            w.writeheader()
            w.writerows(data)

    for year in sorted({r["year"] for r in rows}):
        dump(year, YEAR_COLUMNS, [r for r in rows if r["year"] == year])
    dump(RUN3_NAME, RUN3_COLUMNS, build_run3(rows))
    pol = build_pol_summary(rows)
    dump("polarization_summary", POL_COLUMNS, pol)
    dump("polarization_Run3", POL_COLUMNS[1:], [r for r in pol if r["year"] == RUN3_NAME])
    summary_columns, summary_rows = build_summary_run3(rows)
    dump("summary_Run3", summary_columns, summary_rows)


# -----------------------------------------------------------------------
#  Main
# -----------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dir", default=".",
                    help="where to start looking (default: current directory)")
    ap.add_argument("--tag", default=TAG, help=f"rootFile subfolder (default: {TAG})")
    ap.add_argument("--out", default=None,
                    help="CSV with the numbers of all inspected histograms "
                         "(default: flow_bins_<tag>.csv)")
    ap.add_argument("--outdir", default=None,
                    help="folder for the per-year CSVs + Run3.csv "
                         "(default: flow_bins_<tag>)")
    ap.add_argument("--eps", type=float, default=0.0,
                    help="a UF/OF bin is an error when |value| > eps (default 0)")
    ap.add_argument("--verbose", action="store_true",
                    help="also print the UF/OF values of the histograms that are fine")
    args = ap.parse_args()

    out_csv  = args.out  or f"flow_bins_{args.tag}.csv"
    out_dir  = args.outdir or f"flow_bins_{args.tag}"

    files = find_input_files(args.dir, args.tag, FILE_NAME)
    if not files:
        sys.exit(f"ERROR: no {DIR_NAME}/{args.tag}/{FILE_NAME} found below "
                 f"{os.path.abspath(args.dir)}")
    print(f"Found {len(files)} file(s):")
    for p in files:
        print(f"  {p}")

    for p in POL_SAMPLES.values():
        if p not in SAMPLES:
            print(f"WARNING: polarization sample {p} is not in SAMPLES, "
                  f"its columns will be empty.", file=sys.stderr)

    print(f"Background samples ({len(BACKGROUND_SAMPLES)}): "
          + ", ".join(BACKGROUND_SAMPLES))

    rows, errors, warnings = [], [], []

    for path_file in files:
        year = year_of(path_file)
        f = ROOT.TFile.Open(path_file)
        if not f or f.IsZombie():
            errors.append(f"{path_file}: cannot open")
            print(f"ERROR: {path_file}: cannot open", file=sys.stderr)
            continue

        folders = list(find_dirs(f, FOLDER_VAR))
        if not folders:
            errors.append(f"{path_file}: no '{FOLDER_VAR}' folder")
            print(f"ERROR: {path_file}: no '{FOLDER_VAR}' folder", file=sys.stderr)

        for folder, directory in folders:
            for sample in SAMPLES:
                name = f"histo_{sample}"
                h = directory.Get(name)          # highest cycle
                if not h:
                    warnings.append(f"{path_file}: {folder}/{name} not found")
                    continue
                if not h.InheritsFrom("TH1") or h.GetDimension() != 1:
                    warnings.append(f"{path_file}: {folder}/{name} is not a TH1, skipped")
                    continue

                nb     = h.GetNbinsX()
                under  = h.GetBinContent(0)
                over   = h.GetBinContent(nb + 1)
                inside = h.Integral(1, nb)

                # `not (abs(x) <= eps)` so that a NaN is an error too
                uf_bad = not (abs(under) <= args.eps)
                of_bad = not (abs(over)  <= args.eps)
                status = "ERROR" if (uf_bad or of_bad) else "OK"

                rows.append({"file": path_file, "year": year, "folder": folder,
                             "sample": sample, "histogram": name,
                             "nbins": nb, "entries": h.GetEntries(),
                             "underflow": under, "overflow": over,
                             "in_range": inside, "total": inside + under + over,
                             "status": status})

                if status == "ERROR":
                    bad = []
                    if uf_bad:
                        bad.append(f"underflow = {under:.6g}")
                    if of_bad:
                        bad.append(f"overflow = {over:.6g}")
                    msg = f"{path_file}: {folder}/{name}: " + ", ".join(bad)
                    errors.append(msg)
                    print(f"ERROR: {msg}", file=sys.stderr)
                elif args.verbose:
                    print(f"ok:    {year}/{folder}/{name}: "
                          f"underflow = {under:.6g}, overflow = {over:.6g}")
        f.Close()

    # the CSVs are written even when there are errors
    with open(out_csv, "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=CSV_COLUMNS)
        w.writeheader()
        w.writerows(rows)

    if rows:
        write_csvs(rows, out_dir)

    for w_msg in warnings:
        print(f"WARNING: {w_msg}", file=sys.stderr)

    print(f"\n{len(rows)} histograms inspected in {len(files)} file(s); "
          f"numbers saved in {out_csv}")
    if rows:
        print(f"One CSV per year + {RUN3_NAME}.csv + polarization_summary.csv + "
              f"polarization_Run3.csv + summary_Run3.csv saved in {out_dir}/")
    if warnings:
        print(f"WARNING: {len(warnings)} expected histogram(s) missing or skipped.",
              file=sys.stderr)
        for w in warnings:
            print(w)
    if errors:
        print(f"ERROR: {len(errors)} problem(s): underflow/overflow found "
              f"or files unreadable.", file=sys.stderr)
        sys.exit(1)
    print("OK: no underflow or overflow found.")


if __name__ == "__main__":
    main()