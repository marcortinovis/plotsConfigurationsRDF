#
# List of aliases to be "defined"
# This list will NOT be the actual "Alias" of RDataFrame (as useless)
# but "Define" of all this math will be performed
#
#
# muWP  = 'cut_Tight_HWWW_tthmva_80'
# eleWP = 'mvaFall17V2Iso_WP90_SS_tthmva_70'


eleWP='mvaFall17V2Iso_WP90_tthmva_70'
muWP='cut_Tight_HWWW_tthmva_80'




aliases['PromptGenLepMatch2l'] = {
    'expr': '(Lepton_promptgenmatched.size() > 0 ? Lepton_promptgenmatched[0] : 0.) * (Lepton_promptgenmatched.size() > 1 ? Lepton_promptgenmatched[0] : 0.)',
    'samples': mcALL
}




aliases['mumu'] = {
    'expr': '(Lepton_pdgId.size() > 0 ? Lepton_pdgId[0] : -99) * (Lepton_pdgId.size() > 1 ? Lepton_pdgId[1]: -99) == -13*13',
    'samples': ALL
}

aliases['ee'] = {
    'expr': '(Lepton_pdgId.size() > 0 ? Lepton_pdgId[0] : -99) * (Lepton_pdgId.size() > 1 ? Lepton_pdgId[1]: -99) == -11*11',
    'samples': ALL
}




# -------- lepton WP
aliases['LepWPCut'] = {
    'expr': 'LepCut2l__ele_'+eleWP+'__mu_'+muWP ,
    'samples': ALL
}



# ---------------------------- btagging (new)
#
# bWP_medium_deepB = '0.4168'
#

aliases['bVeto'] = {
    'expr' : 'ROOT::VecOps::Sum(Take(Jet_btagDeepB,CleanJet_jetIdx)[CleanJet_pt > 20 && abs(CleanJet_eta) < 2.5] > 0.4168) == 0',
    'samples': ALL
}

aliases['bReq'] = {
    'expr' : 'ROOT::VecOps::Sum(Take(Jet_btagDeepB,CleanJet_jetIdx)[CleanJet_pt > 20 && abs(CleanJet_eta) < 2.5] > 0.4168) >= 1',
    'samples': ALL
}

aliases['bVetoSF'] = {
    'expr' : 'ROOT::VecOps::Product(Take(Jet_btagSF_deepcsv_shape,CleanJet_jetIdx)[CleanJet_pt > 20 && abs(CleanJet_eta) < 2.5])',
    'samples': mcALL
}

aliases['bReqSF'] = {
    'expr' : 'ROOT::VecOps::Product(Take(Jet_btagSF_deepcsv_shape,CleanJet_jetIdx)[CleanJet_pt > 30 && abs(CleanJet_eta) < 2.5])',
    'samples': mcALL
}

aliases['btagSF'] = {
    'expr': 'bVeto*bVetoSF + bReq*bReqSF',
    'samples': mcALL
}





# --------------------------- PU weights
aliases['Jet_PUIDSF'] = {
  'expr' : 'ROOT::VecOps::Product(Jet_PUIDSF_loose[Jet_jetId>=2])',
  'samples': mcALL
}

aliases['Jet_PUIDSF_up'] = {
  'expr' : 'ROOT::VecOps::Product(Jet_PUIDSF_loose_up[Jet_jetId>=2])',
  'samples': mcALL
}

aliases['Jet_PUIDSF_down'] = {
  'expr' : 'ROOT::VecOps::Product(Jet_PUIDSF_loose_down[Jet_jetId>=2])',
  'samples': mcALL
}



aliases['LepWPSF'] = {
    'expr': 'LepSF2l__ele_'+eleWP+'__mu_'+muWP,
    'samples': mcALL
}


# see:
# https://github.com/latinos/LatinoAnalysis/blob/master/NanoGardener/python/data/formulasToAdd_MC_2018.py
#


# variations
aliases['SFweightEleUp'] = {
    'expr': 'LepSF2l__ele_'+eleWP+'__Up',
    'samples': mcALL
}
aliases['SFweightEleDown'] = {
    'expr': 'LepSF2l__ele_'+eleWP+'__Do',
    'samples': mcALL
}
aliases['SFweightMuUp'] = {
    'expr': 'LepSF2l__mu_'+muWP+'__Up',
    'samples': mcALL
}
aliases['SFweightMuDown'] = {
    'expr': 'LepSF2l__mu_'+muWP+'__Do',
    'samples': mcALL
}




aliases['Top_pTrw'] = {
  'expr': '(topGenPt * antitopGenPt > 0.) * (TMath::Sqrt(TMath::Exp(0.0615 - 0.0005 * topGenPt) * TMath::Exp(0.0615 - 0.0005 * antitopGenPt))) + (topGenPt * antitopGenPt <= 0.)',
  'samples': ['top']
}





#
# examples for morphing on the fly
#

#
# With redefinition of variable, this variable is NOT varied by the nuisances,
# unless explicitly mentioned.
# E.g. scale up/down will not affect this variable as it has been morphed
# If you want to change the variable and propagate also in vary,
# that is if you want to perform the morphing also in the varied version of the variable
# the solution is "define" a new variable and use that one
#
# If in this last case you want to morph only MC and not data,
# you need to define a morphing function that will deal with unity in case of data
# E.g. using "LS" as a flag for data or run-number or other things ...
# Be creative!
#

aliases['mll'] = {
  'external' : "code/morphmll.c",
  'variables': ["mll"],
  'function' : 'new_mass',
  'type'     : 'redefine',    # this would use "redefine", for example for morphing
  'samples': mcALL
}



aliases['pt1'] = {
  'expr': '0.9f*CleanJet_pt[0]',  # 0.9f and not 0.9 because I want the result float and not double (nanoaod has mostly float)
  'type'     : 'redefine',    # this would use "redefine", for example for morphing
  'samples': mcALL
}





#
# external defined variable: c++ code
#

aliases['myVariableMll'] = {
  'external' : "code/mymll.c",
  'variables': ["Lepton_pt[0]", "Lepton_eta[0]", "Lepton_phi[0]", "Lepton_pt[1]", "Lepton_eta[1]", "Lepton_phi[1]"],
  'function' : 'calculate_mass',
  'samples': mcALL
}



#
# if some variables are not defined but they are needed as inputs of the TMVA, define them!
#

aliases['ptj1'] = {
    'expr': 'CleanJet_pt.size() > 0 ? CleanJet_pt[0] : -9999.',
    'samples' : ALL
}

aliases['njet'] = {
    'expr': 'Sum(CleanJet_pt>30)',
    'samples' : ALL
}

aliases['myVariableBDT'] = {
  'variables': ["pt1", "ptj1", "mll", "njet"],
  'function' : 'TMVA',
  'xmlfile'  : 'code/TMVAClassification_BDTG.weights.xml',
  'samples': ALL
}


















