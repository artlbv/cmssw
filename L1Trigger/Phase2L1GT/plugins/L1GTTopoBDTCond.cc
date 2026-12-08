// L1 TOPO condition: a fixed-point BDT (conifer) on the leading GT objects of the configured collections and the event
// sums, with a cut on its score (the margin). One class for every TOPO flavour: the model file fixes the features (by
// name, see L1GTTopoFeatures.h), the configuration maps the collection aliases to GT collections.
//
// Fixed point: inputs T = ap_fixed<24,24> (the GT hw integers), scores U = ap_fixed<18,6> (12 fractional bits). The conifer
// JSON must be written for these types (thresholds in hw units, leaves on the 2^-12 grid; projects/l1-topo-p2gt/fixedpoint.py).
// The event sums (CL2HtSum: ht, mht; CL2EtSum: met) and the GT vertex (dz) are consumed only if the model uses them.
// Products: "score" (float, the BDT margin, every event) and, if the condition passes, the P2GTCandidateVectorRef of the
// objects that entered the features (GT convention of the other conditions).

#include "FWCore/Framework/interface/Event.h"
#include "FWCore/Framework/interface/global/EDFilter.h"
#include "FWCore/Framework/interface/MakerMacros.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"
#include "FWCore/ParameterSet/interface/ConfigurationDescriptions.h"
#include "FWCore/ParameterSet/interface/ParameterSetDescription.h"
#include "FWCore/ParameterSet/interface/FileInPath.h"
#include "FWCore/Utilities/interface/EDGetToken.h"
#include "FWCore/Utilities/interface/Exception.h"
#include "DataFormats/Common/interface/Handle.h"
#include "DataFormats/Common/interface/Ref.h"
#include "DataFormats/Common/interface/ValueMap.h"
#include "DataFormats/L1Trigger/interface/P2GTCandidate.h"

#include "L1Trigger/Phase2L1GT/interface/L1GTScales.h"
#include "L1Trigger/Phase2L1GT/interface/L1GTTopoFeatures.h"

#include "ap_fixed.h"
#include "conifer.h"

#include <cmath>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace l1t;

class L1GTTopoBDTCond : public edm::global::EDFilter<> {
public:
  typedef ap_fixed<24, 24> input_t;
  typedef ap_fixed<18, 6> score_t;

  explicit L1GTTopoBDTCond(const edm::ParameterSet&);
  ~L1GTTopoBDTCond() override = default;

  static void fillDescriptions(edm::ConfigurationDescriptions&);

private:
  struct Coll {
    L1GTTopoFeatures::Collection def;
    edm::EDGetTokenT<P2GTCandidateCollection> token;
    std::vector<edm::EDGetTokenT<edm::ValueMap<int>>> tagTokens;
    unsigned int maxObjects;
    int minPtHw;      // object cut hwPT > minPtHw (-1: none)
    int maxAbsEtaHw;  // object cut |hwEta| <= maxAbsEtaHw (-1: none)
  };

  bool filter(edm::StreamID, edm::Event&, edm::EventSetup const&) const override;
  static std::vector<std::string> readFeatureNames(const std::string& conifer, const std::string& xgboost);
  static std::string resolve(const std::string& path);

  const L1GTScales scales_;
  std::vector<Coll> colls_;
  // event sums and vertex: consumed only if the model's features use them (ht / mht, met, dz)
  edm::EDGetTokenT<P2GTCandidateCollection> htToken_;
  edm::EDGetTokenT<P2GTCandidateCollection> etToken_;
  edm::EDGetTokenT<P2GTCandidateCollection> pvToken_;
  const std::string modelFile_;
  std::unique_ptr<L1GTTopoFeatures> features_;
  std::unique_ptr<conifer::BDT<input_t, score_t, false>> bdt_;
  const score_t threshold_;
};

std::string L1GTTopoBDTCond::resolve(const std::string& path) {
  if (path.empty() || path[0] == '/')
    return path;
  return edm::FileInPath(path).fullPath();
}

std::vector<std::string> L1GTTopoBDTCond::readFeatureNames(const std::string& conifer, const std::string& xgboost) {
  std::ifstream ifs(conifer);
  nlohmann::json j = nlohmann::json::parse(ifs);
  if (j.contains("feature_names"))
    return j["feature_names"].get<std::vector<std::string>>();
  if (xgboost.empty())
    throw cms::Exception("Configuration") << "L1GTTopoBDTCond: " << conifer
                                          << " has no feature_names and no xgboostModel is given";
  std::ifstream ifx(xgboost);
  nlohmann::json x = nlohmann::json::parse(ifx);
  return x["learner"]["feature_names"].get<std::vector<std::string>>();
}

L1GTTopoBDTCond::L1GTTopoBDTCond(const edm::ParameterSet& config)
    : scales_(config.getParameter<edm::ParameterSet>("scales")),
      modelFile_(resolve(config.getParameter<std::string>("model"))),
      threshold_(config.getParameter<double>("threshold")) {
  std::vector<L1GTTopoFeatures::Collection> defs;
  for (const auto& p : config.getParameter<std::vector<edm::ParameterSet>>("collections")) {
    Coll c;
    c.def.alias = p.getParameter<std::string>("alias");
    c.def.type = L1GTTopoFeatures::typeFromString(p.getParameter<std::string>("type"));
    const edm::InputTag tag = p.getParameter<edm::InputTag>("tag");
    c.token = consumes<P2GTCandidateCollection>(tag);
    if (c.def.type == L1GTTopoFeatures::Type::Jet) {
      c.def.tagClasses = p.getParameter<std::vector<std::string>>("tagClasses");
      for (const auto& cls : c.def.tagClasses)
        c.tagTokens.push_back(consumes<edm::ValueMap<int>>(edm::InputTag(tag.label(), tag.instance() + cls, tag.process())));
    }
    c.maxObjects = p.getParameter<unsigned int>("maxObjects");
    const double minPt = p.getParameter<double>("minPt"), maxAbsEta = p.getParameter<double>("maxAbsEta");
    c.minPtHw = minPt > 0 ? scales_.to_hw_pT_floor(minPt) : -1;
    c.maxAbsEtaHw = maxAbsEta > 0 ? scales_.to_hw_eta_floor(maxAbsEta) : -1;
    defs.push_back(c.def);
    colls_.push_back(c);
  }
  const auto names = readFeatureNames(modelFile_, resolve(config.getParameter<std::string>("xgboostModel")));
  try {
    features_ = std::make_unique<L1GTTopoFeatures>(names, defs);
  } catch (const std::invalid_argument& e) {
    throw cms::Exception("Configuration") << e.what() << " (model " << modelFile_ << ")";
  }
  bdt_ = std::make_unique<conifer::BDT<input_t, score_t, false>>(modelFile_);
  bool useHt = false, useMet = false, useDz = false;
  for (const auto& f : features_->features()) {
    if (f.kind == L1GTTopoFeatures::Kind::Global) {
      (f.global == L1GTTopoFeatures::Global::MET ? useMet : useHt) = true;
    } else if (f.kind != L1GTTopoFeatures::Kind::Count && f.field == L1GTTopoFeatures::Field::Dz) {
      useDz = true;
    }
  }
  if (useHt)
    htToken_ = consumes<P2GTCandidateCollection>(config.getParameter<edm::InputTag>("htSumTag"));
  if (useMet)
    etToken_ = consumes<P2GTCandidateCollection>(config.getParameter<edm::InputTag>("etSumTag"));
  if (useDz)
    pvToken_ = consumes<P2GTCandidateCollection>(config.getParameter<edm::InputTag>("primVertTag"));
  produces<float>("score");
  produces<P2GTCandidateVectorRef>();
}

void L1GTTopoBDTCond::fillDescriptions(edm::ConfigurationDescriptions& descriptions) {
  edm::ParameterSetDescription desc;
  edm::ParameterSetDescription collDesc;
  collDesc.add<std::string>("alias")->setComment("collection name used in the model's feature names, e.g. ng, tau, mu, ele");
  collDesc.add<std::string>("type")->setComment("jet, tau, muon or electron: fixes the allowed fields");
  collDesc.add<edm::InputTag>("tag")->setComment("P2GTCandidate collection (jets: ValueMaps <label>:<instance><class>)");
  collDesc.add<std::vector<std::string>>("tagClasses", {})->setComment("jets: tag classes of the ValueMaps, in GT word order");
  collDesc.add<unsigned int>("maxObjects", 16)->setComment("GT objects read, in input order");
  collDesc.add<double>("minPt", 0)->setComment("object cut pT > minPt (GeV, GT scale); 0: none");
  collDesc.add<double>("maxAbsEta", 0)->setComment("object cut |eta| <= maxAbsEta (GT scale); 0: none");
  desc.addVPSet("collections", collDesc);
  desc.add<edm::InputTag>("htSumTag", edm::InputTag("l1tGTProducer", "CL2HtSum"));
  desc.add<edm::InputTag>("etSumTag", edm::InputTag("l1tGTProducer", "CL2EtSum"));
  desc.add<edm::InputTag>("primVertTag", edm::InputTag("l1tGTProducer", "GTTPrimaryVert"));
  desc.add<std::string>("model")->setComment("conifer JSON (absolute path or FileInPath), with feature_names");
  desc.add<std::string>("xgboostModel", "")->setComment("XGBoost JSON for the feature names if the conifer JSON has none");
  desc.add<double>("threshold")->setComment("pass if BDT margin > threshold");
  edm::ParameterSetDescription scalesDesc;
  L1GTScales::fillPSetDescription(scalesDesc);
  desc.add<edm::ParameterSetDescription>("scales", scalesDesc);
  descriptions.addWithDefaultLabel(desc);
}

bool L1GTTopoBDTCond::filter(edm::StreamID, edm::Event& event, const edm::EventSetup&) const {
  std::vector<std::vector<L1GTTopoObject>> objects(colls_.size());
  std::vector<std::vector<P2GTCandidateRef>> refs(colls_.size());
  for (unsigned int c = 0; c < colls_.size(); c++) {
    const Coll& cc = colls_[c];
    edm::Handle<P2GTCandidateCollection> h = event.getHandle(cc.token);
    std::vector<edm::Handle<edm::ValueMap<int>>> tags;
    for (const auto& t : cc.tagTokens)
      tags.push_back(event.getHandle(t));
    for (std::size_t i = 0; i < h->size() && i < cc.maxObjects; i++) {
      const P2GTCandidate& g = h->at(i);
      if (cc.minPtHw >= 0 && !(g.hwPT_toInt() > cc.minPtHw))
        continue;
      if (cc.maxAbsEtaHw >= 0 && std::abs(g.hwEta_toInt()) > cc.maxAbsEtaHw)
        continue;
      P2GTCandidateRef ref(h, i);
      L1GTTopoObject o;
      o.pt = g.hwPT_toInt();
      o.eta = g.hwEta_toInt();
      o.phi = g.hwPhi_toInt();
      switch (cc.def.type) {
        case L1GTTopoFeatures::Type::Jet:
          for (std::size_t k = 0; k < tags.size(); k++)
            o.tags[k] = (*tags[k])[ref];
          break;
        case L1GTTopoFeatures::Type::Tau:
          o.qualityScore = g.hwQualityScore_toInt();
          break;
        case L1GTTopoFeatures::Type::Muon:
        case L1GTTopoFeatures::Type::Electron:
          o.z0 = g.hwZ0_toInt();
          o.qualityFlags = g.hwQualityFlags_toInt();
          o.isolationPT = g.hwIsolationPT_toInt();
          break;
      }
      objects[c].push_back(o);
      refs[c].push_back(ref);
    }
  }
  int ht = 0, mht = 0, met = 0, pvZ0 = 0;
  if (!htToken_.isUninitialized()) {
    const P2GTCandidateCollection& htc = event.get(htToken_);
    ht = htc.empty() ? 0 : htc[0].hwScalarSumPT_toInt();
    mht = htc.empty() ? 0 : htc[0].hwPT_toInt();
  }
  if (!etToken_.isUninitialized()) {
    const P2GTCandidateCollection& etc = event.get(etToken_);
    met = etc.empty() ? 0 : etc[0].hwPT_toInt();
  }
  if (!pvToken_.isUninitialized()) {
    const P2GTCandidateCollection& pvc = event.get(pvToken_);
    pvZ0 = pvc.empty() ? 0 : pvc[0].hwZ0_toInt();
  }

  const std::vector<int64_t> x = features_->compute(objects, ht, mht, met, pvZ0);
  std::vector<input_t> xin(x.begin(), x.end());
  const score_t score = bdt_->decision_function(xin)[0];
  const bool pass = score > threshold_;

  event.put(std::make_unique<float>(score.to_float()), "score");
  if (pass) {
    // the objects that entered the features: the leading ones of each collection (pT order)
    auto out = std::make_unique<P2GTCandidateVectorRef>();
    for (unsigned int c = 0; c < colls_.size(); c++) {
      std::vector<P2GTCandidateRef> r = refs[c];
      std::stable_sort(r.begin(), r.end(), [](const P2GTCandidateRef& a, const P2GTCandidateRef& b) {
        return a->hwPT_toInt() > b->hwPT_toInt();
      });
      r.resize(std::min<std::size_t>(r.size(), features_->objectsUsed(c)));
      out->insert(out->end(), r.begin(), r.end());
    }
    event.put(std::move(out));
  }
  return pass;
}

DEFINE_FWK_MODULE(L1GTTopoBDTCond);
