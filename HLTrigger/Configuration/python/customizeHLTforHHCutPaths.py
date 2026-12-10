"""Cut-based ParT HLT paths for HH -> 4b and HH -> bbtautau on the Phase-2 HLT menu (HLT:75e33, CMSSW_17_0_0_pre6).
ML@L1 hackathon 2026 (topo-hackathon-2026, projects/hlt-cut-paths: definitions, closure with the python emulation).

    from HLTrigger.Configuration.customizeHLTforHHCutPaths import customizeHLTforHHCutPaths
    process = customizeHLTforHHCutPaths(process)                # after the HLT menu and the P2GT menu are loaded

Adds the paths of HLT_75e33/paths/ listed in HH_CUT_PATHS to the schedule, before HLTriggerFinalPath (or at the end of the
HLT paths), and two P2GT seeds that the lepton + HT + b-tag paths need, to the GT menu and its algo block (so that
HLTMuonTrkL1TkMuFilter can match the HLT muon to their tkMuons):
  pTkMuonPuppiHT12_150  >= 1 Loose GT tkMuon, |eta| < 2.4, dz <= 1 cm to GT vertex 0, online pT > 12;
                        GT PUPPI HT offline-scaled (1.17 HT + 37.82) >= 150
  pTkElePuppiHT10_320   >= 1 GT tkElectron (NoIso quality), |eta| < 2.4, dz <= 1, NoIso offline-scaled pT >= 10;
                        offline-scaled HT >= 320
The offline -> online conversion is that of the menu (l1tGTObject_scalings) without get_object_thrs' rounding to 0.1 GeV,
so that the seeds are exactly the emulated "offline-scaled >= X" of results/hlt_lepht_btag.
The L1 seeds of the paths are PathStatusFilters on the P2GT algorithm paths, as in the rest of the menu.
"""
import FWCore.ParameterSet.Config as cms

HH_CUT_PATHS = [
    "HLT_QuadPFPuppiJet20_2p5_PFPuppiParTBTagSum3_1p9944",                   # A1a
    "HLT_QuadPFPuppiJet20_2p5_PFPuppiParTBTagSum3_1p9759",                    # A1b
    "HLT_PFPuppiHT400_QuadPFPuppiJet20_2p5_PFPuppiParTBTagSum3_1p0191",      # A2 (OR with the next)
    "HLT_QuadPFPuppiJet20_2p5_PFPuppiParTBTagSum3_1p9984",                   # A2
    "HLT_PFPuppiHT250_QuadPFPuppiJet25_2p5_PFPuppiParTBTagMean2_0p55",       # R
    "HLT_QuadPFPuppiJet20_2p5_PFPuppiParTTauh0p5_PFPuppiParTBTag0p2_DR0p4",  # B
    "HLT_Mu12_TrkIsoVVL_PFPuppiHT175_PFPuppiParTBTag0p092_FromL1TkMuon",     # C, muon
    "HLT_Ele14_eta2p5_NoIso_L1Seeded_PFPuppiHT150_PFPuppiParTBTag0p53",      # C, electron
]

# offline-scaling constants of the P2GT step1_2024 menu (l1tGTObject_scalings.py): (offset, slope)
_HT = (37.82, 1.17)
_ELE_NOISO = ((3.7, 1.18), (2.6, 1.25))   # barrel, endcap


def _onl(thr, offset, slope):
    return (thr - offset) / slope


def _add_gt_seeds(process):
    from L1Trigger.Phase2L1GT.l1tGTDoubleObjectCond_cfi import l1tGTDoubleObjectCond
    from L1Trigger.Configuration.Phase2GTMenus.SeedDefinitions.step1_2024.l1tGTMenuObjects_cff import (
        l1tGTtkMuonLoose, l1tGTtkElectron, l1tGTHtSum)
    process.TkMuonPuppiHT12150 = l1tGTDoubleObjectCond.clone(
        collection1=l1tGTtkMuonLoose.clone(regionsMinPt=cms.vdouble(12, 12, 12), maxPrimVertDz=cms.double(1),
                                           primVertex=cms.uint32(0)),
        collection2=l1tGTHtSum.clone(minScalarSumPt=cms.double(_onl(150, *_HT))))
    process.TkElePuppiHT10320 = l1tGTDoubleObjectCond.clone(
        collection1=l1tGTtkElectron.clone(regionsMinPt=cms.vdouble(*[_onl(10, *s) for s in _ELE_NOISO]),
                                          maxPrimVertDz=cms.double(1), primVertex=cms.uint32(0)),
        collection2=l1tGTHtSum.clone(minScalarSumPt=cms.double(_onl(320, *_HT))))
    process.pTkMuonPuppiHT12_150 = cms.Path(process.TkMuonPuppiHT12150)
    process.pTkElePuppiHT10_320 = cms.Path(process.TkElePuppiHT10320)
    algos = process.l1tGTAlgoBlockProducer.algorithms
    for name in ("pTkMuonPuppiHT12_150", "pTkElePuppiHT10_320"):
        if name not in [a.expression.value() for a in algos]:
            algos.append(cms.PSet(expression=cms.string(name)))
    return ["pTkMuonPuppiHT12_150", "pTkElePuppiHT10_320"]


def customizeHLTforHHCutPaths(process, paths=None):
    paths = HH_CUT_PATHS if paths is None else paths
    gt_paths = _add_gt_seeds(process)
    for p in paths:
        process.load(f"HLTrigger.Configuration.HLT_75e33.paths.{p}_cfi")
    if process.schedule is None:
        raise RuntimeError("customizeHLTforHHCutPaths: the process has no schedule")
    names = [x.label_() for x in process.schedule]
    # GT seeds next to the other P2GT algorithm paths (after the algo block producer path)
    pos = names.index("Phase2L1GTAlgoBlockProducer") + 1 if "Phase2L1GTAlgoBlockProducer" in names else 0
    for g in gt_paths:
        process.schedule.insert(pos, getattr(process, g))
    names = [x.label_() for x in process.schedule]
    # HLT paths before HLTriggerFinalPath, else after the last HLT_ path
    if "HLTriggerFinalPath" in names:
        pos = names.index("HLTriggerFinalPath")
    else:
        pos = max(i for i, n in enumerate(names) if n.startswith("HLT_")) + 1
    for k, p in enumerate(paths):
        process.schedule.insert(pos + k, getattr(process, p))
    return process
