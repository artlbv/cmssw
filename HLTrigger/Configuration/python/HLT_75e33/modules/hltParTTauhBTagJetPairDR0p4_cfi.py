# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltParTTauhBTagJetPairDR0p4 = cms.EDFilter("HLT2PFJetPFJet",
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
    inputTag1 = cms.InputTag("hltParTTauhTagPt20Eta2p1Tauh0p5"),
    inputTag2 = cms.InputTag("hltParTBTagPt20Eta2p1BTag0p2"),
    originTag1 = cms.VInputTag("hltPFPuppiJetForParTPt20Eta2p1"),
    originTag2 = cms.VInputTag("hltPFPuppiJetForParTPt20Eta2p1"),
    saveTags = cms.bool(True),
    triggerType1 = cms.int32(84),
    triggerType2 = cms.int32(86)
)

