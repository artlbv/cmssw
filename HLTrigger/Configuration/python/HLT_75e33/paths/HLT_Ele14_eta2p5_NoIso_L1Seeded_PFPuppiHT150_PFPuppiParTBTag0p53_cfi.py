# HH cut-based ParT paths; written by projects/hlt-cut-paths/make_cfis.py (topo-hackathon-2026)
import FWCore.ParameterSet.Config as cms

from ..sequences.HLTBeginSequence_cfi import *
from ..sequences.HLTEndSequence_cfi import *
from ..modules.hltL1SeedsForElePuppiHTParTBTag_cfi import *
from ..sequences.HLTRawToDigiSequence_cfi import *
from ..sequences.HLTLocalrecoSequence_cfi import *
from ..sequences.HLTTICLLocalRecoSequence_cfi import *
from ..sequences.HLTDoFullUnpackingEgammaEcalL1SeededSequence_cfi import *
from ..sequences.HLTPFClusteringForEgammaL1SeededSequence_cfi import *
from ..sequences.HLTHgcalTiclPFClusteringForEgammaL1SeededSequence_cfi import *
from ..modules.hltEgammaCandidatesL1Seeded_cfi import *
from ..modules.hltEgammaCandidatesWrapperL1Seeded_cfi import *
from ..modules.hltEG14EtL1SeededFilter_cfi import *
from ..modules.hltEgammaClusterShapeL1Seeded_cfi import *
from ..modules.hltEle14NoIsoClusterShapeL1SeededFilter_cfi import *
from ..modules.hltEgammaHGCALIDVarsL1Seeded_cfi import *
from ..modules.hltEle14NoIsoClusterShapeSigmavvL1SeededFilter_cfi import *
from ..modules.hltEle14NoIsoClusterShapeSigmawwL1SeededFilter_cfi import *
from ..modules.hltEle14NoIsoHgcalHEL1SeededFilter_cfi import *
from ..sequences.HLTEGammaDoLocalHcalSequence_cfi import *
from ..sequences.HLTFastJetForEgammaSequence_cfi import *
from ..modules.hltEgammaHoverEL1Seeded_cfi import *
from ..modules.hltEle14NoIsoHEL1SeededFilter_cfi import *
from ..sequences.HLTElePixelMatchL1SeededSequence_cfi import *
from ..modules.hltEle14NoIsoPixelMatchL1SeededFilter_cfi import *
from ..modules.hltEle14NoIsoPMS2L1SeededFilter_cfi import *
from ..sequences.HLTGsfElectronL1SeededSequence_cfi import *
from ..modules.hltEle14NoIsoGsfOneOEMinusOneOPL1SeededFilter_cfi import *
from ..modules.hltEle14NoIsoGsfDetaL1SeededFilter_cfi import *
from ..modules.hltEle14NoIsoGsfDphiL1SeededFilter_cfi import *
from ..modules.hltEle14NoIsoBestGsfNLayerITL1SeededFilter_cfi import *
from ..modules.hltEle14NoIsoBestGsfChi2L1SeededFilter_cfi import *
from ..sequences.HLTTrackingSequence_cfi import *
from ..sequences.HLTMuonsSequence_cfi import *
from ..sequences.HLTParticleFlowSequence_cfi import *
from ..sequences.HLTAK4PFPuppiJetsReconstruction_cfi import *
from ..modules.hltPFPuppiCentralJetsPt30Eta2p5HT_cfi import *
from ..modules.hltPFPuppiCentralJetsPt30Eta2p5HT150_cfi import *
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
from ..modules.hltParTBTagPt30Eta2p5BTag0p53_cfi import *
from ..modules.hltEle14NoIsoParTBJet0p53DR0p4_cfi import *

HLT_Ele14_eta2p5_NoIso_L1Seeded_PFPuppiHT150_PFPuppiParTBTag0p53 = cms.Path(
    HLTBeginSequence
    + hltL1SeedsForElePuppiHTParTBTag
    + HLTRawToDigiSequence
    + HLTLocalrecoSequence
    + HLTTICLLocalRecoSequence
    + HLTDoFullUnpackingEgammaEcalL1SeededSequence
    + HLTPFClusteringForEgammaL1SeededSequence
    + HLTHgcalTiclPFClusteringForEgammaL1SeededSequence
    + hltEgammaCandidatesL1Seeded
    + hltEgammaCandidatesWrapperL1Seeded
    + hltEG14EtL1SeededFilter
    + hltEgammaClusterShapeL1Seeded
    + hltEle14NoIsoClusterShapeL1SeededFilter
    + hltEgammaHGCALIDVarsL1Seeded
    + hltEle14NoIsoClusterShapeSigmavvL1SeededFilter
    + hltEle14NoIsoClusterShapeSigmawwL1SeededFilter
    + hltEle14NoIsoHgcalHEL1SeededFilter
    + HLTEGammaDoLocalHcalSequence
    + HLTFastJetForEgammaSequence
    + hltEgammaHoverEL1Seeded
    + hltEle14NoIsoHEL1SeededFilter
    + HLTElePixelMatchL1SeededSequence
    + hltEle14NoIsoPixelMatchL1SeededFilter
    + hltEle14NoIsoPMS2L1SeededFilter
    + HLTGsfElectronL1SeededSequence
    + hltEle14NoIsoGsfOneOEMinusOneOPL1SeededFilter
    + hltEle14NoIsoGsfDetaL1SeededFilter
    + hltEle14NoIsoGsfDphiL1SeededFilter
    + hltEle14NoIsoBestGsfNLayerITL1SeededFilter
    + hltEle14NoIsoBestGsfChi2L1SeededFilter
    + HLTTrackingSequence
    + HLTMuonsSequence
    + HLTParticleFlowSequence
    + HLTAK4PFPuppiJetsReconstruction
    + hltPFPuppiCentralJetsPt30Eta2p5HT
    + hltPFPuppiCentralJetsPt30Eta2p5HT150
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
    + hltParTBTagPt30Eta2p5BTag0p53
    + hltEle14NoIsoParTBJet0p53DR0p4
    + HLTEndSequence
)
