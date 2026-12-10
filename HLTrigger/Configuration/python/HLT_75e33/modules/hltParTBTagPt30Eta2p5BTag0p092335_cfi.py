# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltParTBTagPt30Eta2p5BTag0p092335 = cms.EDFilter("HLTPFJetTag",
    JetTags = cms.InputTag("hltParticleTransformerONNXJetTags","probb"),
    Jets = cms.InputTag("hltPFPuppiJetForParTPt30Eta2p5"),
    MatchJetsByDeltaR = cms.bool(True),
    MaxJetDeltaR = cms.double(0.1),
    MaxTag = cms.double(999999.0),
    MinJets = cms.int32(1),
    MinTag = cms.double(0.092335),
    TriggerType = cms.int32(86),
    saveTags = cms.bool(True)
)

