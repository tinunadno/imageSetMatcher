# input data generator via google earth engine

first of all open [generate_tiles.js](google_earth_engine/generate_tiles.js)
in google earth engine, draw a target area

![img_2.png](contents/img_2.png)

then launch it, it'll save tiles on your google drive

then you can draw some polyline and reference rectangle like that

![img_1.png](contents/img_1.png)

and launch [print_templates.js](google_earth_engine/print_templates.js)
it'll ptint plyline and rectangle coordinates, paste them into 
[distribute_rectangles.py](distribute_rectangles.py)
(position of the rectangle doesn't matter, it'll be normalized in py script)
it will distribute rectangles across bezier curve, described by your polyline, 
you'll get smth like this

![img.png](contents/img.png)

it will also print a ready rectangles points to the console, paste them into 
[download_images_by_rect.js](google_earth_engine/download_images_by_rect.js)
it will download images by this rectangles on your google drive

[Readme.md](../Readme.md)