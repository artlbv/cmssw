#ifndef RecoML_Topology_TopoXGBEnsemble_h
#define RecoML_Topology_TopoXGBEnsemble_h

/** \class topo::XGBEnsemble
 *
 *  N XGBoost models (the fold models of a TOPO) evaluated on the same inputs; the deployed score is the mean of their
 *  MARGINS (logits), (m_0 + ... + m_{N-1}) / N, as agent L's fixed-point GT condition (one BDT, leaves divided by N).
 *  The feature names and their order are read from the first model's JSON (learner.feature_names); every model must
 *  have the same list. Models must be saved with a scalar base_score (xgboost 1.7.5 ignores the vector "[x]" form of
 *  xgboost >= 2) and cut at the early-stopping best iteration (all trees of the file are evaluated).
 *  Uses the xgboost C API directly (pat::XGBooster returns probabilities only).
 */

#include <string>
#include <vector>

namespace topo {

  /// learner.feature_names of an XGBoost JSON model.
  std::vector<std::string> readXGBoostFeatureNames(const std::string& modelFile);

  class XGBEnsemble {
  public:
    explicit XGBEnsemble(const std::vector<std::string>& modelFiles);
    ~XGBEnsemble();
    XGBEnsemble(const XGBEnsemble&) = delete;
    XGBEnsemble& operator=(const XGBEnsemble&) = delete;

    const std::vector<std::string>& featureNames() const { return names_; }
    size_t size() const { return boosters_.size(); }
    /// margin of each model
    std::vector<float> margins(const std::vector<float>& x) const;
    /// mean margin (the deployed score)
    float margin(const std::vector<float>& x) const;

  private:
    std::vector<void*> boosters_;   // BoosterHandle
    std::vector<std::string> names_;
  };

}  // namespace topo

#endif
