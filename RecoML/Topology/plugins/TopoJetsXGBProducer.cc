/** \class TopoJetsXGBProducer
 *
 *  Generic HLT "topological trigger" (TOPO) producer: the score of an XGBoost model on HLT jets (with their JetTags),
 *  optional lepton collections and event quantities. One class serves every TOPO flavour: the features and their
 *  order come only from the model (learner.feature_names of the JSON), parsed by the TOPO feature grammar
 *  (RecoML/Topology/interface/TopoFeatureGrammar.h); the collections the names refer to are configured here.
 *
 *  Collections (each one a named object table; fields in brackets):
 *    jetCollections  from the RAW jets `jets` (reco::PFJetCollection, e.g. hltAK4PFPuppiJets), corrected with the
 *                    `jetCorrector` (reco::JetCorrector): [pt (raw), cpt (corrected), eta, phi, <jetTags>]; per
 *                    collection: raw pT > minRawPt, |eta| < maxAbsEta, corrected pT > minPt, tags >= 0 (requireValid),
 *                    sorted by `sortBy` (descending, stable).
 *    jetTags         per-jet tag fields: the sum of the listed JetTags (keyed on `jets`); if the first is < 0 (tagger
 *                    not run for the jet, e.g. ParT outside its acceptance) the field is that value (-1).
 *    muons           reco::RecoChargedCandidateCollection: [pt, eta, phi, <assocMaps>, <valueMapsDouble>], pT > minPt,
 *                    |eta| < maxAbsEta, sorted by pT.
 *    egammas         reco::RecoEcalCandidateCollection, optionally only the candidates kept by a filter
 *                    (TriggerFilterObjectWithRefs): [pt, eta, phi, <isoMaps>], pT >= minPt, sorted by pT.
 *    globals         reco::METCollection front(): sumEt or pt (e.g. ht = hltPFPuppiHT sumEt).
 *  The score is the mean MARGIN (logit) of the fold models (topo::XGBEnsemble); missing objects give 0.
 *  Products: float "score"; optionally std::vector<float> "features" (the model inputs, for closure studies).
 *
 *  Follows TopoMuonHtPNetBXGBProducer (Run-3 TOPO, A. Lobanov). Author: agent H, ML@L1 hackathon 2026.
 */

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <string>
#include <vector>

#include "DataFormats/BTauReco/interface/JetTag.h"
#include "DataFormats/Common/interface/AssociationMap.h"
#include "DataFormats/Common/interface/Handle.h"
#include "DataFormats/Common/interface/OneToValue.h"
#include "DataFormats/Common/interface/RefToBase.h"
#include "DataFormats/Common/interface/ValueMap.h"
#include "DataFormats/Common/interface/getRef.h"
#include "DataFormats/HLTReco/interface/TriggerFilterObjectWithRefs.h"
#include "DataFormats/HLTReco/interface/TriggerTypeDefs.h"
#include "DataFormats/JetReco/interface/PFJet.h"
#include "DataFormats/JetReco/interface/PFJetCollection.h"
#include "DataFormats/METReco/interface/MET.h"
#include "DataFormats/METReco/interface/METCollection.h"
#include "DataFormats/RecoCandidate/interface/RecoChargedCandidate.h"
#include "DataFormats/RecoCandidate/interface/RecoChargedCandidateFwd.h"
#include "DataFormats/RecoCandidate/interface/RecoEcalCandidate.h"
#include "DataFormats/RecoCandidate/interface/RecoEcalCandidateFwd.h"
#include "DataFormats/RecoCandidate/interface/RecoEcalCandidateIsolation.h"
#include "FWCore/Framework/interface/Event.h"
#include "FWCore/Framework/interface/EventSetup.h"
#include "FWCore/Framework/interface/global/EDProducer.h"
#include "FWCore/MessageLogger/interface/MessageLogger.h"
#include "FWCore/ParameterSet/interface/ConfigurationDescriptions.h"
#include "FWCore/ParameterSet/interface/FileInPath.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"
#include "FWCore/ParameterSet/interface/ParameterSetDescription.h"
#include "FWCore/Utilities/interface/EDGetToken.h"
#include "FWCore/Utilities/interface/Exception.h"
#include "FWCore/Utilities/interface/InputTag.h"
#include "JetMETCorrections/JetCorrector/interface/JetCorrector.h"
#include "RecoML/Topology/interface/TopoFeatureFiller.h"
#include "RecoML/Topology/interface/TopoFeatureGrammar.h"
#include "RecoML/Topology/interface/TopoXGBEnsemble.h"

namespace {
  /// absolute path, or a path relative to the CMSSW search path (edm::FileInPath)
  std::string resolvePath(const std::string& p) {
    if (!p.empty() && p.front() == '/')
      return p;
    return edm::FileInPath(p).fullPath();
  }
}  // namespace

class TopoJetsXGBProducer : public edm::global::EDProducer<> {
public:
  using RecoChargedCandMap =
      edm::AssociationMap<edm::OneToValue<std::vector<reco::RecoChargedCandidate>, float, unsigned int>>;

  explicit TopoJetsXGBProducer(edm::ParameterSet const&);
  static void fillDescriptions(edm::ConfigurationDescriptions&);

private:
  void produce(edm::StreamID, edm::Event&, edm::EventSetup const&) const override;

  struct JetTagField {
    std::string name;
    std::vector<edm::EDGetTokenT<reco::JetTagCollection>> tokens;
  };
  struct JetColl {
    std::string name;
    double minRawPt, maxAbsEta, minPt;
    std::vector<std::string> requireValid;
    std::string sortBy;
    int maxObjects;  // -1: all (Count features)
  };
  struct MuonColl {
    std::string name;
    edm::EDGetTokenT<reco::RecoChargedCandidateCollection> token;
    double minPt, maxAbsEta;
    std::vector<std::pair<std::string, edm::EDGetTokenT<RecoChargedCandMap>>> assocMaps;
    std::vector<std::pair<std::string, edm::EDGetTokenT<edm::ValueMap<double>>>> doubleMaps;
  };
  struct EgColl {
    std::string name;
    edm::EDGetTokenT<reco::RecoEcalCandidateCollection> token;
    bool useFilter;
    edm::EDGetTokenT<trigger::TriggerFilterObjectWithRefs> filterToken;
    double minPt, maxAbsEta;
    std::vector<std::pair<std::string, edm::EDGetTokenT<reco::RecoEcalCandidateIsolationMap>>> isoMaps;
  };
  struct Global {
    std::string name;
    edm::EDGetTokenT<reco::METCollection> token;
    bool sumEt;
  };

  std::unique_ptr<topo::XGBEnsemble> ensemble_;
  std::unique_ptr<topo::FeatureFiller> filler_;
  const edm::EDGetTokenT<reco::PFJetCollection> jetsToken_;
  const edm::EDGetTokenT<reco::JetCorrector> correctorToken_;
  std::vector<JetTagField> tagFields_;
  std::vector<JetColl> jetColls_;
  std::vector<MuonColl> muonColls_;
  std::vector<EgColl> egColls_;
  std::vector<Global> globals_;
  const bool produceFeatures_;
  const edm::EDPutTokenT<float> scoreToken_;
  edm::EDPutTokenT<std::vector<float>> featuresToken_;
};

TopoJetsXGBProducer::TopoJetsXGBProducer(edm::ParameterSet const& cfg)
    : jetsToken_(consumes(cfg.getParameter<edm::InputTag>("jets"))),
      correctorToken_(consumes(cfg.getParameter<edm::InputTag>("jetCorrector"))),
      produceFeatures_(cfg.getParameter<bool>("produceFeatures")),
      scoreToken_(produces<float>("score")) {
  if (produceFeatures_)
    featuresToken_ = produces<std::vector<float>>("features");
  std::vector<std::string> files;
  for (const auto& f : cfg.getParameter<std::vector<std::string>>("modelFiles"))
    files.push_back(resolvePath(f));
  ensemble_ = std::make_unique<topo::XGBEnsemble>(files);

  // schema of the configured collections
  topo::FeatureSchema schema;
  std::set<std::string> jetFields = {"pt", "cpt", "eta", "phi"};
  for (const auto& p : cfg.getParameter<std::vector<edm::ParameterSet>>("jetTags")) {
    JetTagField t{p.getParameter<std::string>("name"), {}};
    for (const auto& tag : p.getParameter<std::vector<edm::InputTag>>("tags"))
      t.tokens.push_back(consumes<reco::JetTagCollection>(tag));
    jetFields.insert(t.name);
    tagFields_.push_back(std::move(t));
  }
  for (const auto& p : cfg.getParameter<std::vector<edm::ParameterSet>>("jetCollections")) {
    JetColl c{p.getParameter<std::string>("name"), p.getParameter<double>("minRawPt"), p.getParameter<double>("maxAbsEta"),
              p.getParameter<double>("minPt"), p.getParameter<std::vector<std::string>>("requireValid"),
              p.getParameter<std::string>("sortBy"), 0};
    if (!jetFields.count(c.sortBy))
      throw cms::Exception("Configuration") << "jet collection " << c.name << ": unknown sortBy " << c.sortBy;
    schema.collections[c.name] = jetFields;
    jetColls_.push_back(c);
  }
  for (const auto& p : cfg.getParameter<std::vector<edm::ParameterSet>>("muons")) {
    MuonColl c;
    c.name = p.getParameter<std::string>("name");
    c.token = consumes<reco::RecoChargedCandidateCollection>(p.getParameter<edm::InputTag>("src"));
    c.minPt = p.getParameter<double>("minPt");
    c.maxAbsEta = p.getParameter<double>("maxAbsEta");
    std::set<std::string> f = {"pt", "eta", "phi"};
    for (const auto& m : p.getParameter<std::vector<edm::ParameterSet>>("assocMaps")) {
      c.assocMaps.emplace_back(m.getParameter<std::string>("name"), consumes<RecoChargedCandMap>(m.getParameter<edm::InputTag>("src")));
      f.insert(m.getParameter<std::string>("name"));
    }
    for (const auto& m : p.getParameter<std::vector<edm::ParameterSet>>("valueMapsDouble")) {
      c.doubleMaps.emplace_back(m.getParameter<std::string>("name"),
                                consumes<edm::ValueMap<double>>(m.getParameter<edm::InputTag>("src")));
      f.insert(m.getParameter<std::string>("name"));
    }
    schema.collections[c.name] = f;
    muonColls_.push_back(std::move(c));
  }
  for (const auto& p : cfg.getParameter<std::vector<edm::ParameterSet>>("egammas")) {
    EgColl c;
    c.name = p.getParameter<std::string>("name");
    c.token = consumes<reco::RecoEcalCandidateCollection>(p.getParameter<edm::InputTag>("src"));
    const auto ft = p.getParameter<edm::InputTag>("filter");
    c.useFilter = !ft.label().empty();
    if (c.useFilter)
      c.filterToken = consumes<trigger::TriggerFilterObjectWithRefs>(ft);
    c.minPt = p.getParameter<double>("minPt");
    c.maxAbsEta = p.getParameter<double>("maxAbsEta");
    std::set<std::string> f = {"pt", "eta", "phi"};
    for (const auto& m : p.getParameter<std::vector<edm::ParameterSet>>("isoMaps")) {
      c.isoMaps.emplace_back(m.getParameter<std::string>("name"),
                             consumes<reco::RecoEcalCandidateIsolationMap>(m.getParameter<edm::InputTag>("src")));
      f.insert(m.getParameter<std::string>("name"));
    }
    schema.collections[c.name] = f;
    egColls_.push_back(std::move(c));
  }
  for (const auto& p : cfg.getParameter<std::vector<edm::ParameterSet>>("globals")) {
    const auto q = p.getParameter<std::string>("quantity");
    if (q != "sumEt" && q != "pt")
      throw cms::Exception("Configuration") << "global " << p.getParameter<std::string>("name") << ": quantity " << q;
    Global g;
    g.name = p.getParameter<std::string>("name");
    g.token = consumes<reco::METCollection>(p.getParameter<edm::InputTag>("src"));
    g.sumEt = (q == "sumEt");
    globals_.push_back(g);
    schema.globals.insert(globals_.back().name);
  }

  std::vector<topo::FeatureSpec> specs;
  try {
    specs = topo::parseFeatures(ensemble_->featureNames(), schema);
  } catch (std::exception const& e) {
    throw cms::Exception("Configuration") << "TopoJetsXGBProducer: model " << files[0] << ": " << e.what();
  }
  for (auto& c : jetColls_)
    c.maxObjects = topo::objectsNeeded(specs, c.name);
  filler_ = std::make_unique<topo::FeatureFiller>(specs, cfg.getParameter<double>("padValue"));
  LogDebug("TopoJetsXGBProducer") << "model " << files[0] << " (+" << files.size() - 1 << " folds): "
                                  << specs.size() << " features";
}

void TopoJetsXGBProducer::produce(edm::StreamID, edm::Event& iEvent, edm::EventSetup const&) const {
  std::map<std::string, topo::ObjectTable> colls;

  /* ---------------- jets: raw jets, correction, tags ---------------- */
  const auto& jetsH = iEvent.getHandle(jetsToken_);
  const auto& corrector = iEvent.get(correctorToken_);
  std::vector<std::string> jfields = {"pt", "cpt", "eta", "phi"};
  for (const auto& t : tagFields_)
    jfields.push_back(t.name);
  std::vector<std::vector<double>> jets;  // all jets, all fields
  if (jetsH.isValid()) {
    std::vector<edm::Handle<reco::JetTagCollection>> tagH;
    for (const auto& t : tagFields_)
      for (const auto& tok : t.tokens)
        tagH.push_back(iEvent.getHandle(tok));
    for (size_t i = 0; i < jetsH->size(); ++i) {
      const reco::PFJet& j = (*jetsH)[i];
      std::vector<double> row = {j.pt(), j.pt() * corrector.correction(j), j.eta(), j.phi()};
      const edm::RefToBase<reco::Jet> ref(edm::Ref<reco::PFJetCollection>(jetsH, i));
      size_t base = 0;
      for (const auto& t : tagFields_) {
        double v = 0.;
        for (size_t k = 0; k < t.tokens.size(); ++k) {
          const auto& th = tagH[base + k];
          const float x = th.isValid() ? (*th)[ref] : -1.f;
          if (k == 0 && x < 0) {  // tagger not run for this jet: the field is its value (-1)
            v = x;
            break;
          }
          v += x;
        }
        base += t.tokens.size();
        row.push_back(v);
      }
      jets.push_back(std::move(row));
    }
  } else {
    edm::LogWarning("TopoJetsXGBProducer") << "missing jet collection";
  }
  for (const auto& c : jetColls_) {
    topo::ObjectTable t(jfields);
    std::vector<int> req;
    for (const auto& f : c.requireValid)
      req.push_back(t.column(f));
    for (const auto& r : jets) {
      if (!(r[0] > c.minRawPt) || !(std::abs(r[2]) < c.maxAbsEta) || !(r[1] > c.minPt))
        continue;
      bool ok = true;
      for (int k : req)
        ok = ok && k >= 0 && r[k] >= 0;
      if (ok)
        t.rows.push_back(r);
    }
    const int s = t.column(c.sortBy);
    std::stable_sort(t.rows.begin(), t.rows.end(), [s](const auto& a, const auto& b) { return a[s] > b[s]; });
    if (c.maxObjects >= 0 && t.rows.size() > size_t(c.maxObjects))
      t.rows.resize(c.maxObjects);
    colls.emplace(c.name, std::move(t));
  }

  /* ---------------- muons ---------------- */
  for (const auto& c : muonColls_) {
    std::vector<std::string> f = {"pt", "eta", "phi"};
    for (const auto& m : c.assocMaps)
      f.push_back(m.first);
    for (const auto& m : c.doubleMaps)
      f.push_back(m.first);
    topo::ObjectTable t(f);
    const auto& h = iEvent.getHandle(c.token);
    if (h.isValid()) {
      std::vector<edm::Handle<RecoChargedCandMap>> am;
      for (const auto& m : c.assocMaps)
        am.push_back(iEvent.getHandle(m.second));
      std::vector<edm::Handle<edm::ValueMap<double>>> dm;
      for (const auto& m : c.doubleMaps)
        dm.push_back(iEvent.getHandle(m.second));
      for (size_t i = 0; i < h->size(); ++i) {
        const auto& mu = (*h)[i];
        if (!(mu.pt() > c.minPt) || !(std::abs(mu.eta()) < c.maxAbsEta))
          continue;
        const auto ref = edm::getRef(h, i);
        std::vector<double> row = {mu.pt(), mu.eta(), mu.phi()};
        for (const auto& x : am) {
          double v = 0.;
          if (x.isValid()) {
            auto it = x->find(ref);
            if (it != x->end())
              v = it->val;
          }
          row.push_back(v);
        }
        for (const auto& x : dm)
          row.push_back(x.isValid() ? (*x)[ref] : 0.);
        t.rows.push_back(std::move(row));
      }
    }
    std::stable_sort(t.rows.begin(), t.rows.end(), [](const auto& a, const auto& b) { return a[0] > b[0]; });
    colls.emplace(c.name, std::move(t));
  }

  /* ---------------- e/gamma ---------------- */
  for (const auto& c : egColls_) {
    std::vector<std::string> f = {"pt", "eta", "phi"};
    for (const auto& m : c.isoMaps)
      f.push_back(m.first);
    topo::ObjectTable t(f);
    const auto& h = iEvent.getHandle(c.token);
    if (h.isValid()) {
      std::set<unsigned> keep;
      bool haveFilter = false;
      if (c.useFilter) {
        if (const auto& fh = iEvent.getHandle(c.filterToken); fh.isValid()) {
          haveFilter = true;
          for (int type : {trigger::TriggerCluster, trigger::TriggerPhoton, trigger::TriggerElectron}) {
            std::vector<reco::RecoEcalCandidateRef> refs;
            fh->getObjects(type, refs);
            for (const auto& r : refs)
              if (r.id() == h.id())
                keep.insert(r.key());
          }
        }
      }
      std::vector<edm::Handle<reco::RecoEcalCandidateIsolationMap>> im;
      for (const auto& m : c.isoMaps)
        im.push_back(iEvent.getHandle(m.second));
      for (size_t i = 0; i < h->size(); ++i) {
        if (c.useFilter && (!haveFilter || !keep.count(i)))
          continue;
        const auto& eg = (*h)[i];
        if (!(eg.pt() >= c.minPt) || !(std::abs(eg.eta()) < c.maxAbsEta))
          continue;
        const reco::RecoEcalCandidateRef ref(h, i);
        std::vector<double> row = {eg.pt(), eg.eta(), eg.phi()};
        for (const auto& x : im) {
          double v = 0.;
          if (x.isValid()) {
            auto it = x->find(ref);
            if (it != x->end())
              v = it->val;
          }
          row.push_back(v);
        }
        t.rows.push_back(std::move(row));
      }
    }
    std::stable_sort(t.rows.begin(), t.rows.end(), [](const auto& a, const auto& b) { return a[0] > b[0]; });
    colls.emplace(c.name, std::move(t));
  }

  /* ---------------- globals ---------------- */
  std::map<std::string, double> globals;
  for (const auto& g : globals_) {
    double v = 0.;
    if (const auto& h = iEvent.getHandle(g.token); h.isValid() && !h->empty())
      v = g.sumEt ? h->front().sumEt() : h->front().pt();
    globals[g.name] = v;
  }

  std::vector<float> x;
  filler_->fill(colls, globals, x);
  const float score = ensemble_->margin(x);
  LogDebug("TopoJetsXGBProducer").log([&](auto& log) {
    log << "features:";
    for (size_t i = 0; i < x.size(); ++i)
      log << " " << filler_->specs()[i].name << "=" << x[i];
    log << " -> margin " << score;
  });
  iEvent.emplace(scoreToken_, score);
  if (produceFeatures_)
    iEvent.emplace(featuresToken_, std::move(x));
}

void TopoJetsXGBProducer::fillDescriptions(edm::ConfigurationDescriptions& descriptions) {
  edm::ParameterSetDescription desc;
  desc.add<std::vector<std::string>>("modelFiles", {})
      ->setComment("fold models (absolute paths or relative to the CMSSW search path); score = mean margin");
  desc.add<edm::InputTag>("jets", edm::InputTag("hltAK4PFPuppiJets"))->setComment("raw jets (the JetTags are keyed on them)");
  desc.add<edm::InputTag>("jetCorrector", edm::InputTag("hltAK4PFPuppiJetCorrector"));

  edm::ParameterSetDescription tagDesc;
  tagDesc.add<std::string>("name", "ParTb");
  tagDesc.add<std::vector<edm::InputTag>>("tags", {edm::InputTag("hltParticleTransformerONNXJetTags", "probb")});
  desc.addVPSet("jetTags", tagDesc, {});

  edm::ParameterSetDescription jcDesc;
  jcDesc.add<std::string>("name", "hj");
  jcDesc.add<double>("minRawPt", 10.)->setComment("raw pT > minRawPt");
  jcDesc.add<double>("maxAbsEta", 2.5)->setComment("|eta| < maxAbsEta");
  jcDesc.add<double>("minPt", -1.)->setComment("corrected pT > minPt");
  jcDesc.add<std::vector<std::string>>("requireValid", {})->setComment("tag fields that must be >= 0");
  jcDesc.add<std::string>("sortBy", "cpt");
  desc.addVPSet("jetCollections", jcDesc, {});

  edm::ParameterSetDescription mapDesc;
  mapDesc.add<std::string>("name", "");
  mapDesc.add<edm::InputTag>("src", edm::InputTag(""));
  edm::ParameterSetDescription muDesc;
  muDesc.add<std::string>("name", "hmu");
  muDesc.add<edm::InputTag>("src", edm::InputTag("hltPhase2L3MuonCandidates"));
  muDesc.add<double>("minPt", 10.);
  muDesc.add<double>("maxAbsEta", 2.4);
  muDesc.addVPSet("assocMaps", mapDesc, {});
  muDesc.addVPSet("valueMapsDouble", mapDesc, {});
  desc.addVPSet("muons", muDesc, {});

  edm::ParameterSetDescription egDesc;
  egDesc.add<std::string>("name", "hele");
  egDesc.add<edm::InputTag>("src", edm::InputTag("hltEgammaCandidatesL1Seeded"));
  egDesc.add<edm::InputTag>("filter", edm::InputTag(""))->setComment("keep only the candidates of this filter; empty: all");
  egDesc.add<double>("minPt", 0.);
  egDesc.add<double>("maxAbsEta", 999.);
  egDesc.addVPSet("isoMaps", mapDesc, {});
  desc.addVPSet("egammas", egDesc, {});

  edm::ParameterSetDescription gDesc;
  gDesc.add<std::string>("name", "ht");
  gDesc.add<edm::InputTag>("src", edm::InputTag("hltPFPuppiHT"));
  gDesc.add<std::string>("quantity", "sumEt")->setComment("sumEt or pt of the first MET object");
  desc.addVPSet("globals", gDesc, {});

  desc.add<double>("padValue", 0.);
  desc.add<bool>("produceFeatures", false);
  descriptions.addWithDefaultLabel(desc);
}

#include "FWCore/Framework/interface/MakerMacros.h"
DEFINE_FWK_MODULE(TopoJetsXGBProducer);
