
#include "library_utils.h"
#include "ROOT/RDataFrame.hxx"
#include "ROOT/RDFHelpers.hxx"
#include "ROOT/RVec.hxx"
#include <iostream>
#include <algorithm>
#include "TFile.h"
#include "TH1D.h"
#include "TDirectory.h"
#include "TChain.h"
#include <map>
#include <vector>
#include <string>
#include <typeinfo>
#include <regex>
#include "TMVA/RReader.hxx"
#include "TMVA/RInferenceUtils.hxx"




#include <cmath>
float new_mass(float mll) {
  return 1.1 * mll;
}




#include <cmath>
float calculate_mass(float pt1, float eta1, float phi1, float pt2, float eta2, float phi2) {
  return std::sqrt(2 * pt1 * pt2 * (std::cosh(eta1 - eta2) - std::cos(phi1-phi2)));
}









int main() {
    ROOT::DisableImplicitMT();

    //  Nominal input files
    auto* nominal = new TChain("Events");
    nominal->Add("root://eoscms.cern.ch//eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9/nanoLatino_DYJetsToLL_M-10to50_NLO__part0.root");
    nominal->Add("root://eoscms.cern.ch//eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9/nanoLatino_DYJetsToLL_M-10to50_NLO__part1.root");
    nominal->Add("root://eoscms.cern.ch//eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9/nanoLatino_DYJetsToLL_M-10to50_NLO__part2.root");
    
    auto nominalBranches = getBranchNames(nominal);

//  Variations input files (if any)
    auto* friend_JERup = new TChain("Events");
    auto* friend_JERdo = new TChain("Events");
    friend_JERup->Add("/eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9__JERup_suffix/nanoLatino_DYJetsToLL_M-10to50_NLO__part0.root");
    friend_JERdo->Add("/eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9__JERdo_suffix/nanoLatino_DYJetsToLL_M-10to50_NLO__part0.root");
    friend_JERup->Add("/eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9__JERup_suffix/nanoLatino_DYJetsToLL_M-10to50_NLO__part1.root");
    friend_JERdo->Add("/eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9__JERdo_suffix/nanoLatino_DYJetsToLL_M-10to50_NLO__part1.root");
    friend_JERup->Add("/eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9__JERup_suffix/nanoLatino_DYJetsToLL_M-10to50_NLO__part2.root");
    friend_JERdo->Add("/eos/cms/store/group/phys_higgs/cmshww/amassiro/HWWNano/Summer20UL18_106x_nAODv9_Full2018v9/MCl1loose2018v9__MCCorr2018v9NoJERInHorn__l2tightOR2018v9__JERdo_suffix/nanoLatino_DYJetsToLL_M-10to50_NLO__part2.root");
    nominal->AddFriend(friend_JERup, "JERup");
    nominal->AddFriend(friend_JERdo, "JERdo");
    auto varBranches_JERup = getBranchNames(friend_JERup);
    auto varBranches_JERdo = getBranchNames(friend_JERdo);
    ROOT::RDataFrame base_df(*nominal);
    auto varied_df = ROOT::RDF::RNode(base_df);


    std::map<std::string, std::vector<ROOT::RDF::RResultPtr<TH1D>>> hist_map_1D;
    std::map<std::string, std::vector<ROOT::RDF::RResultPtr<TH2D>>> hist_map_2D;

    
    int suffix_size = 0;
    std::vector<std::string> columns_redefined = {"mll", "pt1"};
    suffix_size = 6;
    for (const auto& branch : varBranches_JERup) {
      if (int(branch.size()) >= (suffix_size-1) && branch.compare(branch.size() - (suffix_size-1), (suffix_size-1), "JERup") == 0 ) {
        std::string nomCol = branch.substr(0, branch.size() - suffix_size);
        if (std::find(nominalBranches.begin(), nominalBranches.end(), nomCol) != nominalBranches.end()
            && std::find(columns_redefined.begin(), columns_redefined.end(), nomCol) == columns_redefined.end()) {
          std::string col_type = varied_df.GetColumnType(nomCol);
          std::string expression = (col_type.find("RVec") != std::string::npos)
            ? ("ROOT::RVec<" + col_type + ">{" + branch + "}")
            : ("ROOT::RVec<" + col_type + ">{static_cast<" + col_type + ">(" + branch + ")}");
          varied_df = varied_df.Vary(nomCol, expression, {"Up"}, "CMS_res_j_2018");
        };
      };
    };

    suffix_size = 6;
    for (const auto& branch : varBranches_JERdo) {
      if (int(branch.size()) >= (suffix_size-1) && branch.compare(branch.size() - (suffix_size-1), (suffix_size-1), "JERdo") == 0 ) {
        std::string nomCol = branch.substr(0, branch.size() - suffix_size);
        if (std::find(nominalBranches.begin(), nominalBranches.end(), nomCol) != nominalBranches.end()
            && std::find(columns_redefined.begin(), columns_redefined.end(), nomCol) == columns_redefined.end()) {
          std::string col_type = varied_df.GetColumnType(nomCol);
          std::string expression = (col_type.find("RVec") != std::string::npos)
            ? ("ROOT::RVec<" + col_type + ">{" + branch + "}")
            : ("ROOT::RVec<" + col_type + ">{static_cast<" + col_type + ">(" + branch + ")}");
          varied_df = varied_df.Vary(nomCol, expression, {"Down"}, "CMS_res_j_2018");
        };
      };
    };



    

    //  aliases and functions (in aliases.py order)
    varied_df = SafeDefine(varied_df, "PromptGenLepMatch2l", "(Lepton_promptgenmatched.size() > 0 ? Lepton_promptgenmatched[0] : 0.) * (Lepton_promptgenmatched.size() > 1 ? Lepton_promptgenmatched[0] : 0.)");
    varied_df = SafeDefine(varied_df, "mumu", "(Lepton_pdgId.size() > 0 ? Lepton_pdgId[0] : -99) * (Lepton_pdgId.size() > 1 ? Lepton_pdgId[1]: -99) == -13*13");
    varied_df = SafeDefine(varied_df, "ee", "(Lepton_pdgId.size() > 0 ? Lepton_pdgId[0] : -99) * (Lepton_pdgId.size() > 1 ? Lepton_pdgId[1]: -99) == -11*11");
    varied_df = SafeDefine(varied_df, "LepWPCut", "LepCut2l__ele_mvaFall17V2Iso_WP90_tthmva_70__mu_cut_Tight_HWWW_tthmva_80");
    varied_df = SafeDefine(varied_df, "bVeto", "ROOT::VecOps::Sum(Take(Jet_btagDeepB,CleanJet_jetIdx)[CleanJet_pt > 20 && abs(CleanJet_eta) < 2.5] > 0.4168) == 0");
    varied_df = SafeDefine(varied_df, "bReq", "ROOT::VecOps::Sum(Take(Jet_btagDeepB,CleanJet_jetIdx)[CleanJet_pt > 20 && abs(CleanJet_eta) < 2.5] > 0.4168) >= 1");
    varied_df = SafeDefine(varied_df, "bVetoSF", "ROOT::VecOps::Product(Take(Jet_btagSF_deepcsv_shape,CleanJet_jetIdx)[CleanJet_pt > 20 && abs(CleanJet_eta) < 2.5])");
    varied_df = SafeDefine(varied_df, "bReqSF", "ROOT::VecOps::Product(Take(Jet_btagSF_deepcsv_shape,CleanJet_jetIdx)[CleanJet_pt > 30 && abs(CleanJet_eta) < 2.5])");
    varied_df = SafeDefine(varied_df, "btagSF", "bVeto*bVetoSF + bReq*bReqSF");
    varied_df = SafeDefine(varied_df, "Jet_PUIDSF", "ROOT::VecOps::Product(Jet_PUIDSF_loose[Jet_jetId>=2])");
    varied_df = SafeDefine(varied_df, "Jet_PUIDSF_up", "ROOT::VecOps::Product(Jet_PUIDSF_loose_up[Jet_jetId>=2])");
    varied_df = SafeDefine(varied_df, "Jet_PUIDSF_down", "ROOT::VecOps::Product(Jet_PUIDSF_loose_down[Jet_jetId>=2])");
    varied_df = SafeDefine(varied_df, "LepWPSF", "LepSF2l__ele_mvaFall17V2Iso_WP90_tthmva_70__mu_cut_Tight_HWWW_tthmva_80");
    varied_df = SafeDefine(varied_df, "SFweightEleUp", "LepSF2l__ele_mvaFall17V2Iso_WP90_tthmva_70__Up");
    varied_df = SafeDefine(varied_df, "SFweightEleDown", "LepSF2l__ele_mvaFall17V2Iso_WP90_tthmva_70__Do");
    varied_df = SafeDefine(varied_df, "SFweightMuUp", "LepSF2l__mu_cut_Tight_HWWW_tthmva_80__Up");
    varied_df = SafeDefine(varied_df, "SFweightMuDown", "LepSF2l__mu_cut_Tight_HWWW_tthmva_80__Do");
    varied_df = varied_df
                     .Define("_var_mll_0", "mll");

    varied_df = varied_df.Redefine("mll", new_mass, { "_var_mll_0" } );

    varied_df = SafeRedefine(varied_df, "pt1", "0.9f*CleanJet_pt[0]");
    varied_df = varied_df
                     .Define("_var_myVariableMll_0", "Lepton_pt[0]")
                     .Define("_var_myVariableMll_1", "Lepton_eta[0]")
                     .Define("_var_myVariableMll_2", "Lepton_phi[0]")
                     .Define("_var_myVariableMll_3", "Lepton_pt[1]")
                     .Define("_var_myVariableMll_4", "Lepton_eta[1]")
                     .Define("_var_myVariableMll_5", "Lepton_phi[1]");

    varied_df = varied_df.Define("myVariableMll", calculate_mass, { "_var_myVariableMll_0", "_var_myVariableMll_1", "_var_myVariableMll_2", "_var_myVariableMll_3", "_var_myVariableMll_4", "_var_myVariableMll_5" } );

    varied_df = SafeDefine(varied_df, "ptj1", "CleanJet_pt.size() > 0 ? CleanJet_pt[0] : -9999.");
    varied_df = SafeDefine(varied_df, "njet", "Sum(CleanJet_pt>30)");
    varied_df = varied_df
                     .Define("_var_myVariableBDT_0_f", "(float)pt1")
                     .Define("_var_myVariableBDT_1_f", "(float)ptj1")
                     .Define("_var_myVariableBDT_2_f", "(float)mll")
                     .Define("_var_myVariableBDT_3_f", "(float)njet");

    TMVA::Experimental::RReader my_model_myVariableBDT("/afs/cern.ch/work/a/amassiro/Latinos/Framework/Development/plotsConfigurationsRDF/WW/2018/code/TMVAClassification_BDTG.weights.xml");
    varied_df = varied_df.Define("myVariableBDT",
                 TMVA::Experimental::Compute<4, float>(my_model_myVariableBDT),
                 { "_var_myVariableBDT_0_f", "_var_myVariableBDT_1_f", "_var_myVariableBDT_2_f", "_var_myVariableBDT_3_f" });



    //  weights needed
    varied_df = SafeDefine(varied_df, "my_sample_weight", "static_cast<double>((XSWeight * SFweight2l * LepWPCut * LepWPSF * Jet_PUIDSF * btagSF * METFilter_MC * PromptGenLepMatch2l) * 59.83)");


    //  Register the variations
    varied_df = varied_df.Vary("my_sample_weight", "ROOT::RVecD{(my_sample_weight) * (TriggerSFWeight_2l_u/TriggerSFWeight_2l),(my_sample_weight) * (TriggerSFWeight_2l_d/TriggerSFWeight_2l)}", {"Up", "Down"}, "CMS_eff_hwwtrigger_2018");
    varied_df = varied_df.Vary("my_sample_weight", "ROOT::RVecD{(my_sample_weight) * (SFweightEleUp),(my_sample_weight) * (SFweightEleDown)}", {"Up", "Down"}, "CMS_eff_e_2018");
    varied_df = varied_df.Vary("my_sample_weight", "ROOT::RVecD{(my_sample_weight) * (SFweightMuUp),(my_sample_weight) * (SFweightMuDown)}", {"Up", "Down"}, "CMS_eff_m_2018");
    varied_df = varied_df.Vary("my_sample_weight", "ROOT::RVecD{(my_sample_weight) * (Jet_PUIDSF_up/Jet_PUIDSF),(my_sample_weight) * (Jet_PUIDSF_down/Jet_PUIDSF)}", {"Up", "Down"}, "CMS_PUID_2018");


    //  Initial ...
    auto current_node = ROOT::RDF::RNode(varied_df);


    //  Define variables
    current_node = SafeDefine(current_node, "events", "1");
    current_node = SafeDefine(current_node, "ptj1", "CleanJet_pt.size() > 0 ? CleanJet_pt[0] : -9999.");
    current_node = SafeDefine(current_node, "pt1", "pt1");
    current_node = SafeDefine(current_node, "mll", "mll");
    current_node = current_node.Filter("  (Lepton_pdgId.size() > 0 ? Lepton_pt[0]: -99) > 25            && (Lepton_pdgId.size() > 1 ? Lepton_pt[1]: -99) > 10            && abs(Lepton_pdgId.size() > 0 ? Lepton_eta[0]: -99) < 2.5            && abs(Lepton_pdgId.size() > 1 ? Lepton_eta[1]: -99) < 2.5 ", "supercut");
    auto node_lowmll_ee = current_node.Filter("mll>40 && mll<120 && ee", "lowmll_ee");
    ROOT::RDF::RNode node_lowmll_ee___DY_Low = node_lowmll_ee.Filter("mll<70", "cut_DY_Low");
    node_lowmll_ee___DY_Low = SafeDefine(node_lowmll_ee___DY_Low, "my_sample_weight_DY_Low", "(my_sample_weight)*(1.00)");
    ROOT::RDF::RNode node_lowmll_ee___DY_High = node_lowmll_ee.Filter("mll>70", "cut_DY_High");
    node_lowmll_ee___DY_High = SafeDefine(node_lowmll_ee___DY_High, "my_sample_weight_DY_High", "(my_sample_weight)*(1.00)");
    hist_map_1D["lowmll_ee"].push_back(node_lowmll_ee.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight"));
    hist_map_1D["lowmll_ee___DY_Low"].push_back(node_lowmll_ee___DY_Low.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_ee___DY_High"].push_back(node_lowmll_ee___DY_High.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_High"));
    hist_map_1D["lowmll_ee"].push_back(node_lowmll_ee.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight"));
    hist_map_1D["lowmll_ee___DY_Low"].push_back(node_lowmll_ee___DY_Low.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_ee___DY_High"].push_back(node_lowmll_ee___DY_High.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_High"));
    hist_map_1D["lowmll_ee"].push_back(node_lowmll_ee.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight"));
    hist_map_1D["lowmll_ee___DY_Low"].push_back(node_lowmll_ee___DY_Low.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_ee___DY_High"].push_back(node_lowmll_ee___DY_High.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_High"));
    hist_map_1D["lowmll_ee"].push_back(node_lowmll_ee.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight"));
    hist_map_1D["lowmll_ee___DY_Low"].push_back(node_lowmll_ee___DY_Low.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_ee___DY_High"].push_back(node_lowmll_ee___DY_High.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_High"));
    auto node_highmll_ee = current_node.Filter("mll>120 && ee", "highmll_ee");
    ROOT::RDF::RNode node_highmll_ee___DY_Low = node_highmll_ee.Filter("mll<70", "cut_DY_Low");
    node_highmll_ee___DY_Low = SafeDefine(node_highmll_ee___DY_Low, "my_sample_weight_DY_Low", "(my_sample_weight)*(1.00)");
    ROOT::RDF::RNode node_highmll_ee___DY_High = node_highmll_ee.Filter("mll>70", "cut_DY_High");
    node_highmll_ee___DY_High = SafeDefine(node_highmll_ee___DY_High, "my_sample_weight_DY_High", "(my_sample_weight)*(1.00)");
    hist_map_1D["highmll_ee"].push_back(node_highmll_ee.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight"));
    hist_map_1D["highmll_ee___DY_Low"].push_back(node_highmll_ee___DY_Low.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_ee___DY_High"].push_back(node_highmll_ee___DY_High.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_High"));
    hist_map_1D["highmll_ee"].push_back(node_highmll_ee.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight"));
    hist_map_1D["highmll_ee___DY_Low"].push_back(node_highmll_ee___DY_Low.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_ee___DY_High"].push_back(node_highmll_ee___DY_High.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_High"));
    hist_map_1D["highmll_ee"].push_back(node_highmll_ee.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight"));
    hist_map_1D["highmll_ee___DY_Low"].push_back(node_highmll_ee___DY_Low.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_ee___DY_High"].push_back(node_highmll_ee___DY_High.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_High"));
    hist_map_1D["highmll_ee"].push_back(node_highmll_ee.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight"));
    hist_map_1D["highmll_ee___DY_Low"].push_back(node_highmll_ee___DY_Low.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_ee___DY_High"].push_back(node_highmll_ee___DY_High.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_High"));
    auto node_lowmll_mumu = current_node.Filter("mll>40 && mll<120  && mumu", "lowmll_mumu");
    ROOT::RDF::RNode node_lowmll_mumu___DY_Low = node_lowmll_mumu.Filter("mll<70", "cut_DY_Low");
    node_lowmll_mumu___DY_Low = SafeDefine(node_lowmll_mumu___DY_Low, "my_sample_weight_DY_Low", "(my_sample_weight)*(1.00)");
    ROOT::RDF::RNode node_lowmll_mumu___DY_High = node_lowmll_mumu.Filter("mll>70", "cut_DY_High");
    node_lowmll_mumu___DY_High = SafeDefine(node_lowmll_mumu___DY_High, "my_sample_weight_DY_High", "(my_sample_weight)*(1.00)");
    hist_map_1D["lowmll_mumu"].push_back(node_lowmll_mumu.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight"));
    hist_map_1D["lowmll_mumu___DY_Low"].push_back(node_lowmll_mumu___DY_Low.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_mumu___DY_High"].push_back(node_lowmll_mumu___DY_High.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_High"));
    hist_map_1D["lowmll_mumu"].push_back(node_lowmll_mumu.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight"));
    hist_map_1D["lowmll_mumu___DY_Low"].push_back(node_lowmll_mumu___DY_Low.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_mumu___DY_High"].push_back(node_lowmll_mumu___DY_High.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_High"));
    hist_map_1D["lowmll_mumu"].push_back(node_lowmll_mumu.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight"));
    hist_map_1D["lowmll_mumu___DY_Low"].push_back(node_lowmll_mumu___DY_Low.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_mumu___DY_High"].push_back(node_lowmll_mumu___DY_High.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_High"));
    hist_map_1D["lowmll_mumu"].push_back(node_lowmll_mumu.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight"));
    hist_map_1D["lowmll_mumu___DY_Low"].push_back(node_lowmll_mumu___DY_Low.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_Low"));
    hist_map_1D["lowmll_mumu___DY_High"].push_back(node_lowmll_mumu___DY_High.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_High"));
    auto node_highmll_mumu = current_node.Filter("mll>120 && mumu", "highmll_mumu");
    ROOT::RDF::RNode node_highmll_mumu___DY_Low = node_highmll_mumu.Filter("mll<70", "cut_DY_Low");
    node_highmll_mumu___DY_Low = SafeDefine(node_highmll_mumu___DY_Low, "my_sample_weight_DY_Low", "(my_sample_weight)*(1.00)");
    ROOT::RDF::RNode node_highmll_mumu___DY_High = node_highmll_mumu.Filter("mll>70", "cut_DY_High");
    node_highmll_mumu___DY_High = SafeDefine(node_highmll_mumu___DY_High, "my_sample_weight_DY_High", "(my_sample_weight)*(1.00)");
    hist_map_1D["highmll_mumu"].push_back(node_highmll_mumu.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight"));
    hist_map_1D["highmll_mumu___DY_Low"].push_back(node_highmll_mumu___DY_Low.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_mumu___DY_High"].push_back(node_highmll_mumu___DY_High.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_High"));
    hist_map_1D["highmll_mumu"].push_back(node_highmll_mumu.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight"));
    hist_map_1D["highmll_mumu___DY_Low"].push_back(node_highmll_mumu___DY_Low.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_mumu___DY_High"].push_back(node_highmll_mumu___DY_High.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_High"));
    hist_map_1D["highmll_mumu"].push_back(node_highmll_mumu.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight"));
    hist_map_1D["highmll_mumu___DY_Low"].push_back(node_highmll_mumu___DY_Low.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_mumu___DY_High"].push_back(node_highmll_mumu___DY_High.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_High"));
    hist_map_1D["highmll_mumu"].push_back(node_highmll_mumu.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight"));
    hist_map_1D["highmll_mumu___DY_Low"].push_back(node_highmll_mumu___DY_Low.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_Low"));
    hist_map_1D["highmll_mumu___DY_High"].push_back(node_highmll_mumu___DY_High.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_High"));
    auto node_DY_cr = current_node.Filter("(mll>70 && mll<120)", "DY_cr");
    ROOT::RDF::RNode node_DY_cr___DY_Low = node_DY_cr.Filter("mll<70", "cut_DY_Low");
    node_DY_cr___DY_Low = SafeDefine(node_DY_cr___DY_Low, "my_sample_weight_DY_Low", "(my_sample_weight)*(1.00)");
    ROOT::RDF::RNode node_DY_cr___DY_High = node_DY_cr.Filter("mll>70", "cut_DY_High");
    node_DY_cr___DY_High = SafeDefine(node_DY_cr___DY_High, "my_sample_weight_DY_High", "(my_sample_weight)*(1.00)");
    hist_map_1D["DY_cr"].push_back(node_DY_cr.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight"));
    hist_map_1D["DY_cr___DY_Low"].push_back(node_DY_cr___DY_Low.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr___DY_High"].push_back(node_DY_cr___DY_High.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr"].push_back(node_DY_cr.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight"));
    hist_map_1D["DY_cr___DY_Low"].push_back(node_DY_cr___DY_Low.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr___DY_High"].push_back(node_DY_cr___DY_High.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr"].push_back(node_DY_cr.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight"));
    hist_map_1D["DY_cr___DY_Low"].push_back(node_DY_cr___DY_Low.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr___DY_High"].push_back(node_DY_cr___DY_High.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr"].push_back(node_DY_cr.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight"));
    hist_map_1D["DY_cr___DY_Low"].push_back(node_DY_cr___DY_Low.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr___DY_High"].push_back(node_DY_cr___DY_High.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_High"));
    auto node_DY_cr_eleele = node_DY_cr.Filter("(ee)", "DY_cr_eleele");
    ROOT::RDF::RNode node_DY_cr_eleele___DY_Low = node_DY_cr_eleele.Filter("mll<70", "cut_DY_Low");
    node_DY_cr_eleele___DY_Low = SafeDefine(node_DY_cr_eleele___DY_Low, "my_sample_weight_DY_Low", "(my_sample_weight)*(1.00)");
    ROOT::RDF::RNode node_DY_cr_eleele___DY_High = node_DY_cr_eleele.Filter("mll>70", "cut_DY_High");
    node_DY_cr_eleele___DY_High = SafeDefine(node_DY_cr_eleele___DY_High, "my_sample_weight_DY_High", "(my_sample_weight)*(1.00)");
    hist_map_1D["DY_cr_eleele"].push_back(node_DY_cr_eleele.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight"));
    hist_map_1D["DY_cr_eleele___DY_Low"].push_back(node_DY_cr_eleele___DY_Low.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_eleele___DY_High"].push_back(node_DY_cr_eleele___DY_High.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr_eleele"].push_back(node_DY_cr_eleele.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight"));
    hist_map_1D["DY_cr_eleele___DY_Low"].push_back(node_DY_cr_eleele___DY_Low.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_eleele___DY_High"].push_back(node_DY_cr_eleele___DY_High.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr_eleele"].push_back(node_DY_cr_eleele.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight"));
    hist_map_1D["DY_cr_eleele___DY_Low"].push_back(node_DY_cr_eleele___DY_Low.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_eleele___DY_High"].push_back(node_DY_cr_eleele___DY_High.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr_eleele"].push_back(node_DY_cr_eleele.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight"));
    hist_map_1D["DY_cr_eleele___DY_Low"].push_back(node_DY_cr_eleele___DY_Low.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_eleele___DY_High"].push_back(node_DY_cr_eleele___DY_High.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_High"));
    auto node_DY_cr_mumu = node_DY_cr.Filter("(mumu)", "DY_cr_mumu");
    ROOT::RDF::RNode node_DY_cr_mumu___DY_Low = node_DY_cr_mumu.Filter("mll<70", "cut_DY_Low");
    node_DY_cr_mumu___DY_Low = SafeDefine(node_DY_cr_mumu___DY_Low, "my_sample_weight_DY_Low", "(my_sample_weight)*(1.00)");
    ROOT::RDF::RNode node_DY_cr_mumu___DY_High = node_DY_cr_mumu.Filter("mll>70", "cut_DY_High");
    node_DY_cr_mumu___DY_High = SafeDefine(node_DY_cr_mumu___DY_High, "my_sample_weight_DY_High", "(my_sample_weight)*(1.00)");
    hist_map_1D["DY_cr_mumu"].push_back(node_DY_cr_mumu.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight"));
    hist_map_1D["DY_cr_mumu___DY_Low"].push_back(node_DY_cr_mumu___DY_Low.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_mumu___DY_High"].push_back(node_DY_cr_mumu___DY_High.Histo1D<float>({"h_events", "events", 1, 0, 2}, "events", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr_mumu"].push_back(node_DY_cr_mumu.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight"));
    hist_map_1D["DY_cr_mumu___DY_Low"].push_back(node_DY_cr_mumu___DY_Low.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_mumu___DY_High"].push_back(node_DY_cr_mumu___DY_High.Histo1D<float>({"h_ptj1", "ptj1", 15, 0.0, 200}, "ptj1", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr_mumu"].push_back(node_DY_cr_mumu.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight"));
    hist_map_1D["DY_cr_mumu___DY_Low"].push_back(node_DY_cr_mumu___DY_Low.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_mumu___DY_High"].push_back(node_DY_cr_mumu___DY_High.Histo1D<float>({"h_pt1", "pt1", 15, 0.0, 200}, "pt1", "my_sample_weight_DY_High"));
    hist_map_1D["DY_cr_mumu"].push_back(node_DY_cr_mumu.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight"));
    hist_map_1D["DY_cr_mumu___DY_Low"].push_back(node_DY_cr_mumu___DY_Low.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_Low"));
    hist_map_1D["DY_cr_mumu___DY_High"].push_back(node_DY_cr_mumu___DY_High.Histo1D<float>({"h_mll", "mll", 200, 10, 500}, "mll", "my_sample_weight_DY_High"));

    std::vector<std::string> list_of_variables_1D;
    std::vector<std::string> list_of_variables_2D;
    std::vector<int> list_of_variables_fold_1D;
    std::vector<int> list_of_variables_fold_2D;
    list_of_variables_1D.push_back("events");
    list_of_variables_fold_1D.push_back(3);
    list_of_variables_1D.push_back("ptj1");
    list_of_variables_fold_1D.push_back(3);
    list_of_variables_1D.push_back("pt1");
    list_of_variables_fold_1D.push_back(3);
    list_of_variables_1D.push_back("mll");
    list_of_variables_fold_1D.push_back(3);


    // Variations + RunGraphs
    std::vector<ROOT::RDF::Experimental::RResultMap<TH1D>> results_1D_variations;
    std::vector<ROOT::RDF::Experimental::RResultMap<TH2D>> results_2D_variations;
    std::vector<ROOT::RDF::RResultHandle> all_booking_1D;
    std::vector<ROOT::RDF::RResultHandle> all_booking_2D;

    for (auto& [cut_label, h_list] : hist_map_1D) {
      for (auto& h : h_list) {
        results_1D_variations.push_back( ROOT::RDF::Experimental::VariationsFor(h) );
        all_booking_1D.push_back(h);
      }
    }
    for (auto& [cut_label, h_list] : hist_map_2D) {
      for (auto& h : h_list) {
        results_2D_variations.push_back( ROOT::RDF::Experimental::VariationsFor(h) );
        all_booking_2D.push_back(h);
      }
    }

    if (!hist_map_1D.empty()) ROOT::RDF::RunGraphs(all_booking_1D);
    if (!hist_map_2D.empty()) ROOT::RDF::RunGraphs(all_booking_2D);

    std::map<std::string, std::pair<std::string, int>> map_nuisances_name_for_averaged_histograms;
    

    TFile out_file("rootFile/root_file___DY_DYJetsToLL_M-10to50_NLO_0.root", "RECREATE");
    int big_loop = 0;
    for (auto& [cut_label, h_list] : hist_map_1D) {
      std::string current_cut = cut_label;
      std::string sub_name = "";
      size_t pos_triple = cut_label.find("___");
      if (pos_triple != std::string::npos) {
        std::string rest = cut_label.substr(pos_triple + 3);
        std::string sN = "DY";
        size_t pos = rest.find(sN);
        sub_name = rest.substr(pos + sN.length() + 1);
        current_cut = cut_label.substr(0, pos_triple);
      }
      TDirectory *dir = out_file.GetDirectory(current_cut.c_str());
      if (!dir) dir = out_file.mkdir(current_cut.c_str());
      for (size_t ivar = 0; ivar < h_list.size(); ivar++) {
        dir->cd();
        TDirectory *subdir = out_file.GetDirectory((current_cut+"/"+list_of_variables_1D.at(ivar)).c_str());
        if (!subdir) subdir = out_file.mkdir((current_cut+"/"+list_of_variables_1D.at(ivar)).c_str());
        subdir->cd();
        auto all_histos = results_1D_variations.at(big_loop++);
        std::map<std::string, TH1D> map_nuisances_average_histogram;
        for (auto& [name, histo] : all_histos) {
          std::string temp_name;
          if (name == "nominal") {
            temp_name = (sub_name == "") ? "histo_DY" : "histo_DY_" + sub_name;
          } else {
            temp_name = name;
            temp_name.erase(std::remove(temp_name.begin(), temp_name.end(), ':'), temp_name.end());
            temp_name = (sub_name == "") ? "histo_DY_" + temp_name : "histo_DY_" + sub_name + "_" + temp_name;
          }
          gDirectory = subdir;
          histo->SetName(temp_name.c_str());
          if (list_of_variables_fold_1D.at(ivar) != 0) FoldHistogram(histo.get(), list_of_variables_fold_1D.at(ivar));
          bool found_avg = false;
          for (auto const& [sp, nn] : map_nuisances_name_for_averaged_histograms) {
            std::string nu = nn.first; int nv = nn.second;
            std::regex rup("histo_.*__NORM__.*_" + sp + "Up");
            std::regex rdo("histo_.*__NORM__.*_" + sp + "Down");
            if (std::regex_search(temp_name, rup) || std::regex_search(temp_name, rdo)) {
              std::string hn = std::regex_replace(std::regex_replace(temp_name, std::regex("__NORM__[0-9]+_"), ""), std::regex(sp), nu);
              histo->SetName(hn.c_str());
              bool isUp = std::regex_search(temp_name, rup);
              std::string key = isUp ? sp+"Up" : sp+"Down"; std::string nukey = isUp ? nu+"Up" : nu+"Down";
              if (auto it = map_nuisances_average_histogram.find(key); it != map_nuisances_average_histogram.end())
                it->second.Add(histo.get(), 1./nv);
              else { map_nuisances_average_histogram[nukey] = (*histo); found_avg = true; break; }
            }
          }
          if (!found_avg) histo->Write();
          for (auto const& [n2, th] : map_nuisances_average_histogram) th.Write();
        }
      }
      out_file.cd();
    }
    big_loop = 0;
    for (auto& [cut_label, h_list] : hist_map_2D) {
      std::string current_cut = cut_label;
      std::string sub_name = "";
      size_t pos_triple = cut_label.find("___");
      if (pos_triple != std::string::npos) {
        std::string rest = cut_label.substr(pos_triple + 3);
        std::string sN = "DY";
        size_t pos = cut_label.find(sN);
        sub_name = cut_label.substr(pos + sN.length() + 1);
        current_cut = cut_label.substr(0, pos_triple);
      }
      TDirectory *dir = out_file.GetDirectory(current_cut.c_str());
      if (!dir) dir = out_file.mkdir(current_cut.c_str());
      for (size_t ivar = 0; ivar < h_list.size(); ivar++) {
        dir->cd();
        TDirectory *subdir = out_file.GetDirectory((current_cut+"/"+list_of_variables_2D.at(ivar)).c_str());
        if (!subdir) subdir = out_file.mkdir((current_cut+"/"+list_of_variables_2D.at(ivar)).c_str());
        subdir->cd();
        auto all_histos = results_2D_variations.at(big_loop++);
        for (auto& [name, histo] : all_histos) {
          std::string temp_name;
          if (name == "nominal") {
            temp_name = (sub_name == "") ? "histo_DY" : "histo_DY_" + sub_name;
          } else {
            temp_name = name;
            temp_name.erase(std::remove(temp_name.begin(), temp_name.end(), ':'), temp_name.end());
            temp_name = (sub_name == "") ? "histo_DY_" + temp_name : "histo_DY_" + sub_name + "_" + temp_name;
          }
          gDirectory = subdir;
          histo->SetName(temp_name.c_str());
          if (list_of_variables_fold_2D.at(ivar) != 0) FoldHistogram(histo.get(), list_of_variables_fold_2D.at(ivar));
          auto new_histo = UnrollHistogram(dynamic_cast<TH2D*>(histo.get()));
          new_histo->Write();
        }
      }
      out_file.cd();
    }
    out_file.Close();
    return 0;
}
