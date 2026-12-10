# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltPFPuppiJetForParTPt20Eta2p1 = cms.EDProducer("HLTPFJetCollectionProducer",
    HLTObject = cms.InputTag("hltPFPuppiJetForParTSelectorPt20Eta2p1"),
    TriggerTypes = cms.vint32(86)
)

