# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltParTBTagSum3Pt20Eta2p1Sum1p9984 = cms.EDFilter("HLTSumPFJetTag",
    JetTags = cms.InputTag("hltParticleTransformerONNXJetTags","probb"),
    Jets = cms.InputTag("hltPFPuppiJetForParTPt20Eta2p1"),
    MatchByDeltaR = cms.bool(True),
    MaxDeltaR = cms.double(0.1),
    MaxJetToSum = cms.int32(3),
    MaxTag = cms.double(999999.0),
    MinJetToSum = cms.int32(1),
    MinTag = cms.double(1.9984),
    TriggerType = cms.int32(86),
    UseMeanValue = cms.bool(False),
    saveTags = cms.bool(True)
)

