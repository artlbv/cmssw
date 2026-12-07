#ifndef RecoML_Topology_TopoFeatureFiller_h
#define RecoML_Topology_TopoFeatureFiller_h

/** \file TopoFeatureFiller.h
 *
 *  Feature vector of a TOPO model from parsed feature names (TopoFeatureGrammar.h) and per-event object tables: each
 *  collection is a table of objects (already cut and sorted by the user) with named fields; globals are named values.
 *  Header-only, standard library only. Missing objects give the pad value (0, as the studies' zero padding).
 */

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "RecoML/Topology/interface/TopoFeatureGrammar.h"

namespace topo {

  struct ObjectTable {
    std::vector<std::string> fields;           // column names
    std::vector<std::vector<double>> rows;     // one row per object, in collection order (cut, sorted)

    explicit ObjectTable(std::vector<std::string> f = {}) : fields(std::move(f)) {}
    int column(const std::string& f) const {
      auto it = std::find(fields.begin(), fields.end(), f);
      return it == fields.end() ? -1 : int(it - fields.begin());
    }
  };

  class FeatureFiller {
  public:
    explicit FeatureFiller(std::vector<FeatureSpec> specs, double pad = 0.) : specs_(std::move(specs)), pad_(pad) {}

    const std::vector<FeatureSpec>& specs() const { return specs_; }

    /// Fills `out` (resized to the number of features) in the model's feature order.
    void fill(const std::map<std::string, ObjectTable>& colls,
              const std::map<std::string, double>& globals,
              std::vector<float>& out) const {
      out.assign(specs_.size(), float(pad_));
      for (size_t i = 0; i < specs_.size(); ++i) {
        const FeatureSpec& s = specs_[i];
        if (s.kind == FeatureKind::Global) {
          auto it = globals.find(s.name);
          if (it == globals.end())
            throw std::runtime_error("topo::FeatureFiller: global '" + s.name + "' not provided");
          out[i] = float(it->second);
          continue;
        }
        auto ct = colls.find(s.coll);
        if (ct == colls.end())
          throw std::runtime_error("topo::FeatureFiller: collection '" + s.coll + "' not provided");
        const ObjectTable& t = ct->second;
        if (s.kind == FeatureKind::Count) {
          out[i] = float(t.rows.size());
          continue;
        }
        int c = t.column(s.field);
        bool absValue = false;
        if (c < 0 && !absBaseField(s.field).empty()) {   // abs<field>: |<field>| (TopoFeatureGrammar.h)
          c = t.column(absBaseField(s.field));
          absValue = true;
        }
        if (c < 0)
          throw std::runtime_error("topo::FeatureFiller: collection '" + s.coll + "' has no column '" + s.field + "'");
        auto val = [&](const std::vector<double>& row) { return absValue ? std::abs(row[c]) : row[c]; };
        if (s.kind == FeatureKind::Object) {
          if (size_t(s.index) < t.rows.size())
            out[i] = float(val(t.rows[s.index]));
          continue;
        }
        std::vector<double> v(s.nLeading, pad_);   // Top / Sum: the leading N objects, missing ones = pad
        for (int j = 0; j < s.nLeading && size_t(j) < t.rows.size(); ++j)
          v[j] = val(t.rows[j]);
        std::stable_sort(v.begin(), v.end(), std::greater<double>());
        if (s.kind == FeatureKind::Top) {
          out[i] = float(v[s.index]);
        } else {
          double sum = 0.;
          for (int j = 0; j < s.nSum && j < s.nLeading; ++j)
            sum += v[j];
          out[i] = float(sum);
        }
      }
    }

  private:
    std::vector<FeatureSpec> specs_;
    double pad_;
  };

}  // namespace topo

#endif
