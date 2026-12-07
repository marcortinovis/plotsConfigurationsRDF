import os 
import uproot
import pandas as pd

samples_keys = [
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
    'VBS_SSWW',
    'VBS_SSWW_WWCM_LL',
    'VBS_SSWW_WWCM_TL',
    'VBS_SSWW_WWCM_TT',
    'WW_EWK',
    'WW_QCD',
    'WW_Int',
    'DATA',
    'Fake',
]

cuts_keys = [
    'WW_SR',
    'WW_SR_nojjcut',
    'WZ_SR',
    'nonprompt_CR',
    'WZb_CR',
    'WW_VR_bveto',
    'WW_VR_btag',
    'WZ_VR_bveto',
    'WZ_VR_btag',
    'ZZ_VR'
]


print(samples_keys)

rootFolder = '/afs/cern.ch/user/m/mcortino/private/ANALYSIS/plotsConfigurationsRDF/SSWW/2024/rootFile/261120_1100'
rootFiles = os.listdir(rootFolder)

rootDict = {key: [] for key in samples_keys}
for rootFile in rootFiles:
    matches = [key for key in samples_keys if f'_{key}_' in rootFile]
    if matches:
        best = max(matches, key=len)   # longest key wins
        rootDict[best].append(rootFile)

counts = {}
for sample in samples_keys:
    counts[sample] = {cut: 0 for cut in cuts_keys}
    files = {r: uproot.open(rootFolder+'/'+r) for r in rootDict[sample]}
    for n, f in files.items():
        fks = f.keys(filter_name="*events/*")
        if set(k.split('/')[0] for k in fks) != set(cuts_keys):
            raise ValueError('cuts found not matching the expected ones')
        for fk in fks:
            c, e = f[fk].to_numpy()
            if len(c)!=1:
                raise ValueError('counts expected to be a length 1 list')
            counts[sample][fk.split('/')[0]] += c[0]

df = pd.DataFrame.from_dict(counts, orient="index")
df.to_csv('counts.csv')