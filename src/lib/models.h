#pragma once
#include "get_data.h"
#include <dlib/svm_threaded.h>
#include "hand_sign_classification.h"  
#include <functional>
#include <memory>
#include <string>
#include <vector>

// ---- interface ----------------------------------------------------------
class Model {
public:
    virtual ~Model() = default;
    virtual void fit(const std::vector<Sample>& X,
                     const std::vector<std::string>& y) = 0;
    virtual std::string predict(const Sample& x) const = 0;
};

using Factory = std::function<std::unique_ptr<Model>()>;

// ---- k-NN (k = 1 is what get_hand_sign() does) ---------------------------
class KNN : public Model {
public:
    explicit KNN(int k = 1);
    void fit(const std::vector<Sample>& X, const std::vector<std::string>& y) override;
    std::string predict(const Sample& x) const override;

private:
    int k_;
    std::vector<Sample> X_;
    std::vector<std::string> y_;
};

// ---- SVM, RBF kernel, one-vs-one (dlib) ----------------------------------
class SVM : public Model {
public:
    SVM(float gamma = 0.5f, float C = 10.0f);
    void fit(const std::vector<Sample>& X, const std::vector<std::string>& y) override;
    std::string predict(const Sample& x) const override;

private:
    using Kernel  = dlib::radial_basis_kernel<Sample>;
    using Trainer = dlib::one_vs_one_trainer<dlib::any_trainer<Sample>, std::string>;

    float gamma_, C_;
    dlib::one_vs_one_decision_function<Trainer> df_;
};

// ---- helpers --------------------------------------------------------------
// Drops the 16th value (wrist-middle distance) and divides the 15 others by it.
std::vector<Sample> normalize(const std::vector<Sample>& raw);

// k-fold cross validation, returns accuracy in [0,1]. Same seed => same folds.
double crossValidate(const Factory& make, const std::vector<Sample>& X,
                     const std::vector<std::string>& y, int folds, unsigned seed = 42);


class NormBased : public Model {
public:
    explicit NormBased(float threshold = 1e9f);
    void fit(const std::vector<Sample>& X, const std::vector<std::string>& y) override;
    std::string predict(const Sample& x) const override;

private:
    static Hand_metric toMetric(const Sample& s);

    float thr_;
    std::vector<std::string> y_;
    // mutable because similarity() is non-const and takes non-const refs
    mutable std::vector<Hand_metric> refs_;
    mutable hand_sign_classification hsc_;
};