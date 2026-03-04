#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "ittb/ittb.h"

cv::Mat ittb::rv::drawMatchedImagesOnTiles(
    const std::vector<cv::Mat>& tiles,
    const std::vector<cv::Mat>& images,
    std::vector<std::pair<std::size_t, std::pair<std::size_t, cv::Mat>>>& matchingResult,
    int xGridSize,
    bool drawRoi
) {
    if (tiles.empty() || images.empty() || matchingResult.empty()) {
        return {};
    }

    const int nTiles = static_cast<int>(tiles.size());
    const int yGridSize = (nTiles + xGridSize - 1) / xGridSize;

    int maxTileRows = 0;
    int maxTileCols = 0;
    for (const auto& t : tiles) {
        maxTileRows = std::max(maxTileRows, t.rows);
        maxTileCols = std::max(maxTileCols, t.cols);
    }

    cv::Mat canvas(maxTileRows * yGridSize, maxTileCols * xGridSize, CV_8UC3, cv::Scalar(32, 32, 40));

    for (std::size_t i = 0; i < tiles.size(); ++i) {
        int gridY = static_cast<int>(i / xGridSize);
        int gridX = static_cast<int>(i % xGridSize);

        cv::Rect roi(gridX * maxTileCols, gridY * maxTileRows, tiles[i].cols, tiles[i].rows);
        cv::Mat target = canvas(roi);
        cv::addWeighted(tiles[i], 1.0, target, 0., 0.0, target);
    }

    for (const auto& match : matchingResult) {
        std::size_t imgIdx  = match.first;
        std::size_t tileIdx = match.second.first;
        const cv::Mat& H    = match.second.second;

        if (imgIdx >= images.size() || tileIdx >= tiles.size() || H.empty()) continue;

        const cv::Mat& srcImg = images[imgIdx];

        int gridY = static_cast<int>(tileIdx / xGridSize);
        int gridX = static_cast<int>(tileIdx % xGridSize);
        int offsetX = gridX * maxTileCols;
        int offsetY = gridY * maxTileRows;

        cv::Mat warped;
        cv::warpPerspective(srcImg, warped, H, cv::Size(maxTileCols, maxTileRows));

        cv::Mat grayWarped;
        cv::cvtColor(warped, grayWarped, cv::COLOR_BGR2GRAY);
        cv::Mat mask;
        cv::threshold(grayWarped, mask, 1, 255, cv::THRESH_BINARY);

        cv::Rect tileRoi(offsetX, offsetY, maxTileCols, maxTileRows);
        cv::Mat targetRoi = canvas(tileRoi);

        cv::Mat blended;
        cv::addWeighted(warped, 1.0, targetRoi, 0.0, 0.0, blended);
        blended.copyTo(targetRoi, mask);

        if (drawRoi) {
            std::vector<cv::Point2f> srcCorners = {
                {0.f, 0.f},
                {static_cast<float>(srcImg.cols - 1), 0.f},
                {static_cast<float>(srcImg.cols - 1), static_cast<float>(srcImg.rows - 1)},
                {0.f, static_cast<float>(srcImg.rows - 1)}
            };
            std::vector<cv::Point2f> dstCorners;
            cv::perspectiveTransform(srcCorners, dstCorners, H);

            std::vector<cv::Point> contour;
            contour.reserve(4);
            for (const auto& p : dstCorners) {
                contour.emplace_back(cvRound(p.x + offsetX), cvRound(p.y + offsetY));
            }

            std::vector<std::vector<cv::Point>> contours = {contour};
            cv::polylines(canvas, contours, true, cv::Scalar(0, 220, 0), 2, cv::LINE_AA);
        }
    }

    return canvas;
}