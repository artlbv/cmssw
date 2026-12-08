"""L1 TOPO conditions in the P2GT menu (projects/l1-topo-p2gt of the topo-hackathon-2026 repository).

customiseGTTopoMenu(process):
  - customiseGTTopoInputs (the SC4NG GT jets with their tag scores, l1tGTTopoInputs_cff)
  - one L1GTTopoBDTCond per TOPO in TOPOS, its path p<name> and the algo-block entry p<name>
  - nano: table L1TopoScore with the BDT margin of every TOPO (float, every event); the bits come as L1_p<name> through
    the P2GTTriggerResultsConverter like every other algorithm
The HLT seed "L1 menu AND TOPO" is formed at HLT (PathStatusFilter on the algo-block paths), not in the algo block.
Threshold: "threshold" of the conifer JSON (avg_cal scheme, projects/l1-topo-p2gt/calibrate.py) unless TOPOS gives one.
"""
import json, os
import FWCore.ParameterSet.Config as cms
from L1Trigger.Phase2L1GT.l1tGTScales import scale_parameter
from L1Trigger.Phase2L1GT.l1tGTTopoInputs_cff import SC4NG_CLASSES, customiseGTTopoInputs

MODEL_DIR = "L1Trigger/Phase2L1GT/data"          # FileInPath-relative (conifer JSONs); an absolute path also works


def _resolve(path):
    """Python twin of edm::FileInPath for reading the threshold: absolute paths as is, else the first match on
    CMSSW_SEARCH_PATH (local release before the base release)."""
    if os.path.isabs(path):
        return path
    for d in os.environ.get("CMSSW_SEARCH_PATH", "").split(":"):
        f = os.path.join(d, path)
        if d and os.path.exists(f):
            return f
    raise FileNotFoundError(f"{path} not found on CMSSW_SEARCH_PATH")

ngJets = cms.PSet(alias=cms.string("ng"), type=cms.string("jet"), tag=cms.InputTag("l1tGTProducer", "CL2JetsSC4NG"),
                  tagClasses=cms.vstring(*SC4NG_CLASSES), maxObjects=cms.uint32(16), minPt=cms.double(0), maxAbsEta=cms.double(0))
nnTaus = cms.PSet(alias=cms.string("tau"), type=cms.string("tau"), tag=cms.InputTag("l1tGTProducer", "CL2Taus"),
                  tagClasses=cms.vstring(), maxObjects=cms.uint32(12), minPt=cms.double(0), maxAbsEta=cms.double(0))
tkMuons = cms.PSet(alias=cms.string("mu"), type=cms.string("muon"), tag=cms.InputTag("l1tGTProducer", "GMTTkMuons"),
                   tagClasses=cms.vstring(), maxObjects=cms.uint32(12), minPt=cms.double(0), maxAbsEta=cms.double(0))
# electrons: pT > 5 GeV as the nano L1tkElectron table the bbtautau models were trained on
tkElectrons = cms.PSet(alias=cms.string("ele"), type=cms.string("electron"), tag=cms.InputTag("l1tGTProducer", "CL2Electrons"),
                       tagClasses=cms.vstring(), maxObjects=cms.uint32(12), minPt=cms.double(5), maxAbsEta=cms.double(0))

# name -> (conifer JSON, collections, threshold or None = the JSON threshold)
# Since 2026-12-08: every model without met / mht (projects/l1-topo-p2gt/nomet.py, nomet_final.py); thresholds at the rate
# that recovers the previous model's TOPO-only efficiency (avg_cal). The previous models (with met / mht) are the
# *_avg_conifer.json without "nomet" in data/.
TOPOS = {
    "TopoHH4b": (f"{MODEL_DIR}/l1topo_hh4b_n300_d5nomet_avg_conifer.json", [ngJets], None),
    # HH -> bbtautau, retrained at GT precision (as trained: ~1250-2050 trees per fold; too large for firmware, README)
    "TopoHHbbttHad": (f"{MODEL_DIR}/l1topo_had_gtnomet_avg_conifer.json", [ngJets, nnTaus], None),
    "TopoHHbbttMu": (f"{MODEL_DIR}/l1topo_mu_gtnomet_avg_conifer.json", [ngJets, nnTaus, tkMuons], None),
    "TopoHHbbttEle": (f"{MODEL_DIR}/l1topo_ele_gtnomet_avg_conifer.json", [ngJets, nnTaus, tkElectrons], None),
    # projects/topo-hh-combined (300 trees x depth 5 per fold, trim inputs: |eta|, no absolute phi, no met / mht).
    # Two alternatives (user's choice): (a) two models: TopoHH4bTrim OR TopoHHbbttMulti; (b) one binary all-HH: TopoHHAll.
    "TopoHH4bTrim": (f"{MODEL_DIR}/l1topo_combined_4b_trimnomet_n300d5_avg_conifer.json", [ngJets], None),
    "TopoHHbbttMulti": (f"{MODEL_DIR}/l1topo_combined_multi_trimnomet_n300d5_avg_conifer.json", [ngJets, nnTaus, tkMuons, tkElectrons], None),
    "TopoHHAll": (f"{MODEL_DIR}/l1topo_combined_B_trimnomet_n300d5_avg_conifer.json", [ngJets, nnTaus, tkMuons, tkElectrons], None),
}


def topoCond(model, collections, threshold=None):
    if threshold is None:
        threshold = json.load(open(_resolve(model)))["threshold"]   # avg_cal (calibrate.py)
    return cms.EDFilter(
        "L1GTTopoBDTCond",
        scales=scale_parameter,
        collections=cms.VPSet(*[c.clone() for c in collections]),
        htSumTag=cms.InputTag("l1tGTProducer", "CL2HtSum"),
        etSumTag=cms.InputTag("l1tGTProducer", "CL2EtSum"),
        primVertTag=cms.InputTag("l1tGTProducer", "GTTPrimaryVert"),
        model=cms.string(model),
        xgboostModel=cms.string(""),
        threshold=cms.double(threshold),
    )


def customiseGTTopoMenu(process, topos=None):
    process = customiseGTTopoInputs(process)
    topos = TOPOS if topos is None else topos
    scoreVars = cms.PSet()
    for name, (model, colls, thr) in topos.items():
        setattr(process, name, topoCond(model, colls, thr))
        path = cms.Path(getattr(process, name))
        setattr(process, f"p{name}", path)
        process.l1tGTAlgoBlockProducer.algorithms.append(cms.PSet(expression=cms.string(f"p{name}")))
        if process.schedule is not None:
            process.schedule.insert(process.schedule.index(process.Phase2L1GTAlgoBlockProducer), path)
        setattr(scoreVars, name, cms.PSet(src=cms.InputTag(name, "score"), type=cms.string("float"),
                                          doc=cms.string(f"L1 TOPO {name}: BDT margin (fixed point)")))
    if hasattr(process, "l1tPh2NanoTask"):
        process.l1TopoScoreTable = cms.EDProducer("GlobalVariablesTableProducer", name=cms.string("L1TopoScore"),
                                                  variables=scoreVars)
        process.l1tPh2NanoTask.add(process.l1TopoScoreTable)
    return process
