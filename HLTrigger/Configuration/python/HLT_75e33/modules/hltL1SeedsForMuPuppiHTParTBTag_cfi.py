# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltL1SeedsForMuPuppiHTParTBTag = cms.EDFilter("PathStatusFilter",
    logicalExpression = cms.string('pTkMuonPuppiHT6_320 or pTkMuonPuppiHT12_150')
)

