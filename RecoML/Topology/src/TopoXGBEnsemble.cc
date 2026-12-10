#include "RecoML/Topology/interface/TopoXGBEnsemble.h"

#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>

#include <nlohmann/json.hpp>
#include <xgboost/c_api.h>

namespace topo {

  std::vector<std::string> readXGBoostFeatureNames(const std::string& modelFile) {
    std::ifstream in(modelFile);
    if (!in)
      throw std::runtime_error("topo::readXGBoostFeatureNames: cannot open " + modelFile);
    const auto j = nlohmann::json::parse(in);
    const auto& names = j.at("learner").at("feature_names");
    std::vector<std::string> out;
    for (const auto& n : names)
      out.push_back(n.get<std::string>());
    if (out.empty())
      throw std::runtime_error("topo::readXGBoostFeatureNames: no learner.feature_names in " + modelFile);
    // a vector base_score ("[5E-1]", xgboost >= 2) is silently ignored by xgboost 1.7.5: refuse it
    const auto bs = j.at("learner").at("learner_model_param").at("base_score").get<std::string>();
    if (!bs.empty() && bs.front() == '[')
      throw std::runtime_error("topo::readXGBoostFeatureNames: vector base_score " + bs + " in " + modelFile +
                               " (export the model with a scalar base_score)");
    return out;
  }

  XGBEnsemble::XGBEnsemble(const std::vector<std::string>& modelFiles) {
    if (modelFiles.empty())
      throw std::runtime_error("topo::XGBEnsemble: no model files");
    for (const auto& f : modelFiles) {
      const auto names = readXGBoostFeatureNames(f);
      if (names_.empty())
        names_ = names;
      else if (names != names_)
        throw std::runtime_error("topo::XGBEnsemble: feature names of " + f + " differ from those of " + modelFiles[0]);
      BoosterHandle h;
      if (XGBoosterCreate(nullptr, 0, &h) != 0)
        throw std::runtime_error("topo::XGBEnsemble: XGBoosterCreate failed");
      if (XGBoosterLoadModel(h, f.c_str()) != 0)
        throw std::runtime_error("topo::XGBEnsemble: cannot load " + f + ": " + XGBGetLastError());
      XGBoosterSetParam(h, "nthread", "1");
      boosters_.push_back(h);
    }
  }

  XGBEnsemble::~XGBEnsemble() {
    for (auto h : boosters_)
      XGBoosterFree(h);
  }

  std::vector<float> XGBEnsemble::margins(const std::vector<float>& x) const {
    if (x.size() != names_.size())
      throw std::runtime_error("topo::XGBEnsemble: " + std::to_string(x.size()) + " inputs, the models have " +
                               std::to_string(names_.size()));
    DMatrixHandle dm;
    // missing value NaN, as the python DMatrix of the training (the TOPO inputs are zero-padded, never NaN)
    if (XGDMatrixCreateFromMat(x.data(), 1, x.size(), std::numeric_limits<float>::quiet_NaN(), &dm) != 0)
      throw std::runtime_error("topo::XGBEnsemble: XGDMatrixCreateFromMat failed");
    static const char* cfg = R"({"type": 1, "training": false, "iteration_begin": 0, "iteration_end": 0, "strict_shape": false})";
    std::vector<float> out;
    out.reserve(boosters_.size());
    for (auto h : boosters_) {
      bst_ulong const* shape = nullptr;
      bst_ulong dim = 0;
      const float* res = nullptr;
      if (XGBoosterPredictFromDMatrix(h, dm, cfg, &shape, &dim, &res) != 0) {
        XGDMatrixFree(dm);
        throw std::runtime_error(std::string("topo::XGBEnsemble: prediction failed: ") + XGBGetLastError());
      }
      out.push_back(res[0]);
    }
    XGDMatrixFree(dm);
    return out;
  }

  float XGBEnsemble::margin(const std::vector<float>& x) const {
    const auto m = margins(x);
    double s = 0.;
    for (float v : m)
      s += v;
    return float(s / m.size());
  }

}  // namespace topo
