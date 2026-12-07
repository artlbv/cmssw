# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

from ..sequences.HLTBeginSequence_cfi import *
from ..sequences.HLTEndSequence_cfi import *
from ..modules.hltL1SeedsForHHbbttCutPaths_cfi import *
from ..sequences.HLTRawToDigiSequence_cfi import *
from ..sequences.HLTLocalrecoSequence_cfi import *
from ..sequences.HLTTICLLocalRecoSequence_cfi import *
from ..sequences.HLTTrackingSequence_cfi import *
from ..sequences.HLTMuonsSequence_cfi import *
from ..sequences.HLTParticleFlowSequence_cfi import *
from ..sequences.HLTAK4PFPuppiJetsReconstruction_cfi import *
from ..modules.hltPFPuppiCentralJetQuad20MaxEta2p5_cfi import *
from ..modules.hltPFPuppiJetForBtagSelectorPt30Eta2p5_cfi import *
from ..modules.hltDeepInclusiveVertexFinderPF_cfi import *
from ..modules.hltDeepInclusiveSecondaryVerticesPF_cfi import *
from ..modules.hltDeepTrackVertexArbitratorPF_cfi import *
from ..modules.hltDeepInclusiveMergedVerticesPF_cfi import *
from ..modules.hltPrimaryVertexAssociation_cfi import *
from ..modules.hltParticleTransformerAK4TagInfos_cfi import *
from ..modules.hltParticleTransformerONNXJetTags_cfi import *
from ..modules.hltParticleTransformerDiscriminatorsJetTags_cfi import *
from ..modules.hltPFPuppiJetForParTSelectorPt20Eta2p1_cfi import *
from ..modules.hltPFPuppiJetForParTPt20Eta2p1_cfi import *
from ..modules.hltParTTauhTagPt20Eta2p1Tauh0p5_cfi import *
from ..modules.hltParTBTagPt20Eta2p1BTag0p2_cfi import *
from ..modules.hltParTTauhBTagJetPairDR0p4_cfi import *

HLT_QuadPFPuppiJet20_2p5_PFPuppiParTTauh0p5_PFPuppiParTBTag0p2_DR0p4 = cms.Path(
    HLTBeginSequence
    + hltL1SeedsForHHbbttCutPaths
    + HLTRawToDigiSequence
    + HLTLocalrecoSequence
    + HLTTICLLocalRecoSequence
    + HLTTrackingSequence
    + HLTMuonsSequence
    + HLTParticleFlowSequence
    + HLTAK4PFPuppiJetsReconstruction
    + hltPFPuppiCentralJetQuad20MaxEta2p5
    + hltPFPuppiJetForBtagSelectorPt30Eta2p5
    + hltDeepInclusiveVertexFinderPF
    + hltDeepInclusiveSecondaryVerticesPF
    + hltDeepTrackVertexArbitratorPF
    + hltDeepInclusiveMergedVerticesPF
    + hltPrimaryVertexAssociation
    + hltParticleTransformerAK4TagInfos
    + hltParticleTransformerONNXJetTags
    + hltParticleTransformerDiscriminatorsJetTags
    + hltPFPuppiJetForParTSelectorPt20Eta2p1
    + hltPFPuppiJetForParTPt20Eta2p1
    + hltParTTauhTagPt20Eta2p1Tauh0p5
    + hltParTBTagPt20Eta2p1BTag0p2
    + hltParTTauhBTagJetPairDR0p4
    + HLTEndSequence
)
