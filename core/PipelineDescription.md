## Pipeline description

### Problem

two sets of images. The main task is to match each image from the second to set
to image from the first set and compute homography

### Implementation

firstly both sets of images are forwarded through ResNet to get their
L2 normed global descriptors.

then for each image from the second set N best candidates from the first one
are chosen based on euclidian distances between global descriptors.

then for each candidate for each image it is choosing best candidate
based on local features matching (who have most inliers wins)

### Result

after all we have a set of pairs like <secondSetIdx: <firstSetIdx, homography>>
so it matches an image from the second set to an image from the first set
with a homography

[Readme.md](../Readme.md)