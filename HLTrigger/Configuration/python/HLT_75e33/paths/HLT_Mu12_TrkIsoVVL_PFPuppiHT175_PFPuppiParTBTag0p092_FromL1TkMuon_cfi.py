# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

from ..sequences.HLTBeginSequence_cfi import *
from ..sequences.HLTEndSequence_cfi import *
from ..modules.hltL1SeedsForMuPuppiHTParTBTag_cfi import *
from ..sequences.HLTRawToDigiSequence_cfi import *
from ..sequences.HLTLocalrecoSequence_cfi import *
from ..sequences.HLTTICLLocalRecoSequence_cfi import *
from ..sequences.HLTTrackingSequence_cfi import *
from ..sequences.HLTMuonsSequence_cfi import *
from ..modules.hltL3fL1TkMuPuppiHTL3Filtered12_cfi import *
from ..sequences.HLTPhase2L3MuonGeneralTracksSequence_cfi import *
from ..modules.hltPhase2L3MuonsTrkIsoRegionalNewdR0p3dRVeto0p005dz0p25dr0p20ChisqInfPtMin0p0Cut0p4_cfi import *
from ..modules.hltL3fL1TkMuPuppiHTL3f12RelTrkIsoFiltered0p4_cfi import *
from ..sequences.HLTParticleFlowSequence_cfi import *
from ..sequences.HLTAK4PFPuppiJetsReconstruction_cfi import *
from ..modules.hltPFPuppiCentralJetsPt30Eta2p5HT_cfi import *
from ..modules.hltPFPuppiCentralJetsPt30Eta2p5HT175_cfi import *
from ..modules.hltPFPuppiJetForBtagSelectorPt30Eta2p5_cfi import *
from ..modules.hltDeepInclusiveVertexFinderPF_cfi import *
from ..modules.hltDeepInclusiveSecondaryVerticesPF_cfi import *
from ..modules.hltDeepTrackVertexArbitratorPF_cfi import *
from ..modules.hltDeepInclusiveMergedVerticesPF_cfi import *
from ..modules.hltPrimaryVertexAssociation_cfi import *
from ..modules.hltParticleTransformerAK4TagInfos_cfi import *
from ..modules.hltParticleTransformerONNXJetTags_cfi import *
from ..modules.hltParticleTransformerDiscriminatorsJetTags_cfi import *
from ..modules.hltPFPuppiJetForParTSelectorPt30Eta2p5_cfi import *
from ..modules.hltPFPuppiJetForParTPt30Eta2p5_cfi import *
from ..modules.hltParTBTagPt30Eta2p5BTag0p092335_cfi import *
from ..modules.hltMu12TrkIsoParTBJet0p092335DR0p4_cfi import *

HLT_Mu12_TrkIsoVVL_PFPuppiHT175_PFPuppiParTBTag0p092_FromL1TkMuon = cms.Path(
    HLTBeginSequence
    + hltL1SeedsForMuPuppiHTParTBTag
    + HLTRawToDigiSequence
    + HLTLocalrecoSequence
    + HLTTICLLocalRecoSequence
    + HLTTrackingSequence
    + HLTMuonsSequence
    + hltL3fL1TkMuPuppiHTL3Filtered12
    + HLTPhase2L3MuonGeneralTracksSequence
    + hltPhase2L3MuonsTrkIsoRegionalNewdR0p3dRVeto0p005dz0p25dr0p20ChisqInfPtMin0p0Cut0p4
    + hltL3fL1TkMuPuppiHTL3f12RelTrkIsoFiltered0p4
    + HLTParticleFlowSequence
    + HLTAK4PFPuppiJetsReconstruction
    + hltPFPuppiCentralJetsPt30Eta2p5HT
    + hltPFPuppiCentralJetsPt30Eta2p5HT175
    + hltPFPuppiJetForBtagSelectorPt30Eta2p5
    + hltDeepInclusiveVertexFinderPF
    + hltDeepInclusiveSecondaryVerticesPF
    + hltDeepTrackVertexArbitratorPF
    + hltDeepInclusiveMergedVerticesPF
    + hltPrimaryVertexAssociation
    + hltParticleTransformerAK4TagInfos
    + hltParticleTransformerONNXJetTags
    + hltParticleTransformerDiscriminatorsJetTags
    + hltPFPuppiJetForParTSelectorPt30Eta2p5
    + hltPFPuppiJetForParTPt30Eta2p5
    + hltParTBTagPt30Eta2p5BTag0p092335
    + hltMu12TrkIsoParTBJet0p092335DR0p4
    + HLTEndSequence
)
