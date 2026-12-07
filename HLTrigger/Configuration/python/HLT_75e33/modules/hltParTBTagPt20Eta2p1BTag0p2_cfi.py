# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltParTBTagPt20Eta2p1BTag0p2 = cms.EDFilter("HLTPFJetTag",
    JetTags = cms.InputTag("hltParticleTransformerONNXJetTags","probb"),
    Jets = cms.InputTag("hltPFPuppiJetForParTPt20Eta2p1"),
    MatchJetsByDeltaR = cms.bool(True),
    MaxJetDeltaR = cms.double(0.1),
    MaxTag = cms.double(999999.0),
    MinJets = cms.int32(1),
    MinTag = cms.double(0.2),
    TriggerType = cms.int32(86),
    saveTags = cms.bool(True)
)

