"""HH TOPO HLT paths (HH -> 4b and the three HH -> bbtautau channels) for the Phase-2 HLT menu (HLT:75e33, CMSSW_17_0_0_pre6).
ML@L1 hackathon 2026, topo-hackathon-2026 projects/hlt-topo-paths (definitions, thresholds, closure, timing).

    from HLTrigger.Configuration.customizeHLTforHHTopoPaths import customizeHLTforHHTopoPaths
    process = customizeHLTforHHTopoPaths(process)          # after the HLT menu and the P2GT menu are loaded

Every path:  L1 seed = float emulation of the L1 TOPO at HLT (L1TopoFloatEmulator: agent L's GT-precision features and
fold models, mean margin) + HLTFloatThresholdFilter;  PF + AK4 PUPPI jets;  the b-tag jet requirement (>= 1 raw jet
pT >= 30, |eta| <= 2.5: clone of hltPFJetForBtagSelector);  ParT;  the menu HT (hltPFPuppiHT);  [leptons];  the HLT TOPO
(TopoJetsXGBProducer: mean margin of the fold models) + HLTFloatThresholdFilter.
  HH -> 4b   L1 menu (hltL1GTAcceptFilter) AND L1 TOPO (30 kHz); HLT TOPO at +100 Hz on the menu, or at the 262 Hz freed
             by replacing the menu's 6 DeepCSV / DeepFlavour b-tag paths (255.7 Hz of stitched minimum bias + QCD); each also with the PF-unique prefilter: the
             L1 TOPO at 10 kHz unless a PF-building seed fired (pDoublePuppiJet112_112, pPuppiHT450,
             pPuppiHT400 and pQuadJet70_55_40_40, pDoublePuppiTau52_52)
  bbtautau   L1 TOPO of the channel (+2 kHz pure for each channel; tau_h tau_mu was +0.75 kHz until
             2026-12-07); HLT TOPO at +100 Hz; tau_mu: the menu's L3 muons with the HLT_IsoMu24 isolations;
             tau_e: the L1-seeded e/gamma candidates passing the Ele30 WPTight L1Seeded ID (E_T >= 10, isolation opened),
             with the chain's isolations and GSF track variables (the e/gamma filters are cms.ignore'd: no electron is
             required)
NOTE: until the L1 TOPO is a P2GT bit, the emulated seed only sees L1-accepted events, so every path starts with the L1
accept (hltL1GTAcceptFilter); the bbtautau seeds' pure L1 rate (events outside the L1 menu) is then not recovered. When the
GT bit exists, replace the emulator + filter (and for bbtautau the L1 accept) by a PathStatusFilter on the GT algorithm.
Thresholds are on the mean margin of the fold models (avg_cal scheme, projects/hlt-topo-paths/thresholds_v2.csv).
Model files: RecoML/Topology/data (copies of the EOS work-area models; see the project README).
"""
import FWCore.ParameterSet.Config as cms

_DATA = "RecoML/Topology/data/"
L1_MODELS = {"hh4b": [_DATA + f"l1topo_hh4b_n300_d5_fold{k}.json" for k in (0, 1)],
             **{c: [_DATA + f"l1topo_{c}_gt_fold{k}.json" for k in (0, 1)] for c in ("had", "mu", "ele")}}
HLT_MODELS = {c: [_DATA + f"hlttopo_{c}_fold{k}.json" for k in (0, 1)] for c in ("hh4b", "had", "mu", "ele")}
# combined L1 configurations (projects/topo-hh-combined; user decision 2026-12-07; GT conditions of agent L: TopoHH4bTrim,
# TopoHHbbttMulti, TopoHHAll): 300 trees x depth 5 per fold, trim inputs (no absolute phi, |eta|)
L1_MODELS.update({m: [_DATA + f"l1topo_{m}_fold{k}.json" for k in (0, 1)]
                  for m in ("4b_trim_n300d5", "multi_trim_n300d5", "B_trim_n300d5")})
# thresholds (mean margin, avg_cal; projects/hlt-topo-paths/thresholds_combined.csv): L1 at 10 kHz total added pure rate
# (TwoModel: the study's optimal split between the two models), tight = 10 kHz of L1 menu AND score; HLT +100 Hz on the
# seed L1 menu AND routed L1 accept AND jet requirement, budget on stitched minimum bias + QCD (tt not budgeted)
THR_COMB = {
    # L1: agent L's deployed GT thresholds (2^-12 grid; equal to the avg_cal values rounded to the grid)
    "L1TwoModel": {"l1": {"hh4b": 3.935303, "bbtt": 2.688232}, "l1_tight": 5.6134,
                   "hlt": {"hh4b": 4.2533, "hh4b_pfu": 4.0607, "had": 1.8933, "ele": 3.2307, "mu": 2.3167}},
    "L1AllHH": {"l1": {"hh4b": 2.837891, "bbtt": 2.837891}, "l1_tight": 5.2635,
                "hlt": {"hh4b": 4.6487, "hh4b_pfu": 4.3912, "had": 1.9535, "ele": 3.2629, "mu": 2.3726}},
}

# thresholds on the mean margin (projects/hlt-topo-paths/thresholds_v2.csv, l1 = deployed, hlt = new, score = avg_cal)
THR = {
    "l1_hh4b_30khz": 3.5154, "l1_hh4b_10khz": 5.5474,
    # HLT: +100 Hz (or the rate freed by the b-tag paths, 255.7 Hz) of stitched minimum bias + QCD outside the HLT menu;
    # tt is not budgeted (user decision 2026-12-07)
    "hlt_hh4b_add100": 4.4267, "hlt_hh4b_replace": 3.6471,
    "hlt_hh4b_add100_pfu": 4.2470, "hlt_hh4b_replace_pfu": 3.4932,
    # bbtautau: agent L's GT-precision L1 models at +2 kHz pure each (tau_h tau_mu moved from +0.75 kHz: user decision
    # 2026-12-07); seed = L1 menu AND L1 TOPO (emulated at HLT), HLT threshold for +100 Hz on that seed (seed 'menu')
    # L1: agent L's deployed GT thresholds (2^-12 grid), user decision 2026-12-07; HLT re-derived on these seeds
    "l1_had": 0.969482, "hlt_had": 1.1170, "l1_mu": 0.4013672, "hlt_mu": 1.9737, "l1_ele": 0.829590, "hlt_ele": 2.7642,
}

PF_SEEDS = ["pDoublePuppiJet112_112", "pPuppiHT450", "pPuppiHT400_pQuadJet70_55_40_40", "pDoublePuppiTau52_52"]

JETRECO = ["HLTRawToDigiSequence", "HLTLocalrecoSequence", "HLTTICLLocalRecoSequence", "HLTTrackingSequence", "HLTMuonsSequence",
           "HLTParticleFlowSequence", "HLTAK4PFPuppiJetsReconstruction"]
PART = ["hltPFPuppiJetForBtagSelectorPt30Eta2p5Topo", "hltDeepInclusiveVertexFinderPF", "hltDeepInclusiveSecondaryVerticesPF",
        "hltDeepTrackVertexArbitratorPF", "hltDeepInclusiveMergedVerticesPF", "hltPrimaryVertexAssociation",
        "hltParticleTransformerAK4TagInfos", "hltParticleTransformerONNXJetTags", "hltParticleTransformerDiscriminatorsJetTags"]
MUISO = ["HLTDoFullUnpackingEgammaEcalSequence", "HLTDoLocalHcalSequence", "HLTPfRecHitUnseededSequence", "HLTFastJetForEgammaSequence",
         "HLTPfClusteringHBHEHFSequence", "HLTPFClusteringForEgammaUnseededSequence", "hltPhase2L3MuonsEcalIsodR0p3dRVeto0p000",
         "hltPhase2L3MuonsHcalIsodR0p3dRVeto0p000", "hltPhase2L3MuonsHgcalLCIsodR0p2dRVetoEM0p00dRVetoHad0p02minEEM0p00minEHad0p00",
         "HLTPhase2L3MuonGeneralTracksSequence", "hltPhase2L3MuonsTrkIsoRegionalNewdR0p3dRVeto0p005dz0p25dr0p20ChisqInfPtMin0p0Cut0p07"]
# the Ele30 WPTight L1Seeded ID chain of HLT_Ele30_WPTight_L1Seeded_LooseDeepTauPFTauHPS30_eta2p1_CrossL1 without its
# isolation filters, E_T >= 10 (as the electrons the tau_h tau_e HLT TOPO was trained on, projects/hlt-topo-paths/skim_ele.py)
ELE30 = ["hltEG30EtL1SeededFilter", "hltEle30WPTightClusterShapeL1SeededFilter", "hltEle30WPTightClusterShapeSigmavvL1SeededFilter",
         "hltEle30WPTightClusterShapeSigmawwL1SeededFilter", "hltEle30WPTightHgcalHEL1SeededFilter", "hltEle30WPTightHEL1SeededFilter",
         "hltEle30WPTightPixelMatchL1SeededFilter", "hltEle30WPTightPMS2L1SeededFilter", "hltEle30WPTightGsfOneOEMinusOneOPL1SeededFilter",
         "hltEle30WPTightGsfDetaL1SeededFilter", "hltEle30WPTightGsfDphiL1SeededFilter", "hltEle30WPTightBestGsfNLayerITL1SeededFilter",
         "hltEle30WPTightBestGsfChi2L1SeededFilter"]


def _menu(label):
    ns = {}
    exec(f"from HLTrigger.Configuration.HLT_75e33.modules.{label}_cfi import {label} as m", ns)
    return ns["m"]


def _get(process, name):
    """A sequence or module of the menu: from the process if loaded, else from its HLT_75e33 fragment."""
    if hasattr(process, name):
        return getattr(process, name)
    for kind in ("sequences", "modules"):
        try:
            ns = {}
            exec(f"from HLTrigger.Configuration.HLT_75e33.{kind}.{name}_cfi import {name} as m", ns)
            setattr(process, name, ns["m"])
            return ns["m"]
        except ImportError:
            continue
    raise RuntimeError(f"customizeHLTforHHTopoPaths: {name} is neither in the process nor in HLT_75e33")


def _ele_chain(process):
    """The ID chain (cms.ignore'd filters) and the producers before / between them; returns (items, last filter label)."""
    labels = []
    prev = None
    for lab in ELE30:
        new = lab.replace("hltEG30Et", "hltEG10Et").replace("hltEle30WPTight", "hltEle10WPTightNoIsoTopo")
        if not hasattr(process, new):
            m = _menu(lab)
            m = m.clone(etcutEB=10.0, etcutEE=10.0) if m.type_() == "HLTEgammaEtFilter" else m.clone(candTag=prev)
            setattr(process, new, m)
        labels.append(new)
        prev = new
    L = labels
    order = ["HLTDoFullUnpackingEgammaEcalL1SeededSequence", "HLTPFClusteringForEgammaL1SeededSequence",
             "HLTHgcalTiclPFClusteringForEgammaL1SeededSequence", "hltEgammaCandidatesL1Seeded", "hltEgammaCandidatesWrapperL1Seeded",
             L[0], "hltEgammaClusterShapeL1Seeded", L[1], "hltEgammaHGCALIDVarsL1Seeded", L[2], L[3], L[4],
             "HLTEGammaDoLocalHcalSequence", "HLTFastJetForEgammaSequence", "hltEgammaHoverEL1Seeded", L[5],
             "hltEgammaEcalPFClusterIsoL1Seeded", "hltEgammaHGCalLayerClusterIsoL1Seeded", "HLTPFHcalClusteringForEgammaSequence",
             "hltEgammaHcalPFClusterIsoL1Seeded", "HLTElePixelMatchL1SeededSequence", L[6], L[7], "HLTGsfElectronL1SeededSequence",
             L[8], L[9], L[10], L[11], L[12], "hltEgammaEleL1TrkIsoL1Seeded", "HLTTrackingSequence", "hltEgammaEleGsfTrackIsoL1Seeded"]
    return [cms.ignore(getattr(process, x)) if x in L else x for x in order], L[-1]


def _hlt_topo(ch, ele_filter=None):
    tags = cms.VPSet(cms.PSet(name=cms.string("ParTb"), tags=cms.VInputTag("hltParticleTransformerONNXJetTags:probb")),
                     cms.PSet(name=cms.string("ptau"), tags=cms.VInputTag("hltParticleTransformerONNXJetTags:probtaup",
                                                                         "hltParticleTransformerONNXJetTags:probtaum")))
    jc = lambda name, minPt, sortBy, req=(): cms.PSet(name=cms.string(name), minRawPt=cms.double(10.), maxAbsEta=cms.double(2.5),
                                                      minPt=cms.double(minPt), requireValid=cms.vstring(*req), sortBy=cms.string(sortBy))
    m = cms.EDProducer("TopoJetsXGBProducer",
        modelFiles=cms.vstring(*HLT_MODELS[ch]),
        jets=cms.InputTag("hltAK4PFPuppiJets"), jetCorrector=cms.InputTag("hltAK4PFPuppiJetCorrector"),
        jetTags=tags,
        jetCollections=cms.VPSet(jc("hj", -1., "cpt"), jc("hj20", 20., "ParTb"), jc("hj30", 30., "cpt"),
                                 jc("ptj", 20., "ptau", ("ptau",))),
        muons=cms.VPSet(), egammas=cms.VPSet(),
        globals=cms.VPSet(cms.PSet(name=cms.string("ht"), src=cms.InputTag("hltPFPuppiHT"), quantity=cms.string("sumEt"))),
        padValue=cms.double(0.), produceFeatures=cms.bool(True))
    if ch == "mu":
        mp = lambda n, src: cms.PSet(name=cms.string(n), src=cms.InputTag(src))
        m.muons = cms.VPSet(cms.PSet(name=cms.string("hmu"), src=cms.InputTag("hltPhase2L3MuonCandidates"),
            minPt=cms.double(10.), maxAbsEta=cms.double(2.4),
            assocMaps=cms.VPSet(mp("ecalIso", "hltPhase2L3MuonsEcalIsodR0p3dRVeto0p000"),
                                mp("hcalIso", "hltPhase2L3MuonsHcalIsodR0p3dRVeto0p000"),
                                mp("hgcalIso", "hltPhase2L3MuonsHgcalLCIsodR0p2dRVetoEM0p00dRVetoHad0p02minEEM0p00minEHad0p00")),
            valueMapsDouble=cms.VPSet(mp("trkRelIso", "hltPhase2L3MuonsTrkIsoRegionalNewdR0p3dRVeto0p005dz0p25dr0p20ChisqInfPtMin0p0Cut0p07:combinedRelativeIsoDeposits"))))
    if ch == "ele":
        mp = lambda n, src: cms.PSet(name=cms.string(n), src=cms.InputTag(src))
        m.egammas = cms.VPSet(cms.PSet(name=cms.string("hele"), src=cms.InputTag("hltEgammaCandidatesL1Seeded"),
            filter=cms.InputTag(ele_filter), minPt=cms.double(0.), maxAbsEta=cms.double(999.),
            isoMaps=cms.VPSet(mp("ecalIso", "hltEgammaEcalPFClusterIsoL1Seeded"), mp("hcalIso", "hltEgammaHcalPFClusterIsoL1Seeded"),
                              mp("hgcalIso", "hltEgammaHGCalLayerClusterIsoL1Seeded"), mp("ttTrkIso", "hltEgammaEleL1TrkIsoL1Seeded"),
                              mp("gsfTrkIso", "hltEgammaEleGsfTrackIsoL1Seeded"), mp("dEtaSeed", "hltEgammaGsfTrackVarsL1Seeded:DetaSeed"),
                              mp("dPhi", "hltEgammaGsfTrackVarsL1Seeded:Dphi"),
                              mp("ooEmOop", "hltEgammaGsfTrackVarsL1Seeded:OneOESuperMinusOneOP"))))
    return m


def _l1_emu(ch, bypass=()):
    return cms.EDProducer("L1TopoFloatEmulator",
        modelFiles=cms.vstring(*L1_MODELS[ch]),
        sc4ngJets=cms.InputTag("l1tSC4NGJetProducer", "l1tSC4NGJets"), maxInputJets=cms.uint32(16),
        taus=cms.InputTag("l1tGTProducer", "CL2Taus"), muons=cms.InputTag("l1tGTProducer", "GMTTkMuons"),
        electrons=cms.InputTag("l1tGTProducer", "CL2Electrons"), htSum=cms.InputTag("l1tGTProducer", "CL2HtSum"),
        etSum=cms.InputTag("l1tGTProducer", "CL2EtSum"), primaryVertices=cms.InputTag("l1tGTProducer", "GTTPrimaryVert"),
        objectCuts=cms.VPSet(cms.PSet(collection=cms.string("ele"), minPt=cms.double(5.))),
        bypassAlgos=cms.vstring(*bypass), algoBlocks=cms.InputTag("l1tGTAlgoBlockProducer"))


def _thr(src, t):
    return cms.EDFilter("HLTFloatThresholdFilter", src=cms.InputTag(src), threshold=cms.double(t))


def define(process):
    """Modules and paths (not scheduled). Returns the path names."""
    process.hltPFPuppiJetForBtagSelectorPt30Eta2p5Topo = _menu("hltPFJetForBtagSelector").clone(MaxEta=2.5)
    process.hltL1TopoHH4bEmulator = _l1_emu("hh4b", PF_SEEDS)
    process.hltL1TopoHH4bScore30kHz = _thr("hltL1TopoHH4bEmulator:score", THR["l1_hh4b_30khz"])
    process.hltL1TopoHH4bPFUnique10kHz = _thr("hltL1TopoHH4bEmulator:prefilter", THR["l1_hh4b_10khz"])
    for ch in ("had", "mu", "ele"):
        setattr(process, f"hltL1TopoHHbbtt{ch}Emulator", _l1_emu(ch))
        setattr(process, f"hltL1TopoHHbbtt{ch}Score", _thr(f"hltL1TopoHHbbtt{ch}Emulator:score", THR[f"l1_{ch}"]))
    process.hltHH4bTopoScore = _hlt_topo("hh4b")
    for ch in ("had", "mu"):
        setattr(process, f"hltHHbbtt{ch}TopoScore", _hlt_topo(ch))
    ele_items, ele_last = _ele_chain(process)
    process.hltHHbbtteleTopoScore = _hlt_topo("ele", ele_filter=ele_last)
    for lab, t in (("Add100Hz", THR["hlt_hh4b_add100"]), ("ReplaceBTag", THR["hlt_hh4b_replace"]),
                   ("Add100HzPFUnique", THR["hlt_hh4b_add100_pfu"]), ("ReplaceBTagPFUnique", THR["hlt_hh4b_replace_pfu"])):
        setattr(process, f"hltHH4bTopo{lab}", _thr("hltHH4bTopoScore:score", t))
    for ch in ("had", "mu", "ele"):
        setattr(process, f"hltHHbbtt{ch}TopoAdd100Hz", _thr(f"hltHHbbtt{ch}TopoScore:score", THR[f"hlt_{ch}"]))

    def path(name, items):
        seq = _get(process, "HLTBeginSequence")
        for it in items:
            seq = seq + (it if not isinstance(it, str) else _get(process, it))
        setattr(process, name, cms.Path(seq + _get(process, "HLTEndSequence")))
        return name

    common = JETRECO + PART + ["hltPFPuppiHT"]
    names = []
    for lab, pfu in (("Add100Hz", False), ("ReplaceBTag", False), ("Add100HzPFUnique", True), ("ReplaceBTagPFUnique", True)):
        seed = ["hltL1GTAcceptFilter", "hltL1TopoHH4bEmulator", "hltL1TopoHH4bScore30kHz"] + (["hltL1TopoHH4bPFUnique10kHz"] if pfu else [])
        names.append(path(f"HLT_PFPuppiTOPO_HH4b_L1TOPO_{lab}", seed + common + ["hltHH4bTopoScore", f"hltHH4bTopo{lab}"]))
    for ch, title, extra in (("had", "TauhTauh", []), ("mu", "TauhTaumu", MUISO), ("ele", "TauhTaue", ele_items)):
        seed = ["hltL1GTAcceptFilter", f"hltL1TopoHHbbtt{ch}Emulator", f"hltL1TopoHHbbtt{ch}Score"]
        names.append(path(f"HLT_PFPuppiTOPO_HHbbtautau_{title}_L1TOPO_Add100Hz",
                          seed + common + extra + [f"hltHHbbtt{ch}TopoScore", f"hltHHbbtt{ch}TopoAdd100Hz"]))
    names += define_combined(process, path, common, ele_items)
    return names


def define_combined(process, path, common, ele_items):
    """The paths of the two combined L1 configurations (suffix _L1TwoModel / _L1AllHH); same HLT TOPO producers."""
    # emulators: TwoModel = TopoHH4bTrim (4b path) + TopoHHbbttMulti (bbtautau paths); AllHH = TopoHHAll (all paths)
    process.hltL1TopoHH4bTrimEmulator = _l1_emu("4b_trim_n300d5", PF_SEEDS)
    process.hltL1TopoHHbbttMultiEmulator = _l1_emu("multi_trim_n300d5")
    process.hltL1TopoHHAllEmulator = _l1_emu("B_trim_n300d5", PF_SEEDS)
    T2, TA = THR_COMB["L1TwoModel"], THR_COMB["L1AllHH"]
    process.hltL1TopoHH4bTrimScore = _thr("hltL1TopoHH4bTrimEmulator:score", T2["l1"]["hh4b"])
    process.hltL1TopoHH4bTrimPFUnique = _thr("hltL1TopoHH4bTrimEmulator:prefilter", T2["l1_tight"])
    process.hltL1TopoHHbbttMultiScore = _thr("hltL1TopoHHbbttMultiEmulator:score", T2["l1"]["bbtt"])
    process.hltL1TopoHHAllScore = _thr("hltL1TopoHHAllEmulator:score", TA["l1"]["hh4b"])
    process.hltL1TopoHHAllPFUnique = _thr("hltL1TopoHHAllEmulator:prefilter", TA["l1_tight"])
    seeds = {"L1TwoModel": {"hh4b": ["hltL1TopoHH4bTrimEmulator", "hltL1TopoHH4bTrimScore"],
                            "pfu": ["hltL1TopoHH4bTrimPFUnique"],
                            "bbtt": ["hltL1TopoHHbbttMultiEmulator", "hltL1TopoHHbbttMultiScore"]},
             "L1AllHH": {"hh4b": ["hltL1TopoHHAllEmulator", "hltL1TopoHHAllScore"], "pfu": ["hltL1TopoHHAllPFUnique"],
                         "bbtt": ["hltL1TopoHHAllEmulator", "hltL1TopoHHAllScore"]}}
    names = []
    for cfg, Tc in THR_COMB.items():
        sd = seeds[cfg]
        setattr(process, f"hltHH4bTopoAdd100Hz{cfg}", _thr("hltHH4bTopoScore:score", Tc["hlt"]["hh4b"]))
        setattr(process, f"hltHH4bTopoAdd100HzPFUnique{cfg}", _thr("hltHH4bTopoScore:score", Tc["hlt"]["hh4b_pfu"]))
        names.append(path(f"HLT_PFPuppiTOPO_HH4b_L1TOPO_Add100Hz_{cfg}", ["hltL1GTAcceptFilter"] + sd["hh4b"] + common
                          + ["hltHH4bTopoScore", f"hltHH4bTopoAdd100Hz{cfg}"]))
        names.append(path(f"HLT_PFPuppiTOPO_HH4b_L1TOPO_Add100HzPFUnique_{cfg}", ["hltL1GTAcceptFilter"] + sd["hh4b"] + sd["pfu"]
                          + common + ["hltHH4bTopoScore", f"hltHH4bTopoAdd100HzPFUnique{cfg}"]))
        for ch, title, extra in (("had", "TauhTauh", []), ("mu", "TauhTaumu", MUISO), ("ele", "TauhTaue", ele_items)):
            setattr(process, f"hltHHbbtt{ch}TopoAdd100Hz{cfg}", _thr(f"hltHHbbtt{ch}TopoScore:score", Tc["hlt"][ch]))
            names.append(path(f"HLT_PFPuppiTOPO_HHbbtautau_{title}_L1TOPO_Add100Hz_{cfg}", ["hltL1GTAcceptFilter"] + sd["bbtt"]
                              + common + extra + [f"hltHHbbtt{ch}TopoScore", f"hltHHbbtt{ch}TopoAdd100Hz{cfg}"]))
    return names


def customizeHLTforHHTopoPaths(process, paths=None):
    names = define(process)
    paths = names if paths is None else paths
    if process.schedule is None:
        raise RuntimeError("customizeHLTforHHTopoPaths: the process has no schedule")
    sched = [x.label_() for x in process.schedule]
    pos = sched.index("HLTriggerFinalPath") if "HLTriggerFinalPath" in sched else \
        max(i for i, n in enumerate(sched) if n.startswith("HLT_")) + 1
    for k, p in enumerate(paths):
        process.schedule.insert(pos + k, getattr(process, p))
    return process
