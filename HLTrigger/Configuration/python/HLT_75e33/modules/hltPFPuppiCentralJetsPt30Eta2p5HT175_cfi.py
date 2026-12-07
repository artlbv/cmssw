# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltPFPuppiCentralJetsPt30Eta2p5HT175 = cms.EDFilter("HLTHtMhtFilter",
    htLabels = cms.VInputTag("hltPFPuppiCentralJetsPt30Eta2p5HT"),
    meffSlope = cms.vdouble(1.0),
    mhtLabels = cms.VInputTag("hltPFPuppiCentralJetsPt30Eta2p5HT"),
    minHt = cms.vdouble(175.0),
    minMeff = cms.vdouble(0.0),
    minMht = cms.vdouble(0.0),
    saveTags = cms.bool(True)
)

