function createTileGrid(geometry, scale, tileSize) {
    var bounds = geometry.bounds();
    var coords = ee.List(bounds.coordinates().get(0));
    var minLon = ee.Number(ee.List(coords.get(0)).get(0));
    var minLat = ee.Number(ee.List(coords.get(0)).get(1));
    var maxLon = ee.Number(ee.List(coords.get(2)).get(0));
    var maxLat = ee.Number(ee.List(coords.get(2)).get(1));
    var tileSizeDegrees = ee.Number(tileSize).multiply(scale).divide(111000);
    var tilesX = maxLon.subtract(minLon).divide(tileSizeDegrees).ceil();
    var tilesY = maxLat.subtract(minLat).divide(tileSizeDegrees).ceil();
    var tiles = ee.List.sequence(0, tilesX.subtract(1)).map(function (x) {
        return ee.List.sequence(0, tilesY.subtract(1)).map(function (y) {
            var xIdx = ee.Number(x);
            var yIdx = ee.Number(y);
            var left = minLon.add(tileSizeDegrees.multiply(xIdx));
            var right = minLon.add(tileSizeDegrees.multiply(xIdx.add(1)));
            var bottom = minLat.add(tileSizeDegrees.multiply(yIdx));
            var top = minLat.add(tileSizeDegrees.multiply(yIdx.add(1)));

            var tileRect = ee.Geometry.Rectangle([left, bottom, right, top]);
            var intersects = tileRect.intersects(geometry, 1);

            return ee.Feature(tileRect, {
                'id': xIdx.format('%d').cat('_').cat(yIdx.format('%d')),
                'intersects': intersects
            });
        });
    }).flatten();
    return ee.FeatureCollection(tiles);
}
var scale = 10;
var tileSize = 1024;
var utmZone = 36;
var tiles = createTileGrid(geometry, scale, tileSize);
var validTiles = tiles.filter(ee.Filter.eq('intersects', true));
Map.centerObject(geometry, 12);
Map.addLayer(geometry, {color: 'red'}, 'source poly');
Map.addLayer(validTiles, {color: 'blue'}, 'tile grid');


var collection = ee.ImageCollection('COPERNICUS/S2_SR_HARMONIZED')
    .filterDate('2023-06-01', '2023-09-01')
    .filterBounds(geometry)
    .sort('CLOUDY_PIXEL_PERCENTAGE');

var image = collection.first();

if (!image) {
    print('no images for this period');
} else {
    print('using:', image.id());


    var rgb = image.select(['B4', 'B3', 'B2']);


    Map.addLayer(rgb, {min: 0, max: 3000, gamma: 1.2}, 'color image');


    var imageToExport = rgb.visualize({
        min: 0,
        max: 3000,
        gamma: 1.2,
        bands: ['B4', 'B3', 'B2']
    });


    var tileList = validTiles.toList(validTiles.size());

    for (var i = 0; i < tileList.size().getInfo(); i++) {
        var tile = ee.Feature(tileList.get(i));
        var tileId = tile.get('id').getInfo();
        var geom = tile.geometry();

        Export.image.toDrive({
            image: imageToExport,
            description: 'spb_tile_' + tileId,
            folder: 'spb_tiles',
            fileNamePrefix: 'spb_tile_' + tileId,
            scale: scale,
            region: geom,
            maxPixels: 1e13,
            crs: 'EPSG:326' + utmZone,
            formatOptions: {
                cloudOptimized: true
            }
        });
    }
}