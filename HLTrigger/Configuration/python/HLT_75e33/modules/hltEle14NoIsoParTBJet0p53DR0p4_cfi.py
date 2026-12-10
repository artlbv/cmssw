# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltEle14NoIsoParTBJet0p53DR0p4 = cms.EDFilter("HLT2PhotonPFJet",
    MaxDelR = cms.double(1000000.0),
    MaxDeta = cms.double(-1.0),
    MaxDphi = cms.double(-1.0),
    MaxMinv = cms.double(-1.0),
    MaxPt = cms.double(-1.0),
    MinDelR = cms.double(0.4),
    MinDeta = cms.double(1.0),
    MinDphi = cms.double(1.0),
    MinMinv = cms.double(1.0),
    MinN = cms.int32(1),
    MinPt = cms.double(1.0),
    inputTag1 = cms.InputTag("hltEle14NoIsoBestGsfChi2L1SeededFilter"),
    inputTag2 = cms.InputTag("hltParTBTagPt30Eta2p5BTag0p53"),
    originTag1 = cms.VInputTag("hltEgammaCandidatesL1Seeded"),
    originTag2 = cms.VInputTag("hltPFPuppiJetForParTPt30Eta2p5"),
    saveTags = cms.bool(True),
    triggerType1 = cms.int32(81),
    triggerType2 = cms.int32(86)
)

