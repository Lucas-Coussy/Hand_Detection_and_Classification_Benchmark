#include "models.h"
#include <algorithm>
#include <limits>
#include <map>
#include <numeric>
#include <random>

using namespace std;

// ---- KNN -------------------------------------------------------------------
KNN::KNN(int k) : k_(k) {}

void KNN::fit(const vector<Sample>& X, const vector<string>& y) {
    X_ = X;
    y_ = y;
}

string KNN::predict(const Sample& x) const {
    vector<pair<float, size_t>> d;
    d.reserve(X_.size());
    for (size_t i = 0; i < X_.size(); i++)
        d.push_back({(float)dlib::length_squared(X_[i] - x), i});

    const size_t k = min((size_t)k_, d.size());
    partial_sort(d.begin(), d.begin() + k, d.end());

    map<string, int> votes;
    for (size_t i = 0; i < k; i++) votes[y_[d[i].second]]++;

    return max_element(votes.begin(), votes.end(),
                       [](const auto& a, const auto& b) { return a.second < b.second; })->first;
}

// ---- SVM -------------------------------------------------------------------
SVM::SVM(float gamma, float C) : gamma_(gamma), C_(C) {}

void SVM::fit(const vector<Sample>& X, const vector<string>& y) {
    dlib::svm_c_trainer<Kernel> t;
    t.set_kernel(Kernel(gamma_));
    t.set_c(C_);

    Trainer ovo;
    ovo.set_trainer(t);
    df_ = ovo.train(X, y);
}

string SVM::predict(const Sample& x) const {
    return df_(x);
}

// ---- helpers ---------------------------------------------------------------
vector<Sample> normalize(const vector<Sample>& raw) {
    vector<Sample> out;
    out.reserve(raw.size());
    for (const auto& r : raw) {
        const long n = r.size() - 1;          // last element = normalization value
        Sample s(n);
        for (long i = 0; i < n; i++) s(i) = r(i) / r(n);
        out.push_back(s);
    }
    return out;
}

double crossValidate(const Factory& make, const vector<Sample>& X,
                     const vector<string>& y, int folds, unsigned seed) {
    mt19937 rng(seed);                         // created here so every model gets the same folds
    vector<size_t> idx(X.size());
    iota(idx.begin(), idx.end(), 0);
    shuffle(idx.begin(), idx.end(), rng);
    
    float time = 0;
    int correct = 0;
    for (int f = 0; f < folds; f++) {
        vector<Sample> Xtr;
        vector<string> ytr;
        vector<size_t> test;

        for (size_t i = 0; i < idx.size(); i++) {
            if ((int)(i % folds) == f) 
                test.push_back(idx[i]);
            else { Xtr.push_back(X[idx[i]]); ytr.push_back(y[idx[i]]); }
        }

        auto m = make();
        m->fit(Xtr, ytr);

        auto t_start = std::chrono::high_resolution_clock::now();

        for (size_t t : test)
            if (m->predict(X[t]) == y[t]) correct++;
        
        auto t_end = std::chrono::high_resolution_clock::now();
        double elapsed_time_mus = std::chrono::duration<double, std::micro>(t_end-t_start).count();
        time += elapsed_time_mus;

    }
    cout << fixed << setprecision(4) << time / folds << endl;
    return (double)correct / X.size();
}

// ---- NormBased -------------------------------------------------------------
NormBased::NormBased(float threshold) : thr_(threshold) {}

// Normalized sample (15 values) -> Hand_metric (16 values, last = 1 so the division is a no-op)
Hand_metric NormBased::toMetric(const Sample& s) {
    Hand_metric m;
    for (int i = 0; i < 15; i++) m.distance[i] = (float)s(i);
    m.distance[15] = 1.0f;
    return m;
}

void NormBased::fit(const vector<Sample>& X, const vector<string>& y) {
    refs_.clear();
    refs_.reserve(X.size());
    for (const auto& s : X) refs_.push_back(toMetric(s));
    y_ = y;
}

string NormBased::predict(const Sample& x) const {
    Hand_metric cur = toMetric(x);
    float best = numeric_limits<float>::max();
    size_t best_i = 0;
    for (size_t i = 0; i < refs_.size(); i++) {
        float s = hsc_.similarity(cur, refs_[i], thr_);
        if (s < best) { best = s; best_i = i; }
    }
    return (best < thr_) ? y_[best_i] : "unknown";
}