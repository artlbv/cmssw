#ifndef L1Trigger_Phase2L1GT_L1GTTopoFeatures_h
#define L1Trigger_Phase2L1GT_L1GTTopoFeatures_h

// L1 TOPO feature builder: GT objects -> the input vector of a TOPO BDT, in GT hw units (integers).
//
// The feature list and its order come from the model (XGBoost `learner.feature_names`, copied into the conifer JSON as
// "feature_names"). Every name is parsed by the grammar below; an unknown name throws at construction.
//   <coll>_<field><i>              field of the i-th object (0-based); objects sorted by hwPT descending, ties keeping the
//                                  input order (std::stable_sort), after the collection's object cuts; 0 if absent
//   <coll>_top<field><k>_nj<N>     k-th highest field among the leading N objects (absent objects count 0)
//   <coll>_sum<K><field>_nj<N>     sum of the K highest field among the leading N objects
//   <coll>_n                       number of objects of <coll> after the object cuts
//   ht | mht | met                 event sums
// <coll> = [a-z][a-z0-9]* (grammar shared with the HLT TOPO parser, RecoML/Topology); <coll> is a collection alias of the configuration; its type fixes the allowed fields (hw units):
//   every type: abs<field> (e.g. abseta) = |<field>| in hw units, for any field of the collection (shared grammar rule)
//   jet       pt eta phi | b c uds g taup taun mu e (tag scores, 1/128; class names configurable)
//             tau = taup + taun | ratio = floor(4096 b / (b + c + uds + g)), 0 if the denominator is 0
//   tau       pt eta phi | chargedIso = hwQualityScore (GT tau quality = ap_uint<10>(1024 * NN score))
//   muon      pt eta phi | hwQual = hwQualityFlags | iso = hwIsolationPT | reliso = floor(8192 iso / pt)
//             dz = |4 hwZ0 - 5 hwZ0(PV)| (the GMT z0 is 1.25x too large; LSB = z0 LSB / 5)
//   electron  pt eta phi | eleId = bit 1 of hwQualityFlags | relIso = floor(8192 iso / pt) | dz = |hwZ0 - hwZ0(PV)|
// Parsing: topo::parseFeatures of RecoML/Topology/interface/TopoFeatureGrammar.h (the grammar shared with the HLT TOPO and
// its float L1 emulation; copied verbatim from agent H's release); this class only maps the parsed specs to GT values.
// Python reference: projects/l1-topo-p2gt/gtfeat.py of the topo-hackathon-2026 repository (same grammar and units).

#include "RecoML/Topology/interface/TopoFeatureGrammar.h"  // shared TOPO feature-name parser (agent H; verbatim copy)

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace l1t {

  struct L1GTTopoObject {
    int pt = 0, eta = 0, phi = 0, z0 = 0;
    int qualityScore = 0, qualityFlags = 0, isolationPT = 0;
    std::array<int, 8> tags{};  // jet tag scores, in the order of the collection's tag classes
  };

  class L1GTTopoFeatures {
  public:
    enum class Type { Jet, Tau, Muon, Electron };
    enum class Kind { Obj, Top, Sum, Count, Global };
    enum class Field { Pt, Eta, Phi, Tag, TauScore, Ratio, ChargedIso, HwQual, Iso, RelIso, EleId, Dz };
    enum class Global { HT, MHT, MET };

    struct Collection {
      std::string alias;
      Type type;
      std::vector<std::string> tagClasses;  // jets only
    };

    struct Feature {
      std::string name;
      Kind kind = Kind::Obj;
      int coll = -1;
      Field field = Field::Pt;
      int tag = -1;   // index in tagClasses (Field::Tag)
      int idx = 0;    // Obj: object index; Top: k
      int n = 0;      // Top / Sum: leading N objects
      int ntop = 0;   // Sum: K
      bool absValue = false;  // abs<field>: |value| (topo::absBaseField)
      Global global = Global::HT;
    };

    static Type typeFromString(const std::string& t) {
      if (t == "jet")
        return Type::Jet;
      if (t == "tau")
        return Type::Tau;
      if (t == "muon")
        return Type::Muon;
      if (t == "electron")
        return Type::Electron;
      throw std::invalid_argument("L1GTTopoFeatures: unknown collection type '" + t + "' (jet, tau, muon, electron)");
    }

    // the schema of the shared parser: per collection alias, the fields its type allows; globals ht, mht, met
    static topo::FeatureSchema schema(const std::vector<Collection>& colls) {
      topo::FeatureSchema sc;
      for (const auto& c : colls) {
        std::set<std::string> f = {"pt", "eta", "phi"};  // abs<field> (e.g. abseta) is accepted by the shared parser
        switch (c.type) {
          case Type::Jet:
            f.insert(c.tagClasses.begin(), c.tagClasses.end());
            f.insert({"tau", "ratio"});
            break;
          case Type::Tau:
            f.insert("chargedIso");
            break;
          case Type::Muon:
            f.insert({"hwQual", "iso", "reliso", "dz"});
            break;
          case Type::Electron:
            f.insert({"eleId", "relIso", "dz"});
            break;
        }
        sc.collections[c.alias] = f;
      }
      sc.globals = {"ht", "mht", "met"};
      return sc;
    }

    L1GTTopoFeatures(const std::vector<std::string>& names, const std::vector<Collection>& colls) : colls_(colls) {
      for (const auto& spec : topo::parseFeatures(names, schema(colls_))) {  // throws std::invalid_argument
        Feature f;
        f.name = spec.name;
        switch (spec.kind) {
          case topo::FeatureKind::Global:
            f.kind = Kind::Global;
            f.global = spec.name == "ht" ? Global::HT : (spec.name == "mht" ? Global::MHT : Global::MET);
            break;
          case topo::FeatureKind::Count:
            f.kind = Kind::Count;
            f.coll = collIndex(spec.coll);
            break;
          default:
            f.kind = spec.kind == topo::FeatureKind::Object ? Kind::Obj : (spec.kind == topo::FeatureKind::Top ? Kind::Top : Kind::Sum);
            setField(f, spec.coll, spec.field);
            f.idx = spec.index;
            f.n = spec.nLeading;
            f.ntop = spec.nSum;
            if (f.kind == Kind::Sum && f.ntop > f.n)
              f.ntop = f.n;  // K > N: the sum of all N (absent objects count 0)
        }
        features_.push_back(f);
      }
    }

    const std::vector<Feature>& features() const { return features_; }
    const std::vector<Collection>& collections() const { return colls_; }

    // number of leading objects of collection c that the features use
    unsigned int objectsUsed(int c) const {
      unsigned int n = 0;
      for (const auto& f : features_) {
        if (f.coll != c)
          continue;
        n = std::max<unsigned int>(n, f.kind == Kind::Obj ? f.idx + 1 : (f.kind == Kind::Count ? 1000u : f.n));
      }
      return n;
    }

    // objects: per collection, in GT input order, after the object cuts. Sorted here (stable, by pt descending).
    std::vector<int64_t> compute(std::vector<std::vector<L1GTTopoObject>> objects, int ht, int mht, int met, int pvZ0) const {
      for (auto& v : objects) {
        std::stable_sort(v.begin(), v.end(), [](const L1GTTopoObject& a, const L1GTTopoObject& b) { return a.pt > b.pt; });
      }
      std::vector<int64_t> x;
      x.reserve(features_.size());
      for (const auto& f : features_) {
        switch (f.kind) {
          case Kind::Global:
            x.push_back(f.global == Global::HT ? ht : (f.global == Global::MHT ? mht : met));
            break;
          case Kind::Count:
            x.push_back(objects.at(f.coll).size());
            break;
          case Kind::Obj: {
            const auto& v = objects.at(f.coll);
            x.push_back(f.idx < int(v.size()) ? value(f, v[f.idx], pvZ0) : 0);
            break;
          }
          default: {
            const auto& v = objects.at(f.coll);
            std::vector<int64_t> vals(f.n, 0);
            for (int i = 0; i < f.n && i < int(v.size()); i++)
              vals[i] = value(f, v[i], pvZ0);
            std::sort(vals.begin(), vals.end(), std::greater<int64_t>());
            if (f.kind == Kind::Top) {
              x.push_back(vals[f.idx]);
            } else {
              int64_t s = 0;
              for (int i = 0; i < f.ntop; i++)
                s += vals[i];
              x.push_back(s);
            }
          }
        }
      }
      return x;
    }

  private:
    std::vector<Collection> colls_;
    std::vector<Feature> features_;

    [[noreturn]] static void fail(const std::string& name, const std::string& why) {
      throw std::invalid_argument("L1GTTopoFeatures: unknown feature name '" + name + "': " + why);
    }

    static bool isField(const Collection& c, const std::string& field) {
      const auto sc = schema({c});
      return sc.hasField(c.alias, field);
    }

    int collIndex(const std::string& alias) const {
      for (unsigned int c = 0; c < colls_.size(); c++) {
        if (colls_[c].alias == alias)
          return c;
      }
      fail(alias, "no collection with this alias");
    }

    void setField(Feature& f, const std::string& alias, const std::string& fieldName) const {
      f.coll = collIndex(alias);
      // abs<field>: the value of <field> in absolute value (|hw|, same LSB), whenever <field> is a field of the collection
      const std::string base = topo::absBaseField(fieldName);
      std::string field = fieldName;
      if (!base.empty() && !isField(colls_[f.coll], fieldName)) {
        f.absValue = true;
        field = base;
      }
      const auto& col = colls_[f.coll];
      if (field == "pt")
        f.field = Field::Pt;
      else if (field == "eta")
        f.field = Field::Eta;
      else if (field == "phi")
        f.field = Field::Phi;
      else if (col.type == Type::Jet && field == "tau")
        f.field = Field::TauScore;
      else if (col.type == Type::Jet && field == "ratio")
        f.field = Field::Ratio;
      else if (col.type == Type::Tau && field == "chargedIso")
        f.field = Field::ChargedIso;
      else if (col.type == Type::Muon && field == "hwQual")
        f.field = Field::HwQual;
      else if (col.type == Type::Muon && field == "iso")
        f.field = Field::Iso;
      else if (col.type == Type::Muon && field == "reliso")
        f.field = Field::RelIso;
      else if (col.type == Type::Electron && field == "relIso")
        f.field = Field::RelIso;
      else if (col.type == Type::Electron && field == "eleId")
        f.field = Field::EleId;
      else if ((col.type == Type::Muon || col.type == Type::Electron) && field == "dz")
        f.field = Field::Dz;
      else if (col.type == Type::Jet) {
        auto it = std::find(col.tagClasses.begin(), col.tagClasses.end(), field);
        if (it == col.tagClasses.end())
          fail(f.name, "no field '" + field + "' for a jet collection");
        f.field = Field::Tag;
        f.tag = it - col.tagClasses.begin();
      } else
        fail(f.name, "no field '" + field + "' for collection '" + alias + "'");
      std::vector<std::string> need;
      if (f.field == Field::Ratio)
        need = {"b", "c", "uds", "g"};
      if (f.field == Field::TauScore)
        need = {"taup", "taun"};
      for (const auto& c : need) {
        if (std::find(col.tagClasses.begin(), col.tagClasses.end(), c) == col.tagClasses.end())
          fail(f.name, "needs the tag class '" + c + "'");
      }
    }

    int tagIndex(int coll, const char* cls) const {
      const auto& t = colls_[coll].tagClasses;
      return std::find(t.begin(), t.end(), cls) - t.begin();
    }

    int64_t value(const Feature& f, const L1GTTopoObject& o, int pvZ0) const {
      const int64_t v = rawValue(f, o, pvZ0);
      return f.absValue ? std::llabs(v) : v;
    }

    int64_t rawValue(const Feature& f, const L1GTTopoObject& o, int pvZ0) const {
      switch (f.field) {
        case Field::Pt:
          return o.pt;
        case Field::Eta:
          return o.eta;
        case Field::Phi:
          return o.phi;
        case Field::Tag:
          return o.tags[f.tag];
        case Field::TauScore:
          return o.tags[tagIndex(f.coll, "taup")] + o.tags[tagIndex(f.coll, "taun")];
        case Field::Ratio: {
          int64_t s = int64_t(o.tags[tagIndex(f.coll, "b")]) + o.tags[tagIndex(f.coll, "c")] +
                      o.tags[tagIndex(f.coll, "uds")] + o.tags[tagIndex(f.coll, "g")];
          return s > 0 ? (int64_t(o.tags[tagIndex(f.coll, "b")]) << 12) / s : 0;
        }
        case Field::ChargedIso:
          return o.qualityScore;
        case Field::HwQual:
          return o.qualityFlags;
        case Field::Iso:
          return o.isolationPT;
        case Field::RelIso:
          return o.pt > 0 ? (int64_t(8192) * o.isolationPT) / o.pt : 0;
        case Field::EleId:
          return (o.qualityFlags >> 1) & 1;
        case Field::Dz:
          return colls_[f.coll].type == Type::Muon ? std::llabs(4LL * o.z0 - 5LL * pvZ0) : std::llabs(int64_t(o.z0) - pvZ0);
      }
      return 0;
    }
  };

}  // namespace l1t

#endif
