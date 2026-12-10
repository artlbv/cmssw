# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

hltL1SeedsForHH4bCutPaths = cms.EDFilter("PathStatusFilter",
    logicalExpression = cms.string('pDoublePuppiJet112_112 or pPuppiHT450 or ( pPuppiHT400 and pQuadJet70_55_40_40 )')
)

