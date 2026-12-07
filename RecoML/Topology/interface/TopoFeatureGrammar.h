#ifndef RecoML_Topology_TopoFeatureGrammar_h
#define RecoML_Topology_TopoFeatureGrammar_h

/** \file TopoFeatureGrammar.h
 *
 *  Feature-name grammar of the TOPO triggers (L1 TOPO in the P2GT and its float emulation at HLT, HLT TOPO producers).
 *  The feature list and order of a model come only from the model (XGBoost JSON `learner.feature_names`); every name is
 *  parsed by this grammar against a schema of the configured collections and globals. Unknown names are errors.
 *
 *  Header-only and dependency-free (C++17 standard library only): it parses, it does not extract values. Value extraction
 *  lives in the users (RecoML/Topology/plugins/TopoJetsXGBProducer.cc, L1TopoFloatEmulator.cc; agent L's
 *  L1GTTopoFeatures.h), which may copy this file verbatim.
 *
 *  Grammar (collection = [a-z][a-z0-9]*, field = [A-Za-z]+, integers = [0-9]+):
 *    <coll>_<field><i>            Object  field of the i-th object (0-based) of the collection, after its cuts and sort; the
 *                                         pad value (0) if there is no i-th object
 *    <coll>_top<field><k>_nj<N>   Top     k-th highest (0-based) <field> among the leading N objects (missing objects: pad)
 *    <coll>_sum<K><field>_nj<N>   Sum     sum of the K highest <field> among the leading N objects (1 <= K <= N)
 *    <coll>_n                     Count   number of objects of the collection (after its cuts; no maxObjects cap)
 *    <global>                     Global  an event quantity, e.g. ht, mht, met ([a-z][a-z0-9]*, no underscore)
 *  Precedence: Count, Top, Sum, Object (a field may therefore not start with "top" / "sum" followed by the Top / Sum
 *  pattern). The schema lists, per collection, its fields; a name whose collection or field is not in the schema, or a
 *  global that is not in the schema, is rejected.
 *  Absolute values: a field abs<field> (e.g. abseta = |eta|) is accepted whenever the schema has <field> (or lists
 *  abs<field> itself); the value is |<field>| (at GT precision: |hw value| x LSB, a sign drop). absBaseField() gives <field>.
 *
 *  Examples: hj_cpt0, hj20_ParTb3, hj30_n, ptj_ptau1, hmu_trkRelIso0, ng_pt0, ng_abseta0, ng_topb2_nj6, ng_sum4b_nj6, ht.
 *
 *  Author: agent H (ML@L1 hackathon 2026, projects/hlt-topo-paths), shared with agent L (projects/l1-topo-p2gt).
 */

#include <algorithm>
#include <map>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace topo {

  enum class FeatureKind { Object, Top, Sum, Count, Global };

  struct FeatureSpec {
    FeatureKind kind = FeatureKind::Global;
    std::string name;    // the full feature name
    std::string coll;    // collection alias (empty for Global)
    std::string field;   // field (empty for Count and Global)
    int index = -1;      // Object: object index; Top: k
    int nLeading = -1;   // Top / Sum: N (leading objects considered)
    int nSum = -1;       // Sum: K (highest values summed)
  };

  /// Collections (alias -> allowed fields) and globals that a model may use.
  struct FeatureSchema {
    std::map<std::string, std::set<std::string>> collections;
    std::set<std::string> globals;

    bool hasCollection(const std::string& c) const { return collections.count(c) > 0; }
    bool hasField(const std::string& c, const std::string& f) const {
      auto it = collections.find(c);
      return it != collections.end() && it->second.count(f) > 0;
    }
  };

  /// Field "abs<field>" (e.g. "abseta"): returns "<field>" ("eta"); otherwise an empty string.
  inline std::string absBaseField(const std::string& field) {
    return (field.size() > 3 && field.compare(0, 3, "abs") == 0) ? field.substr(3) : std::string();
  }

  /// Parse one feature name against the schema. Throws std::invalid_argument for unknown or malformed names.
  inline FeatureSpec parseFeature(const std::string& name, const FeatureSchema& schema) {
    static const std::regex reGlobal(R"(^[a-z][a-z0-9]*$)");
    static const std::regex reCount(R"(^([a-z][a-z0-9]*)_n$)");
    static const std::regex reTop(R"(^([a-z][a-z0-9]*)_top([A-Za-z]+?)([0-9]+)_nj([0-9]+)$)");
    static const std::regex reSum(R"(^([a-z][a-z0-9]*)_sum([0-9]+)([A-Za-z]+)_nj([0-9]+)$)");
    static const std::regex reObj(R"(^([a-z][a-z0-9]*)_([A-Za-z]+?)([0-9]+)$)");
    FeatureSpec s;
    s.name = name;
    std::smatch m;
    auto needColl = [&](const std::string& c) {
      if (!schema.hasCollection(c))
        throw std::invalid_argument("topo::parseFeature: '" + name + "': unknown collection '" + c + "'");
    };
    auto needField = [&](const std::string& c, const std::string& f) {
      needColl(c);
      const std::string base = absBaseField(f);
      if (!schema.hasField(c, f) && (base.empty() || !schema.hasField(c, base)))
        throw std::invalid_argument("topo::parseFeature: '" + name + "': collection '" + c + "' has no field '" + f + "'");
    };
    if (std::regex_match(name, m, reGlobal)) {
      if (!schema.globals.count(name))
        throw std::invalid_argument("topo::parseFeature: '" + name + "': unknown global");
      s.kind = FeatureKind::Global;
    } else if (std::regex_match(name, m, reCount)) {
      s.kind = FeatureKind::Count;
      s.coll = m[1];
      needColl(s.coll);
    } else if (std::regex_match(name, m, reTop)) {
      s.kind = FeatureKind::Top;
      s.coll = m[1];
      s.field = m[2];
      s.index = std::stoi(m[3]);
      s.nLeading = std::stoi(m[4]);
      needField(s.coll, s.field);
      if (s.nLeading < 1 || s.index >= s.nLeading)
        throw std::invalid_argument("topo::parseFeature: '" + name + "': need 0 <= k < N");
    } else if (std::regex_match(name, m, reSum)) {
      s.kind = FeatureKind::Sum;
      s.coll = m[1];
      s.nSum = std::stoi(m[2]);
      s.field = m[3];
      s.nLeading = std::stoi(m[4]);
      needField(s.coll, s.field);
      if (s.nSum < 1 || s.nLeading < 1 || s.nSum > s.nLeading)
        throw std::invalid_argument("topo::parseFeature: '" + name + "': need 1 <= K <= N");
    } else if (std::regex_match(name, m, reObj)) {
      s.kind = FeatureKind::Object;
      s.coll = m[1];
      s.field = m[2];
      s.index = std::stoi(m[3]);
      needField(s.coll, s.field);
    } else {
      throw std::invalid_argument("topo::parseFeature: '" + name + "' does not match the TOPO feature grammar");
    }
    return s;
  }

  inline std::vector<FeatureSpec> parseFeatures(const std::vector<std::string>& names, const FeatureSchema& schema) {
    std::vector<FeatureSpec> out;
    out.reserve(names.size());
    for (const auto& n : names)
      out.push_back(parseFeature(n, schema));
    return out;
  }

  /// Number of leading objects of `coll` a feature list needs (Object: index + 1, Top / Sum: N; Count: unlimited = -1).
  inline int objectsNeeded(const std::vector<FeatureSpec>& specs, const std::string& coll) {
    int n = 0;
    for (const auto& s : specs) {
      if (s.coll != coll)
        continue;
      if (s.kind == FeatureKind::Count)
        return -1;
      n = std::max(n, s.kind == FeatureKind::Object ? s.index + 1 : s.nLeading);
    }
    return n;
  }

}  // namespace topo

#endif
