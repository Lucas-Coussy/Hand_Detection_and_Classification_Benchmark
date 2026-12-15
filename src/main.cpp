#include "lib/get_data.h"
#include "lib/models.h"
#include <iomanip>
#include <iostream>

using namespace std;

int main() {
    get_data gd;
    Data data = gd.readCSV("data/signs.csv");

    vector<Sample> X = normalize(data.X);
    cout << X.size() << " samples loaded\n";

    const vector<pair<string, Factory>> models = {
    {"1-NN",         [] { return make_unique<KNN>(1); }},
    {"3-NN",         [] { return make_unique<KNN>(3); }},
    {"SVM g=0.5",    [] { return make_unique<SVM>(0.5f, 10.0f); }},
    {"SVM g=2",      [] { return make_unique<SVM>(2.0f, 10.0f); }},
    {"Norm thr=inf", [] { return make_unique<NormBased>(1e9f); }},
    {"Norm thr=5.0", [] { return make_unique<NormBased>(5.0f); }},
    {"Norm thr=3.0", [] { return make_unique<NormBased>(3.0f); }},
    {"Norm thr=2.0", [] { return make_unique<NormBased>(2.0f); }},
    {"Norm thr=1.0", [] { return make_unique<NormBased>(1.0f); }},
    {"Norm thr=0.5", [] { return make_unique<NormBased>(0.5f); }},
    };

    for (const auto& [name, make] : models) {
        double acc = crossValidate(make, X, data.y, 5);
        cout << left << setw(12) << name << fixed << setprecision(2) << " " << acc << " %\n";
    }
    return 0;
}


