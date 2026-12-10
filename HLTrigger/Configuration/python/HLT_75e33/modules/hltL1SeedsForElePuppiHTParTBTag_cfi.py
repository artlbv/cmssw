# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltL1SeedsForElePuppiHTParTBTag = cms.EDFilter("PathStatusFilter",
    logicalExpression = cms.string('pTkEleIsoPuppiHT_26_190 or pTkElePuppiHT10_320')
)

