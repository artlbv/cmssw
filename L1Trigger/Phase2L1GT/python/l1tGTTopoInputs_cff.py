"""L1 TOPO inputs in the P2GT emulator: the tagged SC4 jets (SC4NG) as GT candidates.

customiseGTTopoInputs(process): l1tGTProducer also reads l1tSC4NGJetProducer:l1tSC4NGJets and produces
  l1tGTProducer:CL2JetsSC4NG             P2GTCandidates (hwPT, hwEta, hwPhi, hwZ0 of the GT jet word; hwQualityScore = b)
  l1tGTProducer:CL2JetsSC4NG<class>      edm::ValueMap<int>, the 8-bit hw tag score of each class (LSB 1/128)
addGTTopoInputTables(process): nano table L1GTsc4NGJet with the hw words, for the closure against the nano inputs.
"""
import FWCore.ParameterSet.Config as cms
from PhysicsTools.NanoAOD.common_cff import Var, ExtVar

SC4NG_CLASSES = ["b", "c", "uds", "g", "taup", "taun", "mu", "e"]

gtSC4NGJetsTable = cms.EDProducer(
    "SimpleP2GTCandidateFlatTableProducer",
    src=cms.InputTag("l1tGTProducer", "CL2JetsSC4NG"),
    cut=cms.string(""),
    name=cms.string("L1GTsc4NGJet"),
    doc=cms.string("GT CL2JetsSC4NG: tagged seededCone 0.4 Puppi jets (SC4NG), hw words"),
    singleton=cms.bool(False),
    extension=cms.bool(False),
    variables=cms.PSet(
        pt=Var("pt", float, precision=-1),
        eta=Var("eta", float, precision=-1),
        phi=Var("phi", float, precision=-1),
        hwPT=Var("hwPT_toInt()", int),
        hwEta=Var("hwEta_toInt()", int),
        hwPhi=Var("hwPhi_toInt()", int),
        hwZ0=Var("hwZ0_toInt()", int),
    ),
    externalVariables=cms.PSet(**{
        f"hw_{c}": ExtVar(cms.InputTag("l1tGTProducer", f"CL2JetsSC4NG{c}"), int, doc=f"hw {c} score (LSB 1/128)")
        for c in SC4NG_CLASSES}),
)

gtHtSumHwTable = cms.EDProducer(
    "SimpleP2GTCandidateFlatTableProducer",
    src=cms.InputTag("l1tGTProducer", "CL2HtSum"),
    name=cms.string("L1GTscJetSumHw"),
    doc=cms.string("GT CL2HtSum hw words"),
    singleton=cms.bool(True),
    extension=cms.bool(False),
    variables=cms.PSet(
        hwHT=Var("hwScalarSumPT_toInt()", int),
        hwMHT=Var("hwPT_toInt()", int),
        hwMHTPhi=Var("hwPhi_toInt()", int),
    ),
)


def _hwTable(src, name, fields, singleton=False):
    t = cms.EDProducer("SimpleP2GTCandidateFlatTableProducer", src=cms.InputTag("l1tGTProducer", src), name=cms.string(name),
                       doc=cms.string(f"GT {src} hw words (L1 TOPO inputs)"), singleton=cms.bool(singleton),
                       extension=cms.bool(False), variables=cms.PSet(**{f: Var(f"{f}_toInt()", int) for f in fields}))
    if not singleton:
        t.cut = cms.string("")
    return t


gtTauHwTable = _hwTable("CL2Taus", "L1GTnnTauHw", ["hwPT", "hwEta", "hwPhi", "hwQualityScore"])
gtEleHwTable = _hwTable("CL2Electrons", "L1GTtkEleHw", ["hwPT", "hwEta", "hwPhi", "hwZ0", "hwQualityFlags", "hwIsolationPT"])
gtMuHwTable = _hwTable("GMTTkMuons", "L1GTtkMuHw", ["hwPT", "hwEta", "hwPhi", "hwZ0", "hwQualityFlags", "hwIsolationPT"])
gtMetHwTable = _hwTable("CL2EtSum", "L1GTpuppiMETHw", ["hwPT"], singleton=True)


def customiseGTTopoInputs(process):
    process.l1tGTProducer.CL2JetsSC4NG = cms.InputTag("l1tSC4NGJetProducer", "l1tSC4NGJets")
    process.l1tGTProducer.CL2JetsSC4NGMax = cms.uint32(16)
    process.l1tGTProducer.CL2JetsSC4NGTagClasses = cms.vstring(*SC4NG_CLASSES)
    return process


def addGTTopoInputTables(process):
    process.gtSC4NGJetsTable = gtSC4NGJetsTable.clone()
    process.gtHtSumHwTable = gtHtSumHwTable.clone()
    process.gtTauHwTable = gtTauHwTable.clone()
    process.gtEleHwTable = gtEleHwTable.clone()
    process.gtMuHwTable = gtMuHwTable.clone()
    process.gtMetHwTable = gtMetHwTable.clone()
    process.l1tPh2NanoTask.add(process.gtSC4NGJetsTable, process.gtHtSumHwTable, process.gtTauHwTable, process.gtEleHwTable,
                               process.gtMuHwTable, process.gtMetHwTable)
    return process
