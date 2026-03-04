function formatG(geometry) {

    var coords;
    var geomType = geometry.type().getInfo();
    if (geomType == 'LineString') {
        coords = geometry.coordinates();
    } else if (geomType == 'Polygon' || geomType == 'Rectangle') {
        coords = ee.List(geometry.coordinates().get(0));
    } else {
        print('undefined geometry:', geomType);
        return;
    }
    var pointsList = ee.List(coords).map(function (coord) {
        var lng = ee.List(coord).get(0);
        var lat = ee.List(coord).get(1);
        return [lng, lat];
    });
    var jsonString = ee.String('[');
    jsonString = ee.List(coords).iterate(function (coord, str) {
        var lng = ee.List(coord).get(0);
        var lat = ee.List(coord).get(1);
        str = ee.String(str).cat('[').cat(ee.String(lng)).cat(',').cat(ee.String(lat)).cat(']');
        return ee.String(str).cat(',');
    }, jsonString);
    jsonString = ee.String(jsonString).slice(0, -1).cat(']');

    print('type:', geomType);
    print('coords:', jsonString);


    if (geomType === 'Polygon' || geomType === 'Rectangle') {
        var first = ee.List(coords.get(0));
        var second = ee.List(coords.get(1));
        var third = ee.List(coords.get(2));

        print('rect corners:',
            '[' + ee.String(ee.List(first).get(0)).cat(',').cat(ee.List(first).get(1)).cat(']').getInfo() + ', ' +
            '[' + ee.String(ee.List(second).get(0)).cat(',').cat(ee.List(second).get(1)).cat(']').getInfo() + ', ' +
            '[' + ee.String(ee.List(third).get(0)).cat(',').cat(ee.List(third).get(1)).cat(']').getInfo()
        );
    }
}


formatG(geometry);
formatG(geometry2);