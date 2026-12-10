/** \class L1TopoFloatEmulator
 *
 *  Floating-point emulation, at HLT, of the Phase-2 L1 TOPO seed (agent L's P2GT condition, projects/l1-topo-p2gt):
 *  the same features at GT precision, parsed from the model JSON with the shared TOPO grammar (TopoFeatureGrammar.h),
 *  evaluated with the float fold models; the score is the mean margin of the folds (the GT condition evaluates the same
 *  average as one fixed-point BDT). Until the GT bit exists, this producer + HLTFloatThresholdFilter is the seed.
 *
 *  Inputs, all at GT precision (hw integers x LSB, as projects/l1-topo-p2gt/gtfeat.py build_hw):
 *    ng    SC4NG jets (l1t::PFJetCollection l1tSC4NGJetProducer:l1tSC4NGJets, which the stock GT does not receive): the
 *          GT jet word (l1gt::Jet::unpack(getHWJetGT())) of the first `maxInputJets` jets in input order:
 *          pt (1/32 GeV) eta phi (pi/4096) b c uds g taup taun mu e (8-bit tag scores, 1/128), tau = taup + taun,
 *          ratio = floor(4096 b / (b + c + uds + g)) / 4096 (0 if the sum is 0)
 *    tau   GT CL2Taus: pt eta phi, chargedIso = hwQualityScore / 1024
 *    mu    GT GMTTkMuons: pt eta phi, hwQual = hwQualityFlags, iso = hwIsolationPT x 0.25 GeV (6-bit word),
 *          reliso = floor(8192 iso_hw / pt_hw) / 1024, dz = |4 hwZ0 - 5 hwZ0(PV)| / 12800 cm (the GMT z0 is 1.25x too
 *          large; the studies use z0 / 1.25)
 *    ele   GT CL2Electrons: pt eta phi, eleId = bit 1 of hwQualityFlags, relIso = floor(8192 iso_hw / pt_hw) / 1024,
 *          dz = |hwZ0 - hwZ0(PV)| / 2560 cm
 *    ht, mht  GT CL2HtSum hwScalarSumPT, hwPT (1/32 GeV); met: GT CL2EtSum hwPT;  PV: GT GTTPrimaryVert[0]
 *  Every collection is sorted by hwPT (descending, stable); optional object cut hwPT > floor(minPt * 32).
 *  Products: float "score" (mean margin); float "prefilter" = score, or +1e9 if any of `bypassAlgos` fired (decisionFinal
 *  of the P2GT algo blocks): with HLTFloatThresholdFilter, "tight L1 TOPO unless a PF-building seed fired".
 *
 *  Author: agent H, ML@L1 hackathon 2026 (projects/hlt-topo-paths).
 */

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "DataFormats/L1TParticleFlow/interface/PFJet.h"
#include "DataFormats/L1TParticleFlow/interface/gt_datatypes.h"
#include "DataFormats/L1Trigger/interface/P2GTAlgoBlock.h"
#include "DataFormats/L1Trigger/interface/P2GTCandidate.h"
#include "FWCore/Framework/interface/Event.h"
#include "FWCore/Framework/interface/EventSetup.h"
#include "FWCore/Framework/interface/global/EDProducer.h"
#include "FWCore/MessageLogger/interface/MessageLogger.h"
#include "FWCore/ParameterSet/interface/ConfigurationDescriptions.h"
#include "FWCore/ParameterSet/interface/FileInPath.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"
#include "FWCore/ParameterSet/interface/ParameterSetDescription.h"
#include "FWCore/Utilities/interface/Exception.h"
#include "FWCore/Utilities/interface/InputTag.h"
#include "RecoML/Topology/interface/TopoFeatureFiller.h"
#include "RecoML/Topology/interface/TopoFeatureGrammar.h"
#include "RecoML/Topology/interface/TopoXGBEnsemble.h"

namespace {
  constexpr double kPtLSB = 1. / 32, kAngleLSB = M_PI / 4096, kTagLSB = 1. / 128;
  const std::vector<std::string> kTagClasses = {"b", "c", "uds", "g", "taup", "taun", "mu", "e"};

  std::string resolvePath(const std::string& p) {
    if (!p.empty() && p.front() == '/')
      return p;
    return edm::FileInPath(p).fullPath();
  }

  /// hw-valued object: hwPT first (sort key), then the fields
  struct HwObj {
    int hwPT;
    std::vector<double> v;  // physical values of the collection's fields
  };

  topo::ObjectTable table(std::vector<std::string> fields, std::vector<HwObj>& objs, int minHwPT) {
    std::stable_sort(objs.begin(), objs.end(), [](const HwObj& a, const HwObj& b) { return a.hwPT > b.hwPT; });
    topo::ObjectTable t(std::move(fields));
    for (auto& o : objs)
      if (o.hwPT > minHwPT)
        t.rows.push_back(std::move(o.v));
    return t;
  }
}  // namespace

class L1TopoFloatEmulator : public edm::global::EDProducer<> {
public:
  explicit L1TopoFloatEmulator(edm::ParameterSet const&);
  static void fillDescriptions(edm::ConfigurationDescriptions&);

private:
  void produce(edm::StreamID, edm::Event&, edm::EventSetup const&) const override;

  std::unique_ptr<topo::XGBEnsemble> ensemble_;
  std::unique_ptr<topo::FeatureFiller> filler_;
  std::set<std::string> used_;  // collections / globals the model uses
  const edm::EDGetTokenT<std::vector<l1t::PFJet>> sc4ngToken_;
  const unsigned maxInputJets_;
  const edm::EDGetTokenT<l1t::P2GTCandidateCollection> tauToken_, muToken_, eleToken_, htToken_, metToken_, pvToken_;
  std::map<std::string, int> minHwPT_;
  const std::vector<std::string> bypassAlgos_;
  edm::EDGetTokenT<l1t::P2GTAlgoBlockMap> algoToken_;
  const edm::EDPutTokenT<float> scoreToken_, prefilterToken_;
};

L1TopoFloatEmulator::L1TopoFloatEmulator(edm::ParameterSet const& cfg)
    : sc4ngToken_(consumes(cfg.getParameter<edm::InputTag>("sc4ngJets"))),
      maxInputJets_(cfg.getParameter<unsigned>("maxInputJets")),
      tauToken_(consumes(cfg.getParameter<edm::InputTag>("taus"))),
      muToken_(consumes(cfg.getParameter<edm::InputTag>("muons"))),
      eleToken_(consumes(cfg.getParameter<edm::InputTag>("electrons"))),
      htToken_(consumes(cfg.getParameter<edm::InputTag>("htSum"))),
      metToken_(consumes(cfg.getParameter<edm::InputTag>("etSum"))),
      pvToken_(consumes(cfg.getParameter<edm::InputTag>("primaryVertices"))),
      bypassAlgos_(cfg.getParameter<std::vector<std::string>>("bypassAlgos")),
      scoreToken_(produces<float>("score")),
      prefilterToken_(produces<float>("prefilter")) {
  if (!bypassAlgos_.empty())
    algoToken_ = consumes(cfg.getParameter<edm::InputTag>("algoBlocks"));
  std::vector<std::string> files;
  for (const auto& f : cfg.getParameter<std::vector<std::string>>("modelFiles"))
    files.push_back(resolvePath(f));
  ensemble_ = std::make_unique<topo::XGBEnsemble>(files);

  topo::FeatureSchema schema;
  schema.collections["ng"] = {"pt", "eta", "phi", "tau", "ratio"};
  for (const auto& c : kTagClasses)
    schema.collections["ng"].insert(c);
  schema.collections["tau"] = {"pt", "eta", "phi", "chargedIso"};
  schema.collections["mu"] = {"pt", "eta", "phi", "hwQual", "iso", "reliso", "dz"};
  schema.collections["ele"] = {"pt", "eta", "phi", "eleId", "relIso", "dz"};
  schema.globals = {"ht", "mht", "met"};
  std::vector<topo::FeatureSpec> specs;
  try {
    specs = topo::parseFeatures(ensemble_->featureNames(), schema);
  } catch (std::exception const& e) {
    throw cms::Exception("Configuration") << "L1TopoFloatEmulator: model " << files[0] << ": " << e.what();
  }
  for (const auto& s : specs)
    used_.insert(s.kind == topo::FeatureKind::Global ? s.name : s.coll);
  for (const auto& p : cfg.getParameter<std::vector<edm::ParameterSet>>("objectCuts"))
    minHwPT_[p.getParameter<std::string>("collection")] = int(std::floor(p.getParameter<double>("minPt") / kPtLSB + 1e-9));
  filler_ = std::make_unique<topo::FeatureFiller>(specs, 0.);
}

void L1TopoFloatEmulator::produce(edm::StreamID, edm::Event& iEvent, edm::EventSetup const&) const {
  std::map<std::string, topo::ObjectTable> colls;
  auto minHw = [&](const std::string& c) {
    auto it = minHwPT_.find(c);
    return it == minHwPT_.end() ? -1 : it->second;
  };

  if (used_.count("ng")) {
    std::vector<HwObj> o;
    const auto& jets = iEvent.get(sc4ngToken_);
    for (size_t i = 0; i < jets.size() && i < maxInputJets_; ++i) {
      const l1gt::Jet gj = l1gt::Jet::unpack(jets[i].getHWJetGT());
      const int pt = gj.v3.pt.V.to_int();
      std::vector<int> tag(l1gt::Jet::NTagFields);
      for (unsigned k = 0; k < l1gt::Jet::NTagFields; ++k)
        tag[k] = gj.hwTagScores[k].V.to_int();
      const int S = tag[0] + tag[1] + tag[2] + tag[3];
      std::vector<double> v = {pt * kPtLSB, gj.v3.eta.V.to_int() * kAngleLSB, gj.v3.phi.V.to_int() * kAngleLSB,
                               (tag[4] + tag[5]) * kTagLSB, S > 0 ? std::floor(tag[0] * 4096. / S) / 4096. : 0.};
      for (unsigned k = 0; k < kTagClasses.size(); ++k)
        v.push_back(tag[k] * kTagLSB);
      o.push_back({pt, std::move(v)});
    }
    std::vector<std::string> f = {"pt", "eta", "phi", "tau", "ratio"};
    f.insert(f.end(), kTagClasses.begin(), kTagClasses.end());
    colls.emplace("ng", table(f, o, minHw("ng")));
  }
  int pvZ0 = 0;
  if (used_.count("mu") || used_.count("ele")) {
    const auto& pv = iEvent.get(pvToken_);
    pvZ0 = pv.empty() ? 0 : pv[0].hwZ0_toInt();
  }
  auto basic = [](const l1t::P2GTCandidate& c) {
    return std::vector<double>{c.hwPT_toInt() * kPtLSB, c.hwEta_toInt() * kAngleLSB, c.hwPhi_toInt() * kAngleLSB};
  };
  if (used_.count("tau")) {
    std::vector<HwObj> o;
    for (const auto& c : iEvent.get(tauToken_)) {
      auto v = basic(c);
      v.push_back(c.hwQualityScore_toInt() / 1024.);
      o.push_back({c.hwPT_toInt(), std::move(v)});
    }
    colls.emplace("tau", table({"pt", "eta", "phi", "chargedIso"}, o, minHw("tau")));
  }
  if (used_.count("mu")) {
    std::vector<HwObj> o;
    for (const auto& c : iEvent.get(muToken_)) {
      const int pt = c.hwPT_toInt(), iso = c.hwIsolationPT_toInt();
      auto v = basic(c);
      v.push_back(c.hwQualityFlags_toInt());
      v.push_back(iso * 0.25);
      v.push_back(pt > 0 ? std::floor(8192. * iso / pt) / 1024. : 0.);
      v.push_back(std::abs(4 * c.hwZ0_toInt() - 5 * pvZ0) / 12800.);
      o.push_back({pt, std::move(v)});
    }
    colls.emplace("mu", table({"pt", "eta", "phi", "hwQual", "iso", "reliso", "dz"}, o, minHw("mu")));
  }
  if (used_.count("ele")) {
    std::vector<HwObj> o;
    for (const auto& c : iEvent.get(eleToken_)) {
      const int pt = c.hwPT_toInt(), iso = c.hwIsolationPT_toInt();
      auto v = basic(c);
      v.push_back((c.hwQualityFlags_toInt() >> 1) & 1);
      v.push_back(pt > 0 ? std::floor(8192. * iso / pt) / 1024. : 0.);
      v.push_back(std::abs(c.hwZ0_toInt() - pvZ0) / 2560.);
      o.push_back({pt, std::move(v)});
    }
    colls.emplace("ele", table({"pt", "eta", "phi", "eleId", "relIso", "dz"}, o, minHw("ele")));
  }
  std::map<std::string, double> globals;
  if (used_.count("ht") || used_.count("mht")) {
    const auto& h = iEvent.get(htToken_);
    globals["ht"] = h.empty() ? 0. : h[0].hwScalarSumPT_toInt() * kPtLSB;
    globals["mht"] = h.empty() ? 0. : h[0].hwPT_toInt() * kPtLSB;
  }
  if (used_.count("met")) {
    const auto& m = iEvent.get(metToken_);
    globals["met"] = m.empty() ? 0. : m[0].hwPT_toInt() * kPtLSB;
  }

  std::vector<float> x;
  filler_->fill(colls, globals, x);
  const float score = ensemble_->margin(x);
  float pre = score;
  if (!bypassAlgos_.empty()) {
    const auto& blocks = iEvent.get(algoToken_);
    for (const auto& a : bypassAlgos_) {
      auto it = blocks.find(a);
      if (it == blocks.end())
        throw cms::Exception("Configuration") << "L1TopoFloatEmulator: unknown P2GT algo " << a;
      if (it->second.decisionFinal())
        pre = 1e9f;
    }
  }
  LogDebug("L1TopoFloatEmulator").log([&](auto& log) {
    for (size_t i = 0; i < x.size(); ++i)
      log << " " << filler_->specs()[i].name << "=" << x[i];
    log << " -> margin " << score;
  });
  iEvent.emplace(scoreToken_, score);
  iEvent.emplace(prefilterToken_, pre);
}

void L1TopoFloatEmulator::fillDescriptions(edm::ConfigurationDescriptions& descriptions) {
  edm::ParameterSetDescription desc;
  desc.add<std::vector<std::string>>("modelFiles", {})->setComment("fold models; score = mean margin");
  desc.add<edm::InputTag>("sc4ngJets", edm::InputTag("l1tSC4NGJetProducer", "l1tSC4NGJets"));
  desc.add<unsigned>("maxInputJets", 16)->setComment("SC4NG jets taken in input order (as CL2JetsSC4NGMax of the GT)");
  desc.add<edm::InputTag>("taus", edm::InputTag("l1tGTProducer", "CL2Taus"));
  desc.add<edm::InputTag>("muons", edm::InputTag("l1tGTProducer", "GMTTkMuons"));
  desc.add<edm::InputTag>("electrons", edm::InputTag("l1tGTProducer", "CL2Electrons"));
  desc.add<edm::InputTag>("htSum", edm::InputTag("l1tGTProducer", "CL2HtSum"));
  desc.add<edm::InputTag>("etSum", edm::InputTag("l1tGTProducer", "CL2EtSum"));
  desc.add<edm::InputTag>("primaryVertices", edm::InputTag("l1tGTProducer", "GTTPrimaryVert"));
  edm::ParameterSetDescription cut;
  cut.add<std::string>("collection", "ele");
  cut.add<double>("minPt", 5.)->setComment("hwPT > floor(minPt * 32)");
  std::vector<edm::ParameterSet> defCuts(1);
  defCuts[0].addParameter<std::string>("collection", "ele");
  defCuts[0].addParameter<double>("minPt", 5.);
  desc.addVPSet("objectCuts", cut, defCuts);
  desc.add<std::vector<std::string>>("bypassAlgos", {})
      ->setComment("P2GT algos: if any fired (decisionFinal), the 'prefilter' output is +1e9");
  desc.add<edm::InputTag>("algoBlocks", edm::InputTag("l1tGTAlgoBlockProducer"));
  descriptions.addWithDefaultLabel(desc);
}

#include "FWCore/Framework/interface/MakerMacros.h"
DEFINE_FWK_MODULE(L1TopoFloatEmulator);
