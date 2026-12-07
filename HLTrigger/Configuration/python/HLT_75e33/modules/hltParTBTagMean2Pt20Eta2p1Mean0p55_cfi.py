# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltParTBTagMean2Pt20Eta2p1Mean0p55 = cms.EDFilter("HLTSumPFJetTag",
    JetTags = cms.InputTag("hltParticleTransformerONNXJetTags","probb"),
    Jets = cms.InputTag("hltPFPuppiJetForParTPt20Eta2p1"),
    MatchByDeltaR = cms.bool(True),
    MaxDeltaR = cms.double(0.1),
    MaxJetToSum = cms.int32(2),
    MaxTag = cms.double(999999.0),
    MinJetToSum = cms.int32(2),
    MinTag = cms.double(0.55),
    TriggerType = cms.int32(86),
    UseMeanValue = cms.bool(True),
    saveTags = cms.bool(True)
)

