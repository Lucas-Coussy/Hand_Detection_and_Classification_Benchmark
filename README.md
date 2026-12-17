# Hand_Detection_and_Classification_Benchmark

This project offer a benchmark for different approach in c++ for hand sign classification.

Our framework is hand-based control for video games, so the pipeline (keypoint detection + classification) must run in real time and discriminate reliably between different hand signs.

We compare SVM, K-NN and Norm based approach (which would be equivalent to a 1-NN with a threshold) but prove to be faster than dlib 1-NN.

This project complements [Hand_Detection_and_Classification](https://github.com/Lucas-Coussy/Hand_Detection_and_Classification). Its goal is to justify the classification approach chosen there.


# Data

We use a deliberately small dataset: **70 samples over 14 hand signs** (about 5 per sign).

- Samples come mainly from frames where the keypoint detector was accurate (judged by a human). When the palm is hidden, keypoints often fail to track the actual hand, and classifying the sign becomes meaningless.
- The dataset is small on purpose, to reflect real use: players record their own hand signs as game commands, then the classifier is fitted on those few examples. The classification model must therefore generalize from very few samples per class.

Each sample is a vector of 16 distances between keypoints (wrist and fingertips). The 15 first are divided by the 16th (wrist to middle finger root) so the features do not depend on the hand's distance to the camera.

# Models 

We compare 10 configurations from 3 families, using 5-fold cross-validation (same folds for every model):

| Family | Configurations |
|---|---|
| k-NN (dlib distances) | 1-NN, 3-NN |
| SVM (dlib, RBF kernel, one-vs-one, C=10) | gamma = 0.5, gamma = 2 |
| Norm based (our approach) | threshold = inf, 5, 3, 2, 1, 0.5 |

The norm-based approach computes the squared Euclidean distance between normalized distance vectors and returns the closest stored sign, or `unknown` if the best score is above the threshold. It is the exact code used in the live application (`hand_sign_classification::similarity`).

# Results

Accuracy is the mean over the 5 folds. Time is the average prediction time per sample (each test fold has 14 samples).

| Model | Accuracy | Time / prediction |
|---|---|---|
| 1-NN | 84 % | 2.6 µs |
| 3-NN | 76 % | 3.5 µs |
| SVM g=0.5 | 77 % | 52 µs |
| SVM g=2 | 60 % | 60 µs |
| **Norm thr=inf** | **84 %** | **1.8 µs** |
| Norm thr=5 | 81 % | 1.9 µs |
| Norm thr=3 | 76 % | 1.8 µs |
| Norm thr=1 | 64 % | 1.9 µs |
| Norm thr=0.5 | 49 % | 1.9 µs |

## Analysis

- **Accuracy:** with no threshold, the norm-based approach matches 1-NN (84 %), as expected since it is the same decision rule. It beats 3-NN and both SVMs.
- **SVM:** the SVMs are about 20 to 30 times slower and not more accurate. With about 4 training samples per class in each fold, there is little for the RBF kernel to exploit, and results depend strongly on gamma (77 % vs 60 %).
- **Speed:** the norm-based approach is about 1.4 times faster than dlib-based 1-NN. This comes mostly from implementation (a plain linear scan, no allocation, no sorting or vote map), not from a different algorithm. All k-NN and norm-based variants run in a few microseconds, far below the time budget of a video frame, so real time is not a concern.
- **Threshold:** lowering the threshold only reduces accuracy here. 

# Conclusion

For a small, user-recorded dataset, the norm-based approach gives the best accuracy / speed trade-off. It is as accurate as 1-NN, more accurate than SVM, simple, and fast enough for real time.